#include "cat_renderer.h"

#include <Arduino.h>
#include <M5StickCPlus2.h>
#include <pgmspace.h>
#include <stdio.h>

// Inclui os sprites em apenas uma unidade de tradução para evitar duplicação em Flash/linker.
#include "cat_sprites_fixed.h"
#include "cat_fall_sprites.h"

static_assert(CAT_SPRITE_W == CAT_W, "CAT_SPRITE_W mismatch");
static_assert(CAT_SPRITE_H == CAT_H, "CAT_SPRITE_H mismatch");
static_assert(CAT_SPRITE_COUNT == CAT_FRAME_TOTAL, "CAT_SPRITE_COUNT mismatch");
static_assert(CAT_FALL_SPRITE_COUNT == CAT_FALL_FRAME_TOTAL, "CAT_FALL_SPRITE_COUNT mismatch");

namespace
{
    inline bool isPortraitRotation(uint8_t rotation)
    {
        return (rotation == 0 || rotation == 2);
    }

    void invalidateRenderCache(CatContext &ctx)
    {
        ctx.cache.frame = -1;
        ctx.cache.useFallSet = false;
        ctx.cache.x = -9999;
        ctx.cache.y = -9999;
        ctx.cache.zzzY = -9999;
        ctx.cache.zzzLevel = 0;
        ctx.cache.hour = -1;
        ctx.cache.minute = -1;
        ctx.cache.batteryPct = -1;
        ctx.cache.lastBatteryUpdateMs = 0;
        ctx.cache.brightnessIndex = -1;
        ctx.cache.rotation = static_cast<int>(ctx.displayRotation);
    }
} // namespace

const uint16_t *getCatFrame(uint8_t index)
{
    if (index >= CAT_SPRITE_COUNT)
    {
        return nullptr;
    }
    return reinterpret_cast<const uint16_t *>(pgm_read_ptr(&CAT_FRAMES[index]));
}

const uint16_t *getCatFallFrame(uint8_t index)
{
    if (index >= CAT_FALL_SPRITE_COUNT)
    {
        return nullptr;
    }
    return reinterpret_cast<const uint16_t *>(pgm_read_ptr(&CAT_FALL_FRAMES[index]));
}

void getCatLayoutMetrics(uint8_t rotation, int &outScreenW, int &outScreenH, int &outBaseX, int &outBaseY, int &outAreaTop, int &outAreaBottom)
{
    if (isPortraitRotation(rotation))
    {
        outScreenW = 135;
        outScreenH = 240;
        outAreaTop = 28;
        outAreaBottom = 216;
        outBaseX = (outScreenW - CAT_W) / 2; // 7
        outBaseY = outAreaTop + ((outAreaBottom - outAreaTop - CAT_H) / 2); // 62
    }
    else
    {
        outScreenW = SCREEN_W;
        outScreenH = SCREEN_H;
        outAreaTop = CAT_AREA_TOP;
        outAreaBottom = SCREEN_H;
        outBaseX = CAT_BASE_X; // 60
        outBaseY = CAT_BASE_Y; // 15
    }
}

void applyDisplayRotation(CatContext &ctx, uint8_t rotation)
{
    rotation &= 0x03;
    ctx.displayRotation = rotation;
    if (ctx.cache.displayOn)
    {
        StickCP2.Display.setRotation(rotation);
        StickCP2.Display.fillScreen(TFT_BLACK);
    }
    invalidateRenderCache(ctx);
}

void applyBrightnessLevel(CatContext &ctx, uint8_t levelIndex)
{
    if (levelIndex >= BRIGHTNESS_LEVEL_COUNT)
    {
        levelIndex = DEFAULT_BRIGHTNESS_INDEX;
    }
    ctx.brightnessIndex = levelIndex;
    if (ctx.cache.displayOn)
    {
        StickCP2.Display.setBrightness(BRIGHTNESS_VALUES[levelIndex]);
    }
}

void setDisplayPower(CatContext &ctx, bool enable, uint32_t nowMs)
{
    if (enable && !ctx.cache.displayOn)
    {
        StickCP2.Display.wakeup();
        StickCP2.Display.setRotation(ctx.displayRotation);
        const uint8_t bIdx = (ctx.brightnessIndex < BRIGHTNESS_LEVEL_COUNT) ? ctx.brightnessIndex : DEFAULT_BRIGHTNESS_INDEX;
        StickCP2.Display.setBrightness(BRIGHTNESS_VALUES[bIdx]);
        StickCP2.Display.fillScreen(TFT_BLACK);
        ctx.cache.displayOn = true;
        invalidateRenderCache(ctx);
        ctx.lastInteractionMs = nowMs;
    }
    else if (!enable && ctx.cache.displayOn)
    {
        StickCP2.Display.setBrightness(0);
        StickCP2.Display.sleep();
        ctx.cache.displayOn = false;
    }
}

