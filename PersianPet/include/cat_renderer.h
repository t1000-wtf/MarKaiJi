#pragma once

#include "cat_types.h"

// Retorna o ponteiro PROGMEM para um dos 9 sprites originais (0..8), ou nullptr se inválido.
const uint16_t *getCatFrame(uint8_t index);

// Retorna o ponteiro PROGMEM para um dos 12 sprites de queda/recuperação (0..11), ou nullptr se inválido.
const uint16_t *getCatFallFrame(uint8_t index);

// Calcula dimensões do display e área útil do gato para a rotação ativa (0..3).
void getCatLayoutMetrics(uint8_t rotation, int &outScreenW, int &outScreenH, int &outBaseX, int &outBaseY, int &outAreaTop, int &outAreaBottom);

// Aplica a rotação do display (0..3), limpa a tela e invalida o cache de renderização.
void applyDisplayRotation(CatContext &ctx, uint8_t rotation);

// Aplica imediatamente o brilho selecionado (índice 0..4 -> 20%..100%).
void applyBrightnessLevel(CatContext &ctx, uint8_t levelIndex);

// Liga ou desliga o display preservando/invalidando o cache de renderização.
void setDisplayPower(CatContext &ctx, bool enable, uint32_t nowMs);

// Função centralizada de renderização do sprite 120x120 RGB565 sem cintilação.
void renderCatSprite(CatContext &ctx, uint8_t frameIndex, bool useFallSet, int drawX, int drawY);

// Renderiza o indicador "Zzz" ao lado do gato apenas durante o estado SLEEP.
void renderSleepZzz(CatContext &ctx, uint32_t nowMs);

// Atualiza a faixa superior do relógio RTC somente quando o minuto muda.
void renderClockBar(CatContext &ctx);

// Atualiza o indicador de bateria a cada BATTERY_UPDATE_INTERVAL_MS.
void renderBatteryIndicator(CatContext &ctx, uint32_t nowMs);

// Renderiza o ícone de sol/brilho e o nível selecionado (20%..100%).
void renderBrightnessIndicator(CatContext &ctx);

