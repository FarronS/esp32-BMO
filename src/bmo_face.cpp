#include "bmo_face.h"

#include <math.h>

namespace
{
constexpr int16_t SCREEN_W = 128;
constexpr int16_t SCREEN_H = 64;

// Светящееся лицо на весь экран (с небольшим тёмным полем по краям).
constexpr int16_t FACE_X = 2;
constexpr int16_t FACE_Y = 2;
constexpr int16_t FACE_W = SCREEN_W - 4;
constexpr int16_t FACE_H = SCREEN_H - 4;
constexpr int16_t FACE_R = 10;

// Крупные глаза в верхней/средней части.
constexpr int16_t EYE_LX = 43;
constexpr int16_t EYE_RX = 85;
constexpr int16_t EYE_CY = 27;

constexpr int16_t MOUTH_X = 64;

constexpr float BMO_TWO_PI = 6.28318530718f;

// Длительность одной половины перехода-«шторки» (закрытие/открытие).
constexpr uint32_t TRANSITION_HALF_MS = 110;

// Свои имена цветов, чтобы модуль зависел только от Adafruit_GFX.
constexpr uint16_t DARK = 0; // тёмные элементы лица
constexpr uint16_t GLOW = 1; // светящийся фон

// --------------------------------------------------------------------------
// Редкие реплики BMO. Стандартный шрифт Adafruit не умеет кириллицу,
// поэтому фразы записаны латиницей (транслит).
// --------------------------------------------------------------------------

const char* const MSG_IDLE[] = {
    "ПРИВЕТ!",
    "КАК ДЕЛА?",
    "Я БМО!",
    "ДАВАЙ ДРУЖИТЬ?",
    "ЧТО ДЕЛАЕМ?",
    "МНЕ СКУЧНО...",
    "ПИУ-ПИУ!"
};

const char* const MSG_HAPPY[] = {
    "УРА!",
    "ХА-ХА!",
    "Я РАД!",
    "КЛАСС!",
    "ДАЙ ПЯТЬ!",
    "СМЕШНО!"
};

const char* const MSG_CRYING[] = {
    "МНЕ ГРУСТНО...",
    "Я ПЛАЧУ...",
    "НЕ УХОДИ...",
    "ОБИДНО..."
};

const char* const MSG_ANGRY[] = {
    "НЕ ТРОГАЙ!",
    "ХВАТИТ!",
    "Я ЗЛЮСЬ!",
    "ГРРР!"
};

const char* const MSG_DIZZY[] = {
    "ВСЁ КРУГОМ...",
    "ГДЕ Я?",
    "ЧТО СЛУЧИЛОСЬ?",
    "ГОЛОВА..."
};

// --------------------------------------------------------------------------
// Компактный кириллический шрифт 6x8 (сгенерирован из Arial Bold).
// Таблица: А..Я, Ё, пробел, ! ? . , - : ;
// Каждая строка — 6 бит, младший бит = левый пиксель.
// --------------------------------------------------------------------------

constexpr uint8_t RU_FONT_W = 6;
constexpr uint8_t RU_FONT_H = 8;
constexpr int16_t RU_ADVANCE = 7;

const uint8_t RU_FONT[41][8] PROGMEM = {
    { 0x00, 0x04, 0x0A, 0x0A, 0x0A, 0x1F, 0x11, 0x00 }, // А
    { 0x00, 0x3E, 0x02, 0x1E, 0x22, 0x22, 0x1E, 0x00 }, // Б
    { 0x00, 0x3E, 0x22, 0x1E, 0x22, 0x22, 0x1E, 0x00 }, // В
    { 0x00, 0x1E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x00 }, // Г
    { 0x00, 0x3C, 0x24, 0x24, 0x24, 0x22, 0x3F, 0x21 }, // Д
    { 0x00, 0x1E, 0x02, 0x1E, 0x02, 0x02, 0x1E, 0x00 }, // Е
    { 0x00, 0x2B, 0x2A, 0x2A, 0x1C, 0x2A, 0x09, 0x00 }, // Ж
    { 0x00, 0x1E, 0x11, 0x0C, 0x10, 0x11, 0x0E, 0x00 }, // З
    { 0x00, 0x12, 0x1A, 0x1A, 0x16, 0x16, 0x12, 0x00 }, // И
    { 0x0C, 0x12, 0x1A, 0x1A, 0x16, 0x16, 0x12, 0x00 }, // Й
    { 0x00, 0x1A, 0x0A, 0x0A, 0x06, 0x0A, 0x12, 0x00 }, // К
    { 0x00, 0x1E, 0x12, 0x12, 0x12, 0x12, 0x13, 0x00 }, // Л
    { 0x00, 0x36, 0x36, 0x36, 0x36, 0x2A, 0x2A, 0x00 }, // М
    { 0x00, 0x12, 0x12, 0x1E, 0x12, 0x12, 0x12, 0x00 }, // Н
    { 0x00, 0x1E, 0x33, 0x21, 0x21, 0x33, 0x1E, 0x00 }, // О
    { 0x00, 0x1E, 0x12, 0x12, 0x12, 0x12, 0x12, 0x00 }, // П
    { 0x00, 0x1E, 0x12, 0x12, 0x0E, 0x02, 0x02, 0x00 }, // Р
    { 0x00, 0x1E, 0x23, 0x01, 0x01, 0x23, 0x1E, 0x00 }, // С
    { 0x00, 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x00 }, // Т
    { 0x00, 0x11, 0x11, 0x0A, 0x0C, 0x04, 0x06, 0x00 }, // У
    { 0x00, 0x08, 0x3E, 0x09, 0x09, 0x3E, 0x08, 0x00 }, // Ф
    { 0x00, 0x0A, 0x0A, 0x04, 0x04, 0x0A, 0x0A, 0x00 }, // Х
    { 0x00, 0x22, 0x22, 0x22, 0x22, 0x22, 0x3E, 0x20 }, // Ц
    { 0x00, 0x12, 0x12, 0x12, 0x1E, 0x10, 0x10, 0x00 }, // Ч
    { 0x00, 0x12, 0x12, 0x12, 0x12, 0x12, 0x3E, 0x00 }, // Ш
    { 0x00, 0x12, 0x12, 0x12, 0x12, 0x12, 0x3E, 0x20 }, // Щ
    { 0x00, 0x07, 0x04, 0x3C, 0x04, 0x04, 0x3C, 0x00 }, // Ъ
    { 0x00, 0x02, 0x02, 0x1E, 0x12, 0x12, 0x1E, 0x00 }, // Ы
    { 0x00, 0x02, 0x02, 0x1E, 0x22, 0x22, 0x1E, 0x00 }, // Ь
    { 0x00, 0x1E, 0x21, 0x3C, 0x20, 0x31, 0x1E, 0x00 }, // Э
    { 0x00, 0x32, 0x0A, 0x0E, 0x0A, 0x0A, 0x32, 0x00 }, // Ю
    { 0x00, 0x1E, 0x12, 0x1E, 0x14, 0x14, 0x12, 0x00 }, // Я
    { 0x14, 0x1E, 0x02, 0x1E, 0x02, 0x02, 0x1E, 0x00 }, // Ё
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, // пробел
    { 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00 }, // !
    { 0x00, 0x06, 0x09, 0x08, 0x06, 0x02, 0x02, 0x00 }, // ?
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00 }, // .
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01 }, // ,
    { 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00 }, // -
    { 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00 }, // :
    { 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x02 }, // ;
};