void renderCatSprite(CatContext &ctx, uint8_t frameIndex, bool useFallSet, int drawX, int drawY)
{
    if (!ctx.cache.displayOn)
    {
        return;
    }

    const uint8_t maxCount = useFallSet ? CAT_FALL_SPRITE_COUNT : CAT_SPRITE_COUNT;
    if (frameIndex >= maxCount)
    {
        frameIndex = 0;
    }

    int screenW = SCREEN_W;
    int screenH = SCREEN_H;
    int baseX = CAT_BASE_X;
    int baseY = CAT_BASE_Y;
    int areaTop = CAT_AREA_TOP;
    int areaBottom = SCREEN_H;
    getCatLayoutMetrics(ctx.displayRotation, screenW, screenH, baseX, baseY, areaTop, areaBottom);

    // Garante que o sprite permaneça na área útil sem sobrepor relógio, bateria ou brilho
    if (drawY < areaTop)
    {
        drawY = areaTop;
    }
    if (drawY + CAT_SPRITE_H > areaBottom)
    {
        drawY = areaBottom - CAT_SPRITE_H;
    }
    if (drawX < 0)
    {
        drawX = 0;
    }
    if (drawX + CAT_SPRITE_W > screenW)
    {
        drawX = screenW - CAT_SPRITE_W;
    }

    const bool spriteChanged = (static_cast<int>(frameIndex) != ctx.cache.frame) ||
                               (useFallSet != ctx.cache.useFallSet) ||
                               (drawX != ctx.cache.x) ||
                               (drawY != ctx.cache.y);
    if (!spriteChanged)
    {
        return;
    }

    // Limpa apenas as bordas expostas caso o sprite tenha se deslocado, evitando cintilação
    if (ctx.cache.x != -9999 && ctx.cache.y != -9999)
    {
        const int prevX = ctx.cache.x;
        const int prevY = ctx.cache.y;
        if (drawX > prevX)
        {
            StickCP2.Display.fillRect(prevX, prevY, drawX - prevX, CAT_SPRITE_H, TFT_BLACK);
        }
        else if (drawX < prevX)
        {
            StickCP2.Display.fillRect(drawX + CAT_SPRITE_W, prevY, prevX - drawX, CAT_SPRITE_H, TFT_BLACK);
        }

        if (drawY > prevY)
        {
            StickCP2.Display.fillRect(prevX, prevY, CAT_SPRITE_W, drawY - prevY, TFT_BLACK);
        }
        else if (drawY < prevY)
        {
            StickCP2.Display.fillRect(prevX, drawY + CAT_SPRITE_H, CAT_SPRITE_W, prevY - drawY, TFT_BLACK);
        }
    }

    const uint16_t *framePtr = useFallSet ? getCatFallFrame(frameIndex) : getCatFrame(frameIndex);
    if (framePtr != nullptr)
    {
        StickCP2.Display.pushImage(drawX, drawY, CAT_SPRITE_W, CAT_SPRITE_H, framePtr);
        ctx.cache.frame = static_cast<int>(frameIndex);
        ctx.cache.useFallSet = useFallSet;
        ctx.cache.x = drawX;
        ctx.cache.y = drawY;
    }
}

