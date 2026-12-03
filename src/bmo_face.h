/*
 * BmoFace — модуль анимации лица BMO для монохромного OLED.
 *
 * Рисует только в буфер Adafruit_GFX. Вызывающая сторона сама делает
 * display.display(), поэтому модуль не привязан к SSD1306/SH1106.
 *
 * Все переходы и моргание — неблокирующие, на millis().
 */

#pragma once

#include <Arduino.h>
#include <Adafruit_GFX.h>

enum class EmotionState : uint8_t
{
    Idle = 0,   // спокойствие: прямоугольные глаза + маленькая улыбка
    Happy,      // радость: подпрыгивает, глаза ^ ^, смеётся, искорки
    Crying,     // плач: закрытые глаза, текут слёзы и заливают экран водой
    Angry,      // злость: трясётся, скошенные веки, рот вниз, идёт пар
    Dizzy,      // головокружение: вращающиеся спирали + круглый рот
    Count
};

class BmoFace
{
public:
    explicit BmoFace(Adafruit_GFX &gfx);

    // Сброс в состояние Idle. Вызывать после инициализации дисплея.
    void reset(uint32_t now);

    // Переключение эмоции. Не блокирует: запускает плавный переход.
    void setEmotion(EmotionState state);

    // Показать произвольное сообщение на указанное время (не блокирует).
    void say(const char* text, uint32_t now, uint32_t durationMs);

    // Показать случайную фразу для текущей (или следующей) эмоции.
    void sayRandom(uint32_t now);

    // Текущая эмоция (во время перехода — ещё старая).
    EmotionState emotion() const { return _emotion; }

    // Вызывать каждый кадр. Внутри — только millis(), без delay().
    void update(uint32_t now);

private:
    // --- отрисовка эмоций ---
    void drawFace(uint32_t now);
    void drawIdle();
    void drawHappy(uint32_t now);
    void drawCrying(uint32_t now);
    void drawAngry(uint32_t now);
    void drawDizzy(uint32_t now);
    void drawMessage(uint32_t now);
    void drawShutter();

    // --- обновление анимации ---
    void updateBlink(uint32_t now);
    void updateGaze(uint32_t now);
    void updateMessage(uint32_t now);

    // --- векторные примитивы ---
    void fillEllipse(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t color);
    void fillLowerEllipse(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t color);
    void drawRing(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t color, uint16_t bg);
    void drawSmile(int16_t cx, int16_t cy, int16_t halfW, int16_t depth, uint8_t thickness);
    void drawFrown(int16_t cx, int16_t cy, int16_t halfW, int16_t depth, uint8_t thickness);
    void drawRoundedEye(int16_t cx, int16_t cy, float openness);
    void drawHappyEye(int16_t cx, int16_t cy);
    void drawSpiral(int16_t cx, int16_t cy, float radius, float phase);
    void drawSadEye(int16_t cx, int16_t cy);
    void drawSparkle(int16_t cx, int16_t cy, int16_t r);
    void drawSteam(uint32_t now);
    void drawWater(int16_t top, uint32_t now);
    void drawFallingTear(int16_t x, int16_t fromY, int16_t toY, uint32_t now, float phase);
    void drawRuGlyph(uint8_t index, int16_t x, int16_t y, uint16_t color);
    int16_t ruTextWidth(const char* text);
    void drawRuText(const char* text, int16_t x, int16_t y, uint16_t color);

    Adafruit_GFX &_gfx;

    EmotionState _emotion = EmotionState::Idle;
    EmotionState _pending = EmotionState::Idle;

    // Плавный переход между эмоциями (закрытие/открытие «шторки»).
    bool     _transition = false;
    uint32_t _transitionStart = 0;
    float    _shutter = 0.0f;

    // Когда текущая эмоция реально появилась на экране — для её анимации.
    uint32_t _emotionStart = 0;

    // Моргание в Idle.
    bool     _blinkActive = false;
    float    _blink = 0.0f;
    uint32_t _blinkStart = 0;
    uint32_t _blinkLength = 180;
    uint32_t _nextBlink = 0;

    // Взгляд в Idle.
    float    _gazeX = 0.0f;
    float    _gazeY = 0.0f;
    float    _targetX = 0.0f;
    float    _targetY = 0.0f;
    uint32_t _nextGaze = 0;

    // Лёгкое смещение всего лица в Idle (следует за взглядом).
    int16_t  _swayX = 0;
    int16_t  _swayY = 0;

    // Редкие реплики BMO.
    const char* _message      = nullptr;
    uint32_t    _messageStart = 0;
    uint32_t    _messageUntil = 0;
    uint32_t    _nextMessage  = 0;
};