// Индекс глифа по Unicode-коду. Возвращает -1 для неизвестного символа.
int ruGlyphIndex(uint32_t cp)
{
    if (cp >= 0x410 && cp <= 0x42F) return (int)(cp - 0x410); // А..Я
    if (cp == 0x401) return 32;                               // Ё
    if (cp >= 0x430 && cp <= 0x44F) return (int)(cp - 0x430); // а..я
    if (cp == 0x451) return 32;                               // ё

    switch (cp)
    {
    case ' ': return 33;
    case '!': return 34;
    case '?': return 35;
    case '.': return 36;
    case ',': return 37;
    case '-': return 38;
    case ':': return 39;
    case ';': return 40;
    default:  return -1;
    }
}

const char* pickMessage(EmotionState state)
{
    const char* const* pool = MSG_IDLE;
    int count = (int)(sizeof(MSG_IDLE) / sizeof(MSG_IDLE[0]));

    switch (state)
    {
    case EmotionState::Happy:
        pool = MSG_HAPPY;
        count = (int)(sizeof(MSG_HAPPY) / sizeof(MSG_HAPPY[0]));
        break;

    case EmotionState::Crying:
        pool = MSG_CRYING;
        count = (int)(sizeof(MSG_CRYING) / sizeof(MSG_CRYING[0]));
        break;

    case EmotionState::Angry:
        pool = MSG_ANGRY;
        count = (int)(sizeof(MSG_ANGRY) / sizeof(MSG_ANGRY[0]));
        break;

    case EmotionState::Dizzy:
        pool = MSG_DIZZY;
        count = (int)(sizeof(MSG_DIZZY) / sizeof(MSG_DIZZY[0]));
        break;

    case EmotionState::Idle:
    default:
        break;
    }

    return pool[random(0, count)];
}

} // namespace