void renderSleepZzz(CatContext &ctx, uint32_t nowMs)
{
    if (!ctx.cache.displayOn)
    {
        return;
    }

    int screenW = SCREEN_W;
    int screenH = SCREEN_H;
    int baseX = CAT_BASE_X;
    int baseY = CAT_BASE_Y;
    int areaTop = CAT_AREA_TOP;
    int areaBottom = SCREEN_H;
    getCatLayoutMetrics(ctx.displayRotation, screenW, screenH, baseX, baseY, areaTop, areaBottom);

    const bool portrait = isPortraitRotation(ctx.displayRotation);
    const int zzzX = portrait ? (screenW - 36) : ZZZ_X;
    const int zzzBaseY = portrait ? (areaTop + 14) : ZZZ_BASE_Y;
    const int zzzW = portrait ? 34 : ZZZ_W;
    const int zzzClearTop = portrait ? areaTop : (zzzBaseY - 20);
    const int zzzClearH = portrait ? 32 : (ZZZ_H + 22);

    if (ctx.state != CatState::SLEEP)
    {
        if (ctx.cache.zzzLevel != 0)
        {
            StickCP2.Display.fillRect(zzzX, zzzClearTop, zzzW, zzzClearH, TFT_BLACK);
            ctx.cache.zzzLevel = 0;
            ctx.cache.zzzY = -9999;
        }
        return;
    }

    const uint32_t cycleMs = 2400;
    const uint32_t posMs = nowMs % cycleMs;
    const int riseOffset = static_cast<int>((posMs * (portrait ? 12 : 16)) / cycleMs);
    const int curY = zzzBaseY - riseOffset;

    uint8_t level = 1;
    const char *txt = "z";
    uint8_t textSize = 1;
    if (posMs >= 700 && posMs < 1850)
    {
        level = 2;
        txt = "Zz";
        textSize = 1;
    }
    else if (posMs >= 1850)
    {
        level = 3;
        txt = "Zzz";
        textSize = portrait ? 1 : 2;
    }

    if (level == ctx.cache.zzzLevel && curY == ctx.cache.zzzY)
    {
        return;
    }

    StickCP2.Display.fillRect(zzzX, zzzClearTop, zzzW, zzzClearH, TFT_BLACK);
    StickCP2.Display.setTextDatum(TL_DATUM);
    StickCP2.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    StickCP2.Display.setTextSize(textSize);
    StickCP2.Display.drawString(txt, zzzX, curY);

    ctx.cache.zzzLevel = level;
    ctx.cache.zzzY = curY;
}

void renderClockBar(CatContext &ctx)
{
    if (!ctx.cache.displayOn)
    {
        return;
    }

    const auto rtcTime = StickCP2.Rtc.getTime();
    const int hh = static_cast<int>(rtcTime.hours);
    const int mm = static_cast<int>(rtcTime.minutes);

    if (hh == ctx.cache.hour && mm == ctx.cache.minute)
    {
        return;
    }

    ctx.cache.hour = hh;
    ctx.cache.minute = mm;

    char timeStr[6];
    snprintf(timeStr, sizeof(timeStr), "%02d:%02d", hh, mm);

    if (isPortraitRotation(ctx.displayRotation))
    {
        // Modo retrato (135x240): relógio no canto superior esquerdo (x = 2..62)
        StickCP2.Display.fillRect(0, 0, 66, CLOCK_H, TFT_BLACK);
        StickCP2.Display.setTextDatum(TL_DATUM);
        StickCP2.Display.setTextColor(TFT_WHITE, TFT_BLACK);
        StickCP2.Display.setTextSize(2);
        StickCP2.Display.drawString(timeStr, 2, 0);
    }
    else
    {
        // Modo paisagem (240x135): relógio centralizado sem apagar brilho (esq.) nem bateria (dir.)
        StickCP2.Display.fillRect(86, 0, 68, CLOCK_H, TFT_BLACK);
        StickCP2.Display.setTextDatum(TC_DATUM);
        StickCP2.Display.setTextColor(TFT_WHITE, TFT_BLACK);
        StickCP2.Display.setTextSize(2);
        StickCP2.Display.drawString(timeStr, SCREEN_W / 2, 0);
    }
}

