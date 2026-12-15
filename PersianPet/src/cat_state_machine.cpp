#include "cat_state_machine.h"

#include <math.h>
#include "cat_personality.h"
#include "cat_renderer.h"

#ifndef PI
#define PI 3.14159265358979323846f
#endif

namespace
{
    // Duração individual (ms) para cada um dos 12 quadros de queda e recuperação
    constexpr uint16_t FALL_FRAME_DURATIONS_MS[CAT_FALL_FRAME_TOTAL] = {
        120, // 01: perde o equilíbrio
        140, // 02: surpresa no início da queda
        150, // 03: gira de cabeça para baixo
        130, // 04: torce o corpo no ar
        120, // 05: inicia recuperação de postura
        110, // 06: desce em direção ao chão
        100, // 07: estende as patas
        170, // 08: impacto / poeira da aterrissagem
        190, // 09: agachado absorvendo impacto
        150, // 10: começa a se levantar
        150, // 11: em pé alerta
        160  // 12: postura normal estabilizada
    };

    // Deslocamento vertical sutil por quadro para dar sensação física de queda e pouso
    constexpr int8_t FALL_FRAME_OFFSET_Y[CAT_FALL_FRAME_TOTAL] = {
        -2, -3, -1, 1, 0, 2, 3, 4, 4, 2, 0, 0
    };
} // namespace

void initCatStateMachine(CatContext &ctx, uint32_t nowMs)
{
    ctx.state = CatState::IDLE;
    ctx.previousState = CatState::IDLE;
    ctx.stateStartMs = nowMs;
    ctx.stateDurationMs = 0;
    ctx.isReaction = false;
    ctx.idleSubFrame = 0;
    ctx.nextIdleSubSwitchAtMs = nowMs + catRandRange(IDLE_SUB_POSE_MIN_MS, IDLE_SUB_POSE_MAX_MS);
    ctx.lastInteractionMs = nowMs;
}

void transitionToState(CatContext &ctx, CatState nextState, uint32_t nowMs, uint32_t durationMs, bool isReaction)
{
    // Salva estado anterior válido para retorno (ex.: BLINK ou SHAKE)
    if (ctx.state != CatState::BLINK && nextState != CatState::IDLE)
    {
        ctx.previousState = (ctx.state == CatState::SLEEP) ? CatState::IDLE : ctx.state;
    }
    else if (nextState == CatState::IDLE)
    {
        ctx.previousState = CatState::IDLE;
    }

    ctx.state = nextState;
    ctx.stateStartMs = nowMs;
    ctx.stateDurationMs = durationMs;
    ctx.isReaction = isReaction;

    switch (nextState)
    {
    case CatState::IDLE:
        ctx.isReaction = false;
        ctx.nextIdleSubSwitchAtMs = nowMs + catRandRange(IDLE_SUB_POSE_MIN_MS, IDLE_SUB_POSE_MAX_MS);
        scheduleNextBlink(ctx, nowMs);
        scheduleNextSpontaneous(ctx, nowMs);
        break;

    case CatState::SLEEP:
        ctx.isReaction = false;
        ctx.sleepEnteredMs = nowMs;
        ctx.sleepBodyShiftX = 0;
        ctx.nextSleepShiftAtMs = nowMs + catRandRange(SLEEP_SHIFT_MIN_MS, SLEEP_SHIFT_MAX_MS);
        ctx.cache.zzzY = -9999;
        ctx.cache.zzzLevel = 0;
        break;

    case CatState::FALL_RECOVERY:
        ctx.isReaction = true;
        ctx.fallFrameIndex = 0;
        ctx.fallFrameStartMs = nowMs;
        break;

    default:
        break;
    }
}