BmoFace::BmoFace(Adafruit_GFX &gfx) : _gfx(gfx)
{
}

void BmoFace::reset(uint32_t now)
{
    _emotion = EmotionState::Idle;
    _pending = EmotionState::Idle;
    _emotionStart = now;

    _transition = false;
    _transitionStart = 0;
    _shutter = 0.0f;

    _blinkActive = false;
    _blink = 0.0f;
    _nextBlink = now + random(3000, 5000);

    _gazeX = _gazeY = 0.0f;
    _targetX = _targetY = 0.0f;
    _nextGaze = now + random(800, 2000);

    _swayX = _swayY = 0;

    _message = nullptr;
    _messageStart = 0;
    _messageUntil = 0;
    _nextMessage = now + random(4000, 9000);
}

void BmoFace::setEmotion(EmotionState state)
{
    if ((uint8_t)state >= (uint8_t)EmotionState::Count) return;
    if (state == _pending) return;

    _pending = state;

    // Текущую реплику не обрываем: пусть пузырь спокойно доиграет,
    // иначе текст пропадает «на полуслове» при каждой смене эмоции.

    // Перезапускаем «шторку» с текущего положения, а не ждём, пока
    // доиграет предыдущий переход. Так частые нажатия кнопки остаются
    // отзывчивыми: анимация не «зависает» и не дёргается.
    uint32_t elapsed = (uint32_t)(_shutter * (float)TRANSITION_HALF_MS);
    if (elapsed >= TRANSITION_HALF_MS) elapsed = TRANSITION_HALF_MS - 1;

    _transition = true;
    _transitionStart = millis() - elapsed;

    _blinkActive = false;
    _blink = 0.0f;
}

void BmoFace::say(const char* text, uint32_t now, uint32_t durationMs)
{
    if (text == nullptr || text[0] == '\0') return;

    _message = text;
    _messageStart = now;
    _messageUntil = now + durationMs;
}

void BmoFace::sayRandom(uint32_t now)
{
    _message = pickMessage(_transition ? _pending : _emotion);
    _messageStart = now;
    _messageUntil = now + random(3500, 5500);
}

void BmoFace::update(uint32_t now)
{
    if (_transition)
    {
        // Быстрый «зажмур»: сверху и снизу закрываются тёмные шторки,
        // в середине подменяется эмоция, затем шторки открываются.
        uint32_t t = now - _transitionStart;

        _blinkActive = false;
        _blink = 0.0f;

        if (t < TRANSITION_HALF_MS)
        {
            _shutter = (float)t / (float)TRANSITION_HALF_MS;
        }
        else if (t < TRANSITION_HALF_MS * 2)
        {
            if (_emotion != _pending)
            {
                _emotion = _pending;
                _emotionStart = now;
                _nextMessage = now + random(800, 2500);
            }
            _shutter = 1.0f - (float)(t - TRANSITION_HALF_MS) / (float)TRANSITION_HALF_MS;
        }
        else
        {
            _transition = false;
            if (_emotion != _pending)
            {
                _emotion = _pending;
                _emotionStart = now;
                _nextMessage = now + random(800, 2500);
            }
            _shutter = 0.0f;
            _nextBlink = now + random(3000, 5000);
        }
    }
    else
    {
        _shutter = 0.0f;
        updateBlink(now);
    }

    updateGaze(now);
    updateMessage(now);
    drawFace(now);
}

