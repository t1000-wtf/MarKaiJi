#include "cat_personality.h"

namespace
{
    uint32_t prngState = 0x9E3779B9UL;

    struct BehaviorOption
    {
        CatState state;
        uint8_t weight;
        uint32_t minDurationMs;
        uint32_t maxDurationMs;
    };

    // Tabela de probabilidades para comportamentos espontâneos a partir do IDLE
    constexpr BehaviorOption SPONTANEOUS_TABLE[] = {
        {CatState::LOOK_LEFT,  28, LOOK_DURATION_MIN_MS,    LOOK_DURATION_MAX_MS},
        {CatState::LOOK_RIGHT, 28, LOOK_DURATION_MIN_MS,    LOOK_DURATION_MAX_MS},
        {CatState::CURIOUS,    26, CURIOUS_DURATION_MIN_MS, CURIOUS_DURATION_MAX_MS},
        {CatState::PAW_UP,     12, PAW_UP_DURATION_MS,      PAW_UP_DURATION_MS + 300},
        {CatState::SHAKE,       6, SHAKE_DURATION_MS,       SHAKE_DURATION_MS + 200},
    };
    constexpr uint8_t SPONTANEOUS_COUNT = sizeof(SPONTANEOUS_TABLE) / sizeof(SPONTANEOUS_TABLE[0]);
} // namespace

uint32_t catRandRange(uint32_t minVal, uint32_t maxVal)
{
    if (maxVal <= minVal)
    {
        return minVal;
    }
    prngState ^= prngState << 13;
    prngState ^= prngState >> 17;
    prngState ^= prngState << 5;
    return minVal + (prngState % (maxVal - minVal + 1));
}

void initPersonality(CatContext &ctx, uint32_t seed, uint32_t nowMs)
{
    if (seed != 0)
    {
        prngState ^= seed;
    }
    ctx.personality.lastSpontaneous = CatState::IDLE;
    ctx.personality.consecutiveCount = 0;
    scheduleNextBlink(ctx, nowMs);
    scheduleNextSpontaneous(ctx, nowMs);
}

void scheduleNextBlink(CatContext &ctx, uint32_t nowMs)
{
    ctx.personality.nextBlinkAtMs = nowMs + catRandRange(BLINK_INTERVAL_MIN_MS, BLINK_INTERVAL_MAX_MS);
}

void scheduleNextSpontaneous(CatContext &ctx, uint32_t nowMs)
{
    ctx.personality.nextSpontaneousAtMs = nowMs + catRandRange(SPONTANEOUS_MIN_MS, SPONTANEOUS_MAX_MS);
}

CatState pickSpontaneousBehavior(CatContext &ctx, uint32_t &outDurationMs)
{
    // Soma pesos excluindo o último comportamento executado para evitar repetição consecutiva
    uint32_t totalWeight = 0;
    for (uint8_t i = 0; i < SPONTANEOUS_COUNT; ++i)
    {
        if (SPONTANEOUS_TABLE[i].state != ctx.personality.lastSpontaneous)
        {
            totalWeight += SPONTANEOUS_TABLE[i].weight;
        }
    }

    if (totalWeight == 0)
    {
        outDurationMs = LOOK_DURATION_MIN_MS;
        return CatState::LOOK_LEFT;
    }

    uint32_t roll = catRandRange(0, totalWeight - 1);
    for (uint8_t i = 0; i < SPONTANEOUS_COUNT; ++i)
    {
        if (SPONTANEOUS_TABLE[i].state == ctx.personality.lastSpontaneous)
        {
            continue;
        }
        if (roll < SPONTANEOUS_TABLE[i].weight)
        {
            const auto &opt = SPONTANEOUS_TABLE[i];
            outDurationMs = catRandRange(opt.minDurationMs, opt.maxDurationMs);
            ctx.personality.lastSpontaneous = opt.state;
            return opt.state;
        }
        roll -= SPONTANEOUS_TABLE[i].weight;
    }

    outDurationMs = LOOK_DURATION_MIN_MS;
    return CatState::LOOK_LEFT;
}
