#pragma once

#include "cat_types.h"

// Inicializa a máquina de estados no estado IDLE.
void initCatStateMachine(CatContext &ctx, uint32_t nowMs);

// Realiza a transição para um novo estado, registrando previousState e duração.
void transitionToState(CatContext &ctx, CatState nextState, uint32_t nowMs, uint32_t durationMs = 0, bool isReaction = false);

// Atualiza transições automáticas, piscadas, comportamentos espontâneos e sono.
void updateCatStateMachine(CatContext &ctx, uint32_t nowMs);

// Calcula o índice do sprite (0..8 ou 0..11), conjunto de sprites e posição (x, y) para o estado atual.
void computeCatRenderTarget(const CatContext &ctx, uint32_t nowMs, uint8_t &outFrame, bool &outUseFallSet, int &outX, int &outY);