void BmoFace::updateBlink(uint32_t now)
{
    if (_emotion != EmotionState::Idle)
    {
        _blinkActive = false;
        _blink = 0.0f;
        return;
    }

    if (!_blinkActive && now >= _nextBlink)
    {
        _blinkActive = true;
        _blinkStart = now;
        _blinkLength = random(160, 230);
    }

    if (_blinkActive)
    {
        uint32_t elapsed = now - _blinkStart;

        if (elapsed >= _blinkLength)
        {
            _blinkActive = false;
            _blink = 0.0f;
            _nextBlink = now + random(3000, 5000); // раз в 3–5 секунд
        }
        else
        {
            float p = (float)elapsed / (float)_blinkLength;

            if (p < 0.45f)      _blink = p / 0.45f;
            else if (p < 0.55f) _blink = 1.0f;
            else                _blink = 1.0f - (p - 0.55f) / 0.45f;
        }
    }
}

void BmoFace::updateGaze(uint32_t now)
{
    if (_emotion == EmotionState::Idle)
    {
        if (now >= _nextGaze)
        {
            // Взгляд переводится нечасто: раз в 3.5–8 секунд.
            _nextGaze = now + random(3500, 8000);

            int r = random(0, 100);

            if (r < 45)
            {
                // Чаще всего смотрит прямо.
                _targetX = 0.0f;
                _targetY = 0.0f;
            }
            else if (r < 80)
            {
                // Иногда уходит влево-вправо.
                _targetX = (float)random(-5, 6);
                _targetY = 0.0f;
            }
            else
            {
                // И совсем иногда — вниз.
                _targetX = (float)random(-4, 5);
                _targetY = (float)random(1, 4);
            }
        }
    }
    else
    {
        _targetX = 0.0f;
        _targetY = 0.0f;
    }

    _gazeX += (_targetX - _gazeX) * 0.25f;
    _gazeY += (_targetY - _gazeY) * 0.25f;

    // Лёгкое смещение всего лица: 1–2 px, плавно следует за взглядом.
    _swayX = (int16_t)lroundf(_gazeX * 0.4f);
    _swayY = (int16_t)lroundf(_gazeY * 0.4f);
}

void BmoFace::updateMessage(uint32_t now)
{
    // Закончилась текущая реплика.
    if (_message != nullptr && (int32_t)(now - _messageUntil) >= 0)
    {
        _message = nullptr;
        _nextMessage = now + random(9000, 22000);
    }

    // Пора сказать что-нибудь новое.
    if (_message == nullptr && !_transition &&
        (int32_t)(now - _nextMessage) >= 0)
    {
        _message = pickMessage(_emotion);
        _messageStart = now;
        _messageUntil = now + random(3500, 5500);
    }
}

void BmoFace::drawMessage(uint32_t now)
{
    if (_message == nullptr) return;
    if ((int32_t)(now - _messageUntil) >= 0) return;

    // Пузырь появляется и исчезает, «вырастая» снизу.
    constexpr int16_t FULL_H = 18;
    constexpr uint32_t ANIM_MS = 120;

    uint32_t elapsed = now - _messageStart;
    uint32_t remaining = _messageUntil - now;

    int16_t h = FULL_H;

    if (elapsed < ANIM_MS)
    {
        h = (int16_t)((float)FULL_H * (float)elapsed / (float)ANIM_MS);
    }
    else if (remaining < ANIM_MS)
    {
        h = (int16_t)((float)FULL_H * (float)remaining / (float)ANIM_MS);
    }

    if (h < 2) h = 2;

    const int16_t x = 3;
    const int16_t w = SCREEN_W - 6;
    const int16_t bottom = FACE_Y + FACE_H - 2;
    const int16_t y = bottom - h;

    _gfx.fillRoundRect(x, y, w, h, 4, DARK);

    // Хвостик пузыря, когда он полностью раскрыт.
    if (h >= FULL_H - 2)
    {
        _gfx.fillTriangle(58, y, 70, y, 64, y - 5, DARK);
    }

    if (h < 14) return;

    // Текст светлый на тёмном пузыре.
    int16_t tw = ruTextWidth(_message);
    int16_t tx = x + (w - tw) / 2;
    int16_t ty = y + (h - (int16_t)RU_FONT_H) / 2;

    drawRuText(_message, tx, ty, GLOW);
}

