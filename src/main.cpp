/*
 * ============================================================================
 *  BMO keychain — ESP32-C3 Super Mini + OLED 128x64
 * ============================================================================
 *
 *  Модуль эмоций: src/bmo_face.h / bmo_face.cpp
 *
 *  Эмоции:
 *    Idle     — прямоугольные глаза + маленькая улыбка, иногда смотрит
 *               влево-вправо и вниз, всё лицо едва заметно смещается
 *    Happy    — по кнопке: подпрыгивает, глаза ^ ^, смеётся, искорки
 *    Crying   — случайно: зажмуренные глаза, слёзы, экран заливает водой
 *    Angry    — случайно: трясётся, скошенные веки, идёт пар
 *    Dizzy    — случайно: вращающиеся спирали + круглый рот
 *
 *  Кнопка BOOT (GPIO9) включает/выключает радость (Happy).
 *  Остальные эмоции (Crying, Angry, Dizzy) появляются сами раз в 12–24 с.
 *
 *  Подключение:
 *    OLED SDA -> GPIO21
 *    OLED SCL -> GPIO20
 *    OLED VCC -> 5V (на модуле стабилизатор 1117 3.3)
 *    OLED GND -> GND
 *
 *  В коде нет delay(): всё на millis(). Кадры ограничены FRAME_MS.
 * ============================================================================
 */

#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <string.h>

#include "bmo_face.h"

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    (-1)

#define I2C_SDA       21
#define I2C_SCL       20
#define OLED_ADDR     0x3C

#define BTN_PIN       9
#define LED_PIN       8

// Верхняя граница частоты кадров. Отрисовка и передача по I2C обычно
// занимают больше времени, поэтому этот лимит почти не тормозит.
#define FRAME_MS      16

// Скорость шины I2C. SSD1306 формально держит 400 кГц, но на коротких
// проводах keychain-платы стабильно работает и 800 кГц — это заметно
// ускоряет передачу кадра. Если появятся артефакты, снизьте до 400000.
#define I2C_CLOCK     800000UL

// Сколько держится радость после нажатия кнопки.
#define HAPPY_HOLD_MS 8000

// Интервал случайных эмоций (Crying / Angry / Dizzy) в Idle.
#define RANDOM_MIN_MS 12000
#define RANDOM_MAX_MS 24000

// Антидребезг кнопки: состояние должно продержаться столько миллисекунд.
#define BTN_DEBOUNCE_MS 25

// clkAfter = 400 кГц: библиотека не будет откатывать шину на 100 кГц
// после каждого кадра.
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET,
                          I2C_CLOCK, I2C_CLOCK);
BmoFace face(display);

static bool displayOk = false;

// --------------------------------------------------------------------------
// Частичное обновление экрана.
// Полный кадр 128x64 по I2C — это 1024 байта (~23 мс на 400 кГц), из-за чего
// анимация выглядит дёрганой. Вместо этого запоминаем прошлый кадр и шлём
// только те страницы (по 8 пикселей высоты), которые реально изменились.
// --------------------------------------------------------------------------
static uint8_t shadow[SCREEN_HEIGHT / 8][SCREEN_WIDTH];
static bool    shadowValid = false;

// Отправить одну страницу (128 байт) в SSD1306.
static void sendPage(uint8_t page, const uint8_t* data)
{
    // Задаём окно: колонки 0..127, одна страница.
    Wire.beginTransmission(OLED_ADDR);
    Wire.write((uint8_t)0x00);        // поток команд
    Wire.write((uint8_t)0x21);        // COLUMNADDR
    Wire.write((uint8_t)0);
    Wire.write((uint8_t)(SCREEN_WIDTH - 1));
    Wire.write((uint8_t)0x22);        // PAGEADDR
    Wire.write(page);
    Wire.write(page);
    Wire.endTransmission();

    // Данные страницы. Буфер Wire по умолчанию 128 байт, поэтому шлём
    // кусками по 127 байт (плюс управляющий байт 0x40).
    uint16_t offset = 0;
    while (offset < SCREEN_WIDTH)
    {
        uint16_t chunk = SCREEN_WIDTH - offset;
        if (chunk > 127) chunk = 127;

        Wire.beginTransmission(OLED_ADDR);
        Wire.write((uint8_t)0x40);    // поток данных
        Wire.write(data + offset, chunk);
        Wire.endTransmission();

        offset += chunk;
    }
}

