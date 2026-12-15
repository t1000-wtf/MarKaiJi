#include <Arduino.h>
#include <M5StickCPlus2.h>
#include <esp_system.h>

#include "cat_input.h"
#include "cat_personality.h"
#include "cat_renderer.h"
#include "cat_state_machine.h"
#include "cat_types.h"

namespace
{
    CatContext pet;

    void renderFrame(uint32_t nowMs)
    {
        if (!pet.cache.displayOn)
        {
            return;
        }

        uint8_t frameIdx = 0;
        bool useFallSet = false;
        int drawX = CAT_BASE_X;
        int drawY = CAT_BASE_Y;
        computeCatRenderTarget(pet, nowMs, frameIdx, useFallSet, drawX, drawY);

        renderCatSprite(pet, frameIdx, useFallSet, drawX, drawY);
        renderSleepZzz(pet, nowMs);
    }
} // namespace

void setup()
{
    auto cfg = M5.config();
    StickCP2.begin(cfg);

    const uint32_t nowMs = millis();
    pet.cache.displayOn = true;
    pet.brightnessIndex = DEFAULT_BRIGHTNESS_INDEX;
    applyBrightnessLevel(pet, pet.brightnessIndex);
    applyDisplayRotation(pet, 1);

    const uint32_t seed = esp_random() ^ nowMs;
    initPersonality(pet, seed, nowMs);
    initCatStateMachine(pet, nowMs);

    renderClockBar(pet);
    renderBatteryIndicator(pet, nowMs);
    renderBrightnessIndicator(pet);
    renderFrame(nowMs);
}

void loop()
{
    StickCP2.update();

    const uint32_t nowMs = millis();
    updateCatInteractions(pet, nowMs);
    updateCatStateMachine(pet, nowMs);
    renderClockBar(pet);
    renderBatteryIndicator(pet, nowMs);
    renderBrightnessIndicator(pet);
    renderFrame(nowMs);
}