void BmoFace::drawRuGlyph(uint8_t index, int16_t x, int16_t y, uint16_t color)
{
    if (index >= 41) return;

    for (uint8_t row = 0; row < RU_FONT_H; row++)
    {
        uint8_t bits = pgm_read_byte(&RU_FONT[index][row]);
        if (bits == 0) continue;

        for (uint8_t col = 0; col < RU_FONT_W; col++)
        {
            if (bits & (1u << col))
            {
                _gfx.drawPixel(x + col, y + row, color);
            }
        }
    }
}

int16_t BmoFace::ruTextWidth(const char* text)
{
    if (text == nullptr) return 0;

    const uint8_t* p = reinterpret_cast<const uint8_t*>(text);
    int16_t count = 0;

    while (*p)
    {
        uint8_t b = *p++;

        if (b < 0x80)
        {
            count++;
        }
        else if ((b & 0xE0) == 0xC0)
        {
            if (*p) { p++; count++; }
        }
        else if ((b & 0xF0) == 0xE0)
        {
            if (p[0] && p[1]) { p += 2; count++; }
        }
    }

    return (count > 0) ? (int16_t)(count * RU_ADVANCE - 1) : 0;
}

void BmoFace::drawRuText(const char* text, int16_t x, int16_t y, uint16_t color)
{
    if (text == nullptr) return;

    const uint8_t* p = reinterpret_cast<const uint8_t*>(text);

    while (*p)
    {
        uint32_t cp;
        uint8_t b = *p++;

        if (b < 0x80)
        {
            cp = b;
        }
        else if ((b & 0xE0) == 0xC0)
        {
            if (*p == 0) break;
            cp = ((uint32_t)(b & 0x1F) << 6) | (uint32_t)(*p++ & 0x3F);
        }
        else if ((b & 0xF0) == 0xE0)
        {
            if (p[0] == 0 || p[1] == 0) break;
            cp = ((uint32_t)(b & 0x0F) << 12)
                 | ((uint32_t)(p[0] & 0x3F) << 6)
                 | (uint32_t)(p[1] & 0x3F);
            p += 2;
        }
        else
        {
            continue;
        }

        int gi = ruGlyphIndex(cp);
        drawRuGlyph((uint8_t)((gi >= 0) ? gi : 35), x, y, color);

        x += RU_ADVANCE;
    }
}

void BmoFace::drawFace(uint32_t now)
{
    _gfx.fillScreen(DARK);

    // В Idle всё лицо едва заметно смещается вслед за взглядом.
    int16_t ox = (_emotion == EmotionState::Idle) ? _swayX : 0;
    int16_t oy = (_emotion == EmotionState::Idle) ? _swayY : 0;

    // Инвертированная графика: светящееся лицо, тёмные элементы.
    _gfx.fillRoundRect(FACE_X + ox, FACE_Y + oy, FACE_W, FACE_H, FACE_R, GLOW);

    switch (_emotion)
    {
    case EmotionState::Happy:    drawHappy(now);    break;
    case EmotionState::Crying:   drawCrying(now);   break;
    case EmotionState::Angry:    drawAngry(now);    break;
    case EmotionState::Dizzy:    drawDizzy(now);    break;

    case EmotionState::Idle:
    default:                     drawIdle();        break;
    }

    drawMessage(now);
    drawShutter();
}

void BmoFace::drawIdle()
{
    drawRoundedEye(EYE_LX, EYE_CY, 1.0f - _blink);
    drawRoundedEye(EYE_RX, EYE_CY, 1.0f - _blink);

    drawSmile(MOUTH_X + _swayX, 48 + _swayY, 12, 4, 2);
}