// Показать буфер, передав только изменившиеся страницы.
static void flushDisplay()
{
    if (!displayOk) return;

    uint8_t* buf = display.getBuffer();
    if (buf == nullptr) return;

    for (uint8_t page = 0; page < (SCREEN_HEIGHT / 8); page++)
    {
        const uint8_t* src = buf + (uint16_t)page * SCREEN_WIDTH;

        if (shadowValid && memcmp(shadow[page], src, SCREEN_WIDTH) == 0)
        {
            continue;                 // страница не изменилась
        }

        sendPage(page, src);
        memcpy(shadow[page], src, SCREEN_WIDTH);
    }

    shadowValid = true;
}

// Какая эмоция сейчас выбрана и когда её пора вернуть в Idle.
static EmotionState currentEmotion  = EmotionState::Idle;
static uint32_t     emotionUntilMs  = 0;
static uint32_t     nextRandomMs    = 0;

// Антидребезг кнопки.
static bool     btnStable      = false;
static bool     btnLastRaw     = false;
static uint32_t btnChangedMs   = 0;

static void selectEmotion(EmotionState state, uint32_t now, uint32_t holdMs)
{
    face.setEmotion(state);

    currentEmotion = state;
    emotionUntilMs = (holdMs > 0) ? (now + holdMs) : 0;

    // Сразу после смены эмоции BMO может сказать что-то в тему.
    if (state != EmotionState::Idle)
    {
        face.sayRandom(now);
    }
}

// Возвращает true ровно один раз — в момент подтверждённого нажатия.
static bool buttonPressed(uint32_t now)
{
    bool raw = (digitalRead(BTN_PIN) == LOW);

    if (raw != btnLastRaw)
    {
        btnLastRaw = raw;
        btnChangedMs = now;
    }

    if ((now - btnChangedMs) >= BTN_DEBOUNCE_MS && raw != btnStable)
    {
        btnStable = raw;
        return btnStable;
    }

    return false;
}

void setup()
{
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    pinMode(BTN_PIN, INPUT_PULLUP);

    Serial.begin(115200);
    // Не блокировать цикл, если USB-монитор не подключён.
    Serial.setTxTimeoutMs(0);

    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(I2C_CLOCK);
    // Не зависать надолго, если дисплей вдруг не ответит.
    Wire.setTimeOut(20);

    displayOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);

    if (!displayOk)
    {
        Serial.println("SSD1306 not found!");
        return;
    }

    // begin() мог выставить другую частоту — возвращаем быструю.
    Wire.setClock(I2C_CLOCK);

    display.clearDisplay();
    shadowValid = false;

    uint32_t now = millis();
    face.reset(now);

    nextRandomMs = now + random(RANDOM_MIN_MS, RANDOM_MAX_MS);

    Serial.println("BMO ready. BOOT = Happy. Others appear randomly.");
}

void loop()
{
    uint32_t now = millis();

    // --- кнопка: включает/выключает радость ---
    if (buttonPressed(now))
    {
        if (currentEmotion == EmotionState::Happy)
        {
            selectEmotion(EmotionState::Idle, now, 0);
        }
        else
        {
            selectEmotion(EmotionState::Happy, now, HAPPY_HOLD_MS);
        }

        // После ручного вмешательства отодвигаем случайную эмоцию.
        nextRandomMs = now + random(RANDOM_MIN_MS, RANDOM_MAX_MS);
    }

    // --- автовозврат в стандартную эмоцию ---
    if (emotionUntilMs != 0 &&
        (int32_t)(now - emotionUntilMs) >= 0)
    {
        selectEmotion(EmotionState::Idle, now, 0);
    }

    // --- случайные эмоции в Idle ---
    if (currentEmotion == EmotionState::Idle &&
        (int32_t)(now - nextRandomMs) >= 0)
    {
        nextRandomMs = now + random(RANDOM_MIN_MS, RANDOM_MAX_MS);

        static const EmotionState pool[] = {
            EmotionState::Crying,
            EmotionState::Angry,
            EmotionState::Dizzy
        };

        EmotionState state = pool[random(0, 3)];

        // Плачу нужно время, чтобы вода успела залить экран.
        uint32_t hold = (state == EmotionState::Crying)
                        ? 8000
                        : random(4500, 6500);

        selectEmotion(state, now, hold);
    }

    // --- ограничение частоты кадров тоже через millis() ---
    static uint32_t lastFrameMs = 0;
    if (now - lastFrameMs < FRAME_MS)
    {
        return;
    }
    lastFrameMs = now;

    if (!displayOk)
    {
        // Аварийный режим: медленно мигаем LED, экрана нет.
        static uint32_t lastLedMs = 0;
        static bool ledState = false;

        if (now - lastLedMs >= 250)
        {
            lastLedMs = now;
            ledState = !ledState;
            digitalWrite(LED_PIN, ledState ? HIGH : LOW);
        }
        return;
    }

    face.update(now);
    flushDisplay();
}
