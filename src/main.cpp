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

#include "bmo_face.h"

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    (-1)

#define I2C_SDA       21
#define I2C_SCL       20
#define OLED_ADDR     0x3C

#define BTN_PIN       9
#define LED_PIN       8

// ~50 Гц запросов кадров; реальная частота ограничена скоростью I2C.
#define FRAME_MS      20

// Сколько держится радость после нажатия кнопки.
#define HAPPY_HOLD_MS 8000

// Интервал случайных эмоций (Crying / Angry / Dizzy) в Idle.
#define RANDOM_MIN_MS 12000
#define RANDOM_MAX_MS 24000

// Антидребезг кнопки: состояние должно продержаться столько миллисекунд.
#define BTN_DEBOUNCE_MS 25

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
BmoFace face(display);

static bool displayOk = false;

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

    Serial.printf("Emotion: %u\n", (unsigned)state);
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

    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(400000); // быстрый кадр: 128x64 ≈ 23 мс по I2C

    displayOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);

    if (!displayOk)
    {
        Serial.println("SSD1306 not found!");
        return;
    }

    display.clearDisplay();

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
    display.display();
}