void BmoFace::drawHappy(uint32_t now)
{
    // Радостный «подскок»: черты лица слегка прыгают.
    int16_t bob = (int16_t)lroundf(2.0f * sinf((float)now * 0.012f));

    // Рот «смеётся»: периодически открывается шире.
    float laugh = 0.5f + 0.5f * sinf((float)now * 0.009f);
    int16_t mouthRx = 14 + (int16_t)(2.0f * laugh);
    int16_t mouthRy = 8 + (int16_t)(3.0f * laugh);

    fillLowerEllipse(MOUTH_X, 43 + bob, mouthRx, mouthRy, DARK);

    drawHappyEye(EYE_LX, EYE_CY + bob - 2);
    drawHappyEye(EYE_RX, EYE_CY + bob - 2);

    // Искорки вокруг вспыхивают по очереди.
    const int16_t sx[] = {18, 110, 64, 24, 104};
    const int16_t sy[] = {18, 20, 9, 46, 46};

    for (uint8_t i = 0; i < 5; i++)
    {
        float p = fmodf((float)now * 0.0025f + (float)i * 0.27f, 1.0f);

        if (p < 0.55f)
        {
            int16_t r = 2 + (int16_t)(2.0f * sinf(p / 0.55f * 3.14159f));
            drawSparkle(sx[i], sy[i], r);
        }
    }
}

void BmoFace::drawCrying(uint32_t now)
{
    // Зажмуренные «плачущие» глаза-дуги.
    drawSadEye(EYE_LX, EYE_CY);
    drawSadEye(EYE_RX, EYE_CY);

    // Дрожащий рот дугой вниз.
    int16_t tremble = (int16_t)lroundf(sinf((float)now * 0.05f));
    drawFrown(MOUTH_X + tremble, 51, 12, 5, 2);

    // Вода поднимается за ~5.5 с, держится и за ~1.5 с утекает.
    uint32_t elapsed = now - _emotionStart;
    float cycle = (float)(elapsed % 7000) / 7000.0f;

    float rise;
    if (cycle < 0.8f) rise = cycle / 0.8f;
    else              rise = 1.0f - (cycle - 0.8f) / 0.2f;

    int16_t waterLevel = (int16_t)(rise * 46.0f);
    int16_t waterTop = FACE_Y + FACE_H - 1 - waterLevel;

    // Слёзы летят из глаз к поверхности воды.
    const int16_t eyeBottom = EYE_CY + 6;

    if (waterTop > eyeBottom + 3)
    {
        drawFallingTear(EYE_LX - 5, eyeBottom, waterTop, now, 0.00f);
        drawFallingTear(EYE_LX + 5, eyeBottom, waterTop, now, 0.37f);
        drawFallingTear(EYE_RX - 5, eyeBottom, waterTop, now, 0.19f);
        drawFallingTear(EYE_RX + 5, eyeBottom, waterTop, now, 0.56f);
    }

    // Вода заливает экран снизу вверх волной.
    if (waterLevel > 0)
    {
        drawWater(waterTop, now);
    }
}

void BmoFace::drawAngry(uint32_t now)
{
    // Всё лицо мелко трясётся от злости.
    int16_t jx = (int16_t)lroundf(1.5f * sinf((float)now * 0.075f));
    int16_t jy = (int16_t)lroundf(1.0f * cosf((float)now * 0.113f));

    const int16_t outerL = EYE_LX - 11 + jx;
    const int16_t innerL = EYE_LX + 9 + jx;
    const int16_t innerR = EYE_RX - 9 + jx;
    const int16_t outerR = EYE_RX + 11 + jx;

    const int16_t top    = 15 + jy;
    const int16_t mid    = 23 + jy;
    const int16_t bottom = 37 + jy;

    // Скошенные к центру верхние веки.
    _gfx.fillTriangle(outerL, top, innerL, mid, innerL, bottom, DARK);
    _gfx.fillTriangle(outerL, top, innerL, bottom, outerL, bottom, DARK);

    _gfx.fillTriangle(innerR, mid, outerR, top, outerR, bottom, DARK);
    _gfx.fillTriangle(innerR, mid, outerR, bottom, innerR, bottom, DARK);

    // Недовольный дрожащий рот дугой вниз.
    drawFrown(MOUTH_X + jx, 51 + jy, 14, 5, 2);

    // Пульсирующая «вздутая вена» на лбу.
    if (((now / 200) % 2) == 0)
    {
        int16_t vx = 104;
        int16_t vy = 11 + jy;

        _gfx.drawFastVLine(vx, vy, 6, DARK);
        _gfx.drawFastHLine(vx - 3, vy + 3, 7, DARK);
    }

    // Пар валит из «ушей».
    drawSteam(now);
}

