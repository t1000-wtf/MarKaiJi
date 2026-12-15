#include "cat_input.h"

#include <M5StickCPlus2.h>
#include <math.h>
#include "cat_renderer.h"
#include "cat_state_machine.h"

namespace
{
    void handleButtonATap(CatContext &ctx, uint32_t nowMs)
    {
        ctx.lastInteractionMs = nowMs;

        // Se a tela estava apagada no modo ocioso, restaura display e verifica se estava dormindo
        if (!ctx.cache.displayOn)
        {
            setDisplayPower(ctx, true, nowMs);
            ctx.tapComboCount = 0;
            if (ctx.state == CatState::SLEEP)
            {
                transitionToState(ctx, CatState::STRETCH, nowMs, STRETCH_DURATION_MS, true);
            }
            return;
        }

        // Não interrompe queda e recuperação em andamento
        if (ctx.state == CatState::FALL_RECOVERY)
        {
            return;
        }

        // Se estava dormindo na tela, acorda executando espreguiçar antes de voltar ao IDLE
        if (ctx.state == CatState::SLEEP)
        {
            ctx.tapComboCount = 0;
            transitionToState(ctx, CatState::STRETCH, nowMs, STRETCH_DURATION_MS, true);
            return;
        }

        // Não inicia outra reação simultânea enquanto já está reagindo
        if (ctx.isReaction)
        {
            return;
        }

        ctx.lastTapMs = nowMs;
        if (ctx.tapComboCount < 255)
        {
            ctx.tapComboCount++;
        }

        if (ctx.tapComboCount == 1)
        {
            transitionToState(ctx, CatState::PAW_UP, nowMs, PAW_UP_DURATION_MS, true);
        }
        else if (ctx.tapComboCount == 2)
        {
            transitionToState(ctx, CatState::CURIOUS, nowMs, CURIOUS_DURATION_MIN_MS + 200, true);
        }
        else
        {
            ctx.shakeIntensity = 0.7f;
            transitionToState(ctx, CatState::SHAKE, nowMs, SHAKE_REACTION_DURATION_MS, true);
        }
    }

    void handleButtonBTap(CatContext &ctx, uint32_t nowMs)
    {
        ctx.lastInteractionMs = nowMs;

        // Se o display estava desligado, apenas acorda preservando o brilho escolhido
        if (!ctx.cache.displayOn)
        {
            setDisplayPower(ctx, true, nowMs);
            return;
        }

        // Avança entre os 5 níveis de brilho: 20% -> 40% -> 60% -> 80% -> 100% -> 20%
        const uint8_t nextLevel = (ctx.brightnessIndex + 1) % BRIGHTNESS_LEVEL_COUNT;
        applyBrightnessLevel(ctx, nextLevel);
    }

    // Mapeia aceleração filtrada para as 4 rotações do M5StickC Plus 2 com histerese
    int detectStableRotation(const CatContext &ctx, float rawDeltaG)
    {
        // Diferencia sacudida de rotação intencional
        if (rawDeltaG >= 0.35f)
        {
            return -1;
        }

        const float filtMag = sqrtf((ctx.filtAx * ctx.filtAx) +
                                    (ctx.filtAy * ctx.filtAy) +
                                    (ctx.filtAz * ctx.filtAz));
        if (filtMag < ROTATION_MAG_MIN_G || filtMag > ROTATION_MAG_MAX_G)
        {
            return -1;
        }

        // Ignora dispositivo deitado na horizontal
        if (fabsf(ctx.filtAz) >= ROTATION_FLAT_Z_MAX_G)
        {
            return -1;
        }

        const float absX = fabsf(ctx.filtAx);
        const float absY = fabsf(ctx.filtAy);

        if (ctx.filtAy > ROTATION_TRIGGER_G && absY > absX * 1.25f)
        {
            return 0; // 0° (Retrato, botão M5 embaixo)
        }
        if (ctx.filtAx > ROTATION_TRIGGER_G && absX > absY * 1.25f)
        {
            return 1; // 90° (Paisagem, botão M5 à direita)
        }
        if (ctx.filtAy < -ROTATION_TRIGGER_G && absY > absX * 1.25f)
        {
            return 2; // 180° (Retrato invertido, botão M5 em cima)
        }
        if (ctx.filtAx < -ROTATION_TRIGGER_G && absX > absY * 1.25f)
        {
            return 3; // 270° (Paisagem, botão M5 à esquerda)
        }

        return -1;
    }
} // namespace

