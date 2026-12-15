#pragma once

#include "cat_types.h"

// Inicializa o gerador pseudoaleatório e timers iniciais da personalidade.
void initPersonality(CatContext &ctx, uint32_t seed, uint32_t nowMs);

// Gera inteiro aleatório no intervalo inclusivo [minVal, maxVal].
uint32_t catRandRange(uint32_t minVal, uint32_t maxVal);

// Agenda a próxima piscada aleatória.
void scheduleNextBlink(CatContext &ctx, uint32_t nowMs);

// Agenda o próximo comportamento espontâneo.
void scheduleNextSpontaneous(CatContext &ctx, uint32_t nowMs);

// Escolhe o próximo comportamento espontâneo ponderado, evitando repetições consecutivas.
CatState pickSpontaneousBehavior(CatContext &ctx, uint32_t &outDurationMs);