void updateCatStateMachine(CatContext &ctx, uint32_t nowMs)
{
    // Reseta combo de toques se passou muito tempo desde o último toque
    if (ctx.tapComboCount > 0 && (nowMs - ctx.lastTapMs) >= INTERACTION_COMBO_RESET_MS)
    {
        ctx.tapComboCount = 0;
    }

    // Verifica entrada em sono por inatividade prolongada (apenas se não estiver dormindo nem reagindo)
    if (ctx.state != CatState::SLEEP &&
        !ctx.isReaction &&
        (nowMs - ctx.lastInteractionMs) >= INACTIVITY_TO_SLEEP_MS)
    {
        transitionToState(ctx, CatState::SLEEP, nowMs);
    }

    // Modo ocioso do display: apaga a tela após 60s sem interação, mantendo a máquina de estados ativa
    if (ctx.cache.displayOn &&
        (nowMs - ctx.lastInteractionMs) >= DISPLAY_IDLE_TIMEOUT_MS)
    {
        setDisplayPower(ctx, false, nowMs);
    }

    switch (ctx.state)
    {
    case CatState::IDLE:
    {
        // Alterna naturalmente entre frame 0 e frame 1
        if (isTimeReached(nowMs, ctx.nextIdleSubSwitchAtMs))
        {
            ctx.idleSubFrame = (ctx.idleSubFrame == 0) ? 1 : 0;
            ctx.nextIdleSubSwitchAtMs = nowMs + catRandRange(IDLE_SUB_POSE_MIN_MS, IDLE_SUB_POSE_MAX_MS);
        }

        // Pisca ocasionalmente em intervalos aleatórios
        if (isTimeReached(nowMs, ctx.personality.nextBlinkAtMs))
        {
            transitionToState(ctx, CatState::BLINK, nowMs, BLINK_DURATION_MS, false);
            return;
        }

        // Executa comportamento espontâneo se chegou a hora
        if (isTimeReached(nowMs, ctx.personality.nextSpontaneousAtMs))
        {
            uint32_t durationMs = 0;
            const CatState nextBehavior = pickSpontaneousBehavior(ctx, durationMs);
            transitionToState(ctx, nextBehavior, nowMs, durationMs, false);
            return;
        }
        break;
    }

    case CatState::BLINK:
    {
        if ((nowMs - ctx.stateStartMs) >= ctx.stateDurationMs)
        {
            const CatState returnState = (ctx.previousState == CatState::SLEEP) ? CatState::IDLE : ctx.previousState;
            transitionToState(ctx, returnState, nowMs);
        }
        break;
    }

    case CatState::LOOK_LEFT:
    case CatState::LOOK_RIGHT:
    case CatState::CURIOUS:
    case CatState::PAW_UP:
    case CatState::STRETCH:
    {
        if ((nowMs - ctx.stateStartMs) >= ctx.stateDurationMs)
        {
            transitionToState(ctx, CatState::IDLE, nowMs);
        }
        break;
    }

    case CatState::SHAKE:
    {
        if ((nowMs - ctx.stateStartMs) >= ctx.stateDurationMs)
        {
            const CatState returnState = (ctx.previousState == CatState::SLEEP || ctx.previousState == CatState::SHAKE)
                                             ? CatState::IDLE
                                             : ctx.previousState;
            transitionToState(ctx, returnState, nowMs);
        }
        break;
    }

    case CatState::SLEEP:
    {
        // Pequenas variações laterais durante o sono
        if (isTimeReached(nowMs, ctx.nextSleepShiftAtMs))
        {
            const int32_t shift = static_cast<int32_t>(catRandRange(0, 2)) - 1;
            ctx.sleepBodyShiftX = static_cast<int8_t>(shift * 2);
            ctx.nextSleepShiftAtMs = nowMs + catRandRange(SLEEP_SHIFT_MIN_MS, SLEEP_SHIFT_MAX_MS);
        }
        break;
    }

    case CatState::FALL_RECOVERY:
    {
        if (ctx.fallFrameIndex >= CAT_FALL_FRAME_TOTAL)
        {
            if (ctx.rotationSwitchPending)
            {
                applyDisplayRotation(ctx, ctx.pendingRotation);
                ctx.rotationSwitchPending = false;
            }
            transitionToState(ctx, CatState::IDLE, nowMs);
            return;
        }

        const uint32_t frameDur = FALL_FRAME_DURATIONS_MS[ctx.fallFrameIndex];
        if ((nowMs - ctx.fallFrameStartMs) >= frameDur)
        {
            ctx.fallFrameStartMs += frameDur;
            // Evita acúmulo caso tenha havido atraso pontual
            if ((nowMs - ctx.fallFrameStartMs) >= frameDur)
            {
                ctx.fallFrameStartMs = nowMs;
            }
            ctx.fallFrameIndex++;

            // Ao iniciar a Fase 2 (aterrissagem/recuperação, frame 05), ajusta o display para a nova orientação
            if (ctx.fallFrameIndex == 4 && ctx.rotationSwitchPending)
            {
                applyDisplayRotation(ctx, ctx.pendingRotation);
                ctx.rotationSwitchPending = false;
            }

            if (ctx.fallFrameIndex >= CAT_FALL_FRAME_TOTAL)
            {
                transitionToState(ctx, CatState::IDLE, nowMs);
                return;
            }
        }
        break;
    }
    }
}