void updateCatInteractions(CatContext &ctx, uint32_t nowMs)
{
    const bool btnA = StickCP2.BtnA.wasPressed();
    const bool btnB = StickCP2.BtnB.wasPressed();

    if ((btnA || btnB) && (nowMs - ctx.lastBtnActionMs) >= BTN_DEBOUNCE_GUARD_MS)
    {
        ctx.lastBtnActionMs = nowMs;
        if (btnB)
        {
            handleButtonBTap(ctx, nowMs);
        }
        else
        {
            handleButtonATap(ctx, nowMs);
        }
        return;
    }

    float ax = 0.0f;
    float ay = 0.0f;
    float az = 0.0f;
    StickCP2.Imu.getAccel(&ax, &ay, &az);

    if (!ctx.imuFilterInitialized)
    {
        ctx.filtAx = ax;
        ctx.filtAy = ay;
        ctx.filtAz = az;
        ctx.imuFilterInitialized = true;
    }
    else
    {
        constexpr float ALPHA = 0.15f;
        ctx.filtAx += ALPHA * (ax - ctx.filtAx);
        ctx.filtAy += ALPHA * (ay - ctx.filtAy);
        ctx.filtAz += ALPHA * (az - ctx.filtAz);
    }

    const float mag = sqrtf((ax * ax) + (ay * ay) + (az * az));
    const float deltaG = fabsf(mag - 1.0f);

    // Verifica mudança real de orientação (funciona mesmo para acordar display se girado)
    const int detectedRot = detectStableRotation(ctx, deltaG);
    if (detectedRot >= 0)
    {
        const uint8_t targetRot = static_cast<uint8_t>(detectedRot);
        const uint8_t effectiveCurrent = ctx.rotationSwitchPending ? ctx.pendingRotation : ctx.displayRotation;

        if (targetRot != effectiveCurrent)
        {
            if (targetRot != ctx.candidateRotation)
            {
                ctx.candidateRotation = targetRot;
                ctx.candidateRotationSinceMs = nowMs;
            }
            else if ((nowMs - ctx.candidateRotationSinceMs) >= ROTATION_DEBOUNCE_MS)
            {
                ctx.lastInteractionMs = nowMs;
                if (!ctx.cache.displayOn)
                {
                    setDisplayPower(ctx, true, nowMs);
                }

                ctx.pendingRotation = targetRot;
                ctx.rotationSwitchPending = true;
                ctx.tapComboCount = 0;

                if (ctx.state != CatState::FALL_RECOVERY)
                {
                    transitionToState(ctx, CatState::FALL_RECOVERY, nowMs, 0, true);
                }
                return;
            }
        }
        else
        {
            ctx.candidateRotation = effectiveCurrent;
            ctx.candidateRotationSinceMs = nowMs;
        }
    }

    // Se a tela está desligada, mantém economia até botão ou rotação intencional
    if (!ctx.cache.displayOn)
    {
        return;
    }

    // Não interrompe queda e recuperação por sacudida ou atividade leve
    if (ctx.state == CatState::FALL_RECOVERY)
    {
        return;
    }

    if (deltaG >= ACTIVITY_DELTA_G)
    {
        ctx.lastInteractionMs = nowMs;

        // Movimento durante o sono acorda o gato com espreguiçar antes de retornar ao IDLE
        if (ctx.state == CatState::SLEEP)
        {
            ctx.tapComboCount = 0;
            transitionToState(ctx, CatState::STRETCH, nowMs, STRETCH_DURATION_MS, true);
            return;
        }
    }

    // Sacudir o dispositivo dispara reação SHAKE com intensidade proporcional
    if (deltaG >= SHAKE_TRIGGER_G &&
        ctx.state != CatState::SHAKE &&
        (nowMs - ctx.lastShakeMs) >= SHAKE_COOLDOWN_MS)
    {
        ctx.lastShakeMs = nowMs;
        ctx.lastInteractionMs = nowMs;

        float normalized = (deltaG - SHAKE_TRIGGER_G) / 1.4f;
        if (normalized < 0.2f)
        {
            normalized = 0.2f;
        }
        else if (normalized > 1.0f)
        {
            normalized = 1.0f;
        }
        ctx.shakeIntensity = normalized;

        transitionToState(ctx, CatState::SHAKE, nowMs, SHAKE_REACTION_DURATION_MS, true);
    }
}