void BmoFace::drawDizzy(uint32_t now)
{
    float phase = fmodf((float)now * 0.006f, BMO_TWO_PI);

    _gfx.drawCircle(EYE_LX, EYE_CY, 13, DARK);
    _gfx.drawCircle(EYE_RX, EYE_CY, 13, DARK);

    // Спирали вращаются в разные стороны.
    drawSpiral(EYE_LX, EYE_CY, 10.0f, phase);
    drawSpiral(EYE_RX, EYE_CY, 10.0f, -phase);

    // Растерянный приоткрытый рот.
    drawRing(MOUTH_X, 51, 6, 4, DARK, GLOW);
}

// --------------------------------------------------------------------------
// Векторные примитивы
// --------------------------------------------------------------------------

void BmoFace::fillEllipse(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t color)
{
    if (rx <= 0 || ry <= 0) return;

    for (int16_t y = -ry; y <= ry; y++)
    {
        float k = 1.0f - (float)(y * y) / (float)(ry * ry);
        if (k <= 0.0f) continue;

        int16_t w = (int16_t)(rx * sqrtf(k));
        _gfx.drawFastHLine(cx - w, cy + y, 2 * w + 1, color);
    }
}

void BmoFace::fillLowerEllipse(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t color)
{
    if (rx <= 0 || ry <= 0) return;

    for (int16_t y = 0; y <= ry; y++)
    {
        float k = 1.0f - (float)(y * y) / (float)(ry * ry);
        if (k <= 0.0f) continue;

        int16_t w = (int16_t)(rx * sqrtf(k));
        _gfx.drawFastHLine(cx - w, cy + y, 2 * w + 1, color);
    }
}

void BmoFace::drawRing(int16_t cx, int16_t cy, int16_t rx, int16_t ry,
                       uint16_t color, uint16_t bg)
{
    fillEllipse(cx, cy, rx, ry, color);
    if (rx > 2 && ry > 2)
    {
        fillEllipse(cx, cy, rx - 2, ry - 2, bg);
    }
}

void BmoFace::drawSmile(int16_t cx, int16_t cy, int16_t halfW, int16_t depth,
                        uint8_t thickness)
{
    for (int16_t x = -halfW; x <= halfW; x++)
    {
        float t = (float)x / (float)halfW;
        int16_t y = cy + (int16_t)(depth * (1.0f - t * t));

        for (uint8_t k = 0; k < thickness; k++)
        {
            _gfx.drawPixel(cx + x, y + k, DARK);
        }
    }
}

void BmoFace::drawFrown(int16_t cx, int16_t cy, int16_t halfW, int16_t depth,
                        uint8_t thickness)
{
    for (int16_t x = -halfW; x <= halfW; x++)
    {
        float t = (float)x / (float)halfW;
        int16_t y = cy - (int16_t)(depth * (1.0f - t * t));

        for (uint8_t k = 0; k < thickness; k++)
        {
            _gfx.drawPixel(cx + x, y + k, DARK);
        }
    }
}

void BmoFace::drawRoundedEye(int16_t cx, int16_t cy, float openness)
{
    constexpr int16_t EYE_W = 18;
    constexpr int16_t EYE_H = 26;
    constexpr int16_t EYE_R = 7;

    int16_t h = (int16_t)(EYE_H * openness + 0.5f);
    if (h < 2) h = 2;

    int16_t x = cx - EYE_W / 2 + (int16_t)_gazeX + _swayX;
    int16_t y = cy - EYE_H / 2 + (int16_t)_gazeY + _swayY + (EYE_H - h);
    int16_t r = EYE_R;
    if (r > h / 2) r = h / 2;

    _gfx.fillRoundRect(x, y, EYE_W, h, r, DARK);
}

