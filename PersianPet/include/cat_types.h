#pragma once

#include <stdint.h>

// Dimensões físicas do display M5StickC Plus 2 em rotação 1 (landscape)
constexpr int SCREEN_W = 240;
constexpr int SCREEN_H = 135;

// Faixa superior do relógio RTC (y = 0..14) e área reservada ao gato (y = 15..134)
constexpr int CLOCK_H = 15;
constexpr int CAT_AREA_TOP = CLOCK_H;
constexpr int CAT_AREA_H = SCREEN_H - CAT_AREA_TOP; // 120 px

// Dimensões dos sprites RGB565 em cat_sprites_fixed.h e cat_fall_sprites.h
constexpr int CAT_W = 120;
constexpr int CAT_H = 120;
constexpr uint8_t CAT_FRAME_TOTAL = 9;
constexpr uint8_t CAT_FALL_FRAME_TOTAL = 12;

// Níveis de brilho (20%, 40%, 60%, 80%, 100%) mapeados para M5GFX (0..255)
constexpr uint8_t BRIGHTNESS_LEVEL_COUNT = 5;
constexpr uint8_t BRIGHTNESS_PERCENTAGES[BRIGHTNESS_LEVEL_COUNT] = {20, 40, 60, 80, 100};
constexpr uint8_t BRIGHTNESS_VALUES[BRIGHTNESS_LEVEL_COUNT] = {51, 102, 153, 204, 255};
constexpr uint8_t DEFAULT_BRIGHTNESS_INDEX = 2; // 60%

// Posição base centralizada na área útil abaixo do relógio
constexpr int CAT_BASE_X = (SCREEN_W - CAT_W) / 2;                      // 60
constexpr int CAT_BASE_Y = CAT_AREA_TOP + ((CAT_AREA_H - CAT_H) / 2);   // 15

// Área à direita do gato para indicador flutuante "Zzz" durante o sono
constexpr int ZZZ_X = CAT_BASE_X + CAT_W + 6;
constexpr int ZZZ_BASE_Y = CAT_BASE_Y + 34;
constexpr int ZZZ_W = SCREEN_W - ZZZ_X - 2;
constexpr int ZZZ_H = 44;

// Temporizações não bloqueantes centralizadas (ms)
constexpr uint32_t BATTERY_UPDATE_INTERVAL_MS = 30000;  // Atualiza bateria a cada 30 s
constexpr uint32_t INACTIVITY_TO_SLEEP_MS = 40000;      // 40 s sem interação -> SLEEP
constexpr uint32_t DISPLAY_IDLE_TIMEOUT_MS = 60000;     // 60 s sem interação -> apaga display
constexpr uint32_t INTERACTION_COMBO_RESET_MS = 10000;  // Reseta sequência de toques após 10 s

constexpr uint32_t BLINK_DURATION_MS = 150;
constexpr uint32_t LOOK_DURATION_MIN_MS = 950;
constexpr uint32_t LOOK_DURATION_MAX_MS = 1550;
constexpr uint32_t CURIOUS_DURATION_MIN_MS = 1100;
constexpr uint32_t CURIOUS_DURATION_MAX_MS = 1750;
constexpr uint32_t PAW_UP_DURATION_MS = 1200;
constexpr uint32_t STRETCH_DURATION_MS = 1650;
constexpr uint32_t SHAKE_DURATION_MS = 1600;
constexpr uint32_t SHAKE_REACTION_DURATION_MS = 2200;

constexpr uint32_t IDLE_SUB_POSE_MIN_MS = 1900;
constexpr uint32_t IDLE_SUB_POSE_MAX_MS = 3700;
constexpr uint32_t BLINK_INTERVAL_MIN_MS = 2200;
constexpr uint32_t BLINK_INTERVAL_MAX_MS = 5200;
constexpr uint32_t SPONTANEOUS_MIN_MS = 3200;
constexpr uint32_t SPONTANEOUS_MAX_MS = 6500;
constexpr uint32_t SLEEP_SHIFT_MIN_MS = 2600;
constexpr uint32_t SLEEP_SHIFT_MAX_MS = 4500;
constexpr uint32_t BREATH_PERIOD_MS = 2800;
constexpr uint32_t SLEEP_BREATH_PERIOD_MS = 4200;