void renderBatteryIndicator(CatContext &ctx, uint32_t nowMs)
{
    if (!ctx.cache.displayOn)
    {
        return;
    }

    const bool firstDraw = (ctx.cache.batteryPct < 0);
    if (!firstDraw && (nowMs - ctx.cache.lastBatteryUpdateMs) < BATTERY_UPDATE_INTERVAL_MS)
    {
        return;
    }

    ctx.cache.lastBatteryUpdateMs = nowMs;

    int32_t rawPct = StickCP2.Power.getBatteryLevel();
    if (rawPct < 0)
    {
        rawPct = 0;
    }
    else if (rawPct > 100)
    {
        rawPct = 100;
    }
    const int pct = static_cast<int>(rawPct);

    if (!firstDraw && pct == ctx.cache.batteryPct)
    {
        return;
    }
    ctx.cache.batteryPct = pct;

    const int screenW = isPortraitRotation(ctx.displayRotation) ? 135 : SCREEN_W;
    constexpr int BAT_AREA_W = 54;
    const int batAreaX = screenW - BAT_AREA_W;
    StickCP2.Display.fillRect(batAreaX, 0, BAT_AREA_W, CLOCK_H, TFT_BLACK);

    // Ícone compacto de bateria (14x8 + polo positivo 2x4)
    const int iconX = batAreaX + 4;
    constexpr int ICON_Y = 3;
    constexpr int ICON_W = 14;
    constexpr int ICON_H = 8;

    uint16_t fillColor = TFT_GREEN;
    if (pct <= 20)
    {
        fillColor = TFT_RED;
    }
    else if (pct <= 45)
    {
        fillColor = TFT_YELLOW;
    }

    StickCP2.Display.drawRect(iconX, ICON_Y, ICON_W, ICON_H, TFT_LIGHTGREY);
    StickCP2.Display.fillRect(iconX + ICON_W, ICON_Y + 2, 2, 4, TFT_LIGHTGREY);

    const int innerMaxW = ICON_W - 4;
    const int fillW = (pct * innerMaxW + 50) / 100;
    if (fillW > 0)
    {
        StickCP2.Display.fillRect(iconX + 2, ICON_Y + 2, fillW, ICON_H - 4, fillColor);
    }

    char pctStr[5];
    snprintf(pctStr, sizeof(pctStr), "%d%%", pct);
    StickCP2.Display.setTextDatum(TL_DATUM);
    StickCP2.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    StickCP2.Display.setTextSize(1);
    StickCP2.Display.drawString(pctStr, iconX + ICON_W + 4, 3);
}

void renderBrightnessIndicator(CatContext &ctx)
{
    if (!ctx.cache.displayOn)
    {
        return;
    }

    const uint8_t levelIdx = (ctx.brightnessIndex < BRIGHTNESS_LEVEL_COUNT) ? ctx.brightnessIndex : DEFAULT_BRIGHTNESS_INDEX;
    if (static_cast<int>(levelIdx) == ctx.cache.brightnessIndex)
    {
        return;
    }
    ctx.cache.brightnessIndex = static_cast<int>(levelIdx);

    const bool portrait = isPortraitRotation(ctx.displayRotation);
    const int baseX = portrait ? 24 : 2;
    const int baseY = portrait ? 221 : 1;
    const int clearW = portrait ? 88 : 76;

    StickCP2.Display.fillRect(baseX, baseY, clearW, 14, TFT_BLACK);

    // Pequeno ícone de sol discreto (centro + 8 raios)
    const int sunCx = baseX + 6;
    const int sunCy = baseY + 6;
    StickCP2.Display.fillCircle(sunCx, sunCy, 2, TFT_YELLOW);
    StickCP2.Display.drawPixel(sunCx, sunCy - 4, TFT_YELLOW);
    StickCP2.Display.drawPixel(sunCx, sunCy + 4, TFT_YELLOW);
    StickCP2.Display.drawPixel(sunCx - 4, sunCy, TFT_YELLOW);
    StickCP2.Display.drawPixel(sunCx + 4, sunCy, TFT_YELLOW);
    StickCP2.Display.drawPixel(sunCx - 3, sunCy - 3, TFT_YELLOW);
    StickCP2.Display.drawPixel(sunCx + 3, sunCy - 3, TFT_YELLOW);
    StickCP2.Display.drawPixel(sunCx - 3, sunCy + 3, TFT_YELLOW);
    StickCP2.Display.drawPixel(sunCx + 3, sunCy + 3, TFT_YELLOW);

    // 5 barras visuais de nível
    const int barsX = sunCx + 8;
    for (uint8_t i = 0; i < BRIGHTNESS_LEVEL_COUNT; ++i)
    {
        const int bx = barsX + (i * 5);
        const int bh = 3 + i; // 3..7 px
        const int by = (baseY + 10) - bh;
        const uint16_t color = (i <= levelIdx) ? TFT_YELLOW : TFT_DARKGREY;
        StickCP2.Display.fillRect(bx, by, 3, bh, color);
    }

    // Percentual numérico (20%..100%)
    char pctStr[5];
    snprintf(pctStr, sizeof(pctStr), "%u%%", static_cast<unsigned>(BRIGHTNESS_PERCENTAGES[levelIdx]));
    StickCP2.Display.setTextDatum(TL_DATUM);
    StickCP2.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    StickCP2.Display.setTextSize(1);
    StickCP2.Display.drawString(pctStr, barsX + 27, baseY + 3);
}