void computeCatRenderTarget(const CatContext &ctx, uint32_t nowMs, uint8_t &outFrame, bool &outUseFallSet, int &outX, int &outY)
{
    int screenW = SCREEN_W;
    int screenH = SCREEN_H;
    int baseX = CAT_BASE_X;
    int baseY = CAT_BASE_Y;
    int areaTop = CAT_AREA_TOP;
    int areaBottom = SCREEN_H;
    getCatLayoutMetrics(ctx.displayRotation, screenW, screenH, baseX, baseY, areaTop, areaBottom);

    outFrame = 0;
    outUseFallSet = false;
    outX = baseX;
    outY = baseY;

    const uint32_t elapsed = nowMs - ctx.stateStartMs;

    switch (ctx.state)
    {
    case CatState::IDLE:
    {
        outFrame = ctx.idleSubFrame; // 0 ou 1
        const float phase = (2.0f * PI * static_cast<float>(nowMs % BREATH_PERIOD_MS)) /
                            static_cast<float>(BREATH_PERIOD_MS);
        const float s = sinf(phase);
        if (s > 0.55f)
        {
            outY -= 1;
        }
        else if (s < -0.65f)
        {
            outY += 1;
        }
        break;
    }

    case CatState::BLINK:
        outFrame = 2; // frame_2_blink
        break;

    case CatState::LOOK_LEFT:
        outFrame = 3; // frame_3_look_side
        outX -= 2;
        break;

    case CatState::LOOK_RIGHT:
        outFrame = 8; // frame_look_right
        outX += 2;
        break;

    case CatState::CURIOUS:
        outFrame = 4; // frame_4_head_tilt
        break;

    case CatState::SHAKE:
    {
        outFrame = 5; // frame_5_shake
        const float progress = (ctx.stateDurationMs > 0)
                                   ? (static_cast<float>(elapsed) / static_cast<float>(ctx.stateDurationMs))
                                   : 1.0f;
        const float decay = 1.0f - (progress * 0.85f);
        const float ampScale = (0.55f + (0.45f * ctx.shakeIntensity)) * decay;

        if (elapsed < 350)
        {
            const float hop = sinf((static_cast<float>(elapsed) / 350.0f) * PI);
            outY -= static_cast<int>(roundf(hop * 4.0f * ampScale));
        }
        else
        {
            const float jitter = sinf(static_cast<float>(elapsed) * 0.085f);
            outX += static_cast<int>(roundf(jitter * 5.0f * ampScale));
        }
        break;
    }

    case CatState::PAW_UP:
        outFrame = 6; // frame_6_paw_up
        if (elapsed < 220)
        {
            outY -= 1;
        }
        break;

    case CatState::SLEEP:
    {
        outFrame = 7; // frame_7_sleep
        outX += static_cast<int>(ctx.sleepBodyShiftX);
        const float phase = (2.0f * PI * static_cast<float>(nowMs % SLEEP_BREATH_PERIOD_MS)) /
                            static_cast<float>(SLEEP_BREATH_PERIOD_MS);
        const float b = sinf(phase);
        if (b > 0.45f)
        {
            outY -= 1;
        }
        else if (b < -0.55f)
        {
            outY += 1;
        }
        break;
    }

    case CatState::STRETCH:
    {
        // Sequência de espreguiçar composta com os sprites originais
        // (ponto de extensão futuro caso um sprite dedicado de espreguiçar seja adicionado)
        if (elapsed < 350)
        {
            outFrame = 2; // Acordando / piscada inicial
            outY += 1;
        }
        else if (elapsed < 1050)
        {
            outFrame = 6; // Estica pata para cima
            outY -= 1;
        }
        else
        {
            outFrame = 4; // Inclina cabeça finalizando o espreguiçar
            outX += 1;
        }
        break;
    }

    case CatState::FALL_RECOVERY:
    {
        outUseFallSet = true;
        const uint8_t idx = (ctx.fallFrameIndex < CAT_FALL_FRAME_TOTAL) ? ctx.fallFrameIndex : (CAT_FALL_FRAME_TOTAL - 1);
        outFrame = idx;
        outY += static_cast<int>(FALL_FRAME_OFFSET_Y[idx]);
        break;
    }
    }
}