// Debounce e limites do acelerômetro (evita que pequenas oscilações impeçam modo ocioso)
constexpr uint32_t BTN_DEBOUNCE_GUARD_MS = 220;
constexpr uint32_t SHAKE_COOLDOWN_MS = 3000;
constexpr float SHAKE_TRIGGER_G = 0.60f;
constexpr float ACTIVITY_DELTA_G = 0.30f;

// Filtragem e histerese para rotação automática via IMU
constexpr float ROTATION_TRIGGER_G = 0.62f;
constexpr float ROTATION_FLAT_Z_MAX_G = 0.82f;
constexpr float ROTATION_MAG_MIN_G = 0.72f;
constexpr float ROTATION_MAG_MAX_G = 1.28f;
constexpr uint32_t ROTATION_DEBOUNCE_MS = 280;

// Máquina de estados completa do gatinho virtual (10 estados)
enum class CatState : uint8_t
{
    IDLE = 0,
    BLINK,
    LOOK_LEFT,
    LOOK_RIGHT,
    CURIOUS,
    SHAKE,
    PAW_UP,
    SLEEP,
    STRETCH,
    FALL_RECOVERY
};

enum class InteractionType : uint8_t
{
    NONE = 0,
    BUTTON_TAP,
    IMU_MOTION,
    IMU_SHAKE
};

struct RenderCache
{
    int frame = -1;
    bool useFallSet = false;
    int x = -9999;
    int y = -9999;
    int zzzY = -9999;
    uint8_t zzzLevel = 0;
    int hour = -1;
    int minute = -1;
    int batteryPct = -1;
    uint32_t lastBatteryUpdateMs = 0;
    int brightnessIndex = -1;
    int rotation = -1;
    bool displayOn = true;
};

struct PersonalityState
{
    CatState lastSpontaneous = CatState::IDLE;
    uint32_t nextSpontaneousAtMs = 0;
    uint32_t nextBlinkAtMs = 0;
    uint8_t consecutiveCount = 0;
};

struct CatContext
{
    CatState state = CatState::IDLE;
    CatState previousState = CatState::IDLE;

    uint32_t stateStartMs = 0;
    uint32_t stateDurationMs = 0;
    bool isReaction = false; // Impede comportamentos espontâneos durante reações

    // Interação e inatividade
    uint32_t lastInteractionMs = 0;
    uint32_t lastTapMs = 0;
    uint8_t tapComboCount = 0;
    uint32_t sleepEnteredMs = 0;

    // Movimento / IMU e rotação automática
    uint32_t lastShakeMs = 0;
    uint32_t lastBtnActionMs = 0;
    float shakeIntensity = 0.5f;
    float filtAx = 0.0f;
    float filtAy = 0.0f;
    float filtAz = 0.0f;
    bool imuFilterInitialized = false;
    uint8_t displayRotation = 1;
    uint8_t pendingRotation = 1;
    bool rotationSwitchPending = false;
    uint8_t candidateRotation = 1;
    uint32_t candidateRotationSinceMs = 0;

    // Controle de brilho (0..4 -> 20%..100%)
    uint8_t brightnessIndex = DEFAULT_BRIGHTNESS_INDEX;

    // Sub-animações internas
    uint8_t idleSubFrame = 0; // Alterna 0 e 1 no IDLE
    uint32_t nextIdleSubSwitchAtMs = 0;
    int8_t sleepBodyShiftX = 0;
    uint32_t nextSleepShiftAtMs = 0;
    uint8_t fallFrameIndex = 0;
    uint32_t fallFrameStartMs = 0;

    PersonalityState personality;
    RenderCache cache;
};

// Comparação segura contra rollover de millis()
inline bool isTimeReached(uint32_t nowMs, uint32_t targetMs)
{
    return static_cast<int32_t>(nowMs - targetMs) >= 0;
}