void BmoFace::drawHappyEye(int16_t cx, int16_t cy)
{
    // Дуга ^: центр выше, края ниже.
    for (int16_t x = -12; x <= 12; x++)
    {
        int16_t y = cy - 7 + (x * x) / 18;

        for (uint8_t k = 0; k < 3; k++)
        {
            _gfx.drawPixel(cx + x, y + k, DARK);
        }
    }
}

void BmoFace::drawSpiral(int16_t cx, int16_t cy, float radius, float phase)
{
    constexpr int STEPS = 44;
    constexpr float TURNS = 2.5f;

    float prevX = (float)cx;
    float prevY = (float)cy;

    for (int i = 1; i <= STEPS; i++)
    {
        float t = (float)i / (float)STEPS;
        float a = t * TURNS * BMO_TWO_PI + phase;
        float r = radius * t;

        float x = (float)cx + r * cosf(a);
        float y = (float)cy + r * sinf(a);

        _gfx.drawLine((int16_t)prevX, (int16_t)prevY, (int16_t)x, (int16_t)y, DARK);

        prevX = x;
        prevY = y;
    }
}

void BmoFace::drawSadEye(int16_t cx, int16_t cy)
{
    // Дуга «∩»: центр выше, края опущены — плачущий зажмуренный глаз.
    for (int16_t x = -12; x <= 12; x++)
    {
        int16_t y = cy - 4 + (x * x) / 22;

        for (uint8_t k = 0; k < 3; k++)
        {
            _gfx.drawPixel(cx + x, y + k, DARK);
        }
    }
}

void BmoFace::drawSparkle(int16_t cx, int16_t cy, int16_t r)
{
    if (r < 1) r = 1;

    _gfx.drawFastVLine(cx, cy - r, 2 * r + 1, DARK);
    _gfx.drawFastHLine(cx - r, cy, 2 * r + 1, DARK);
}

void BmoFace::drawSteam(uint32_t now)
{
    const int16_t baseX[2] = {16, 112};

    for (uint8_t side = 0; side < 2; side++)
    {
        for (uint8_t i = 0; i < 3; i++)
        {
            float p = fmodf((float)now * 0.0011f
                            + (float)i * 0.33f
                            + (float)side * 0.17f, 1.0f);

            int16_t x = baseX[side]
                        + (int16_t)lroundf(3.0f * sinf(p * BMO_TWO_PI + (float)i));
            int16_t y = 34 - (int16_t)(p * 26.0f);
            int16_t r = 2 + (int16_t)(p * 2.0f);

            drawRing(x, y, r, r, DARK, GLOW);
        }
    }
}

void BmoFace::drawWater(int16_t top, uint32_t now)
{
    const int16_t bottom = FACE_Y + FACE_H - 1;

    for (int16_t x = FACE_X; x < FACE_X + FACE_W; x++)
    {
        int16_t y = top
                    + (int16_t)lroundf(2.0f * sinf((float)x * 0.20f
                                                   + (float)now * 0.006f));
        if (y < FACE_Y) y = FACE_Y;
        if (y > bottom) y = bottom;

        _gfx.drawFastVLine(x, y, bottom - y + 1, DARK);
    }
}

void BmoFace::drawFallingTear(int16_t x, int16_t fromY, int16_t toY,
                              uint32_t now, float phase)
{
    if (toY <= fromY + 2) return;

    float p = fmodf((float)now * 0.0016f + phase, 1.0f);
    int16_t y = fromY + (int16_t)(p * (float)(toY - fromY));

    // Капля и короткий след над ней.
    _gfx.fillCircle(x, y, 1, DARK);
    _gfx.drawFastVLine(x, y - 3, 3, DARK);
}

void BmoFace::drawShutter()
{
    if (_shutter <= 0.0f) return;

    int16_t cover = (int16_t)((float)FACE_H * _shutter * 0.5f + 0.5f);
    if (cover <= 0) return;

    _gfx.fillRect(FACE_X, FACE_Y, FACE_W, cover, DARK);
    _gfx.fillRect(FACE_X, FACE_Y + FACE_H - cover, FACE_W, cover, DARK);
}
