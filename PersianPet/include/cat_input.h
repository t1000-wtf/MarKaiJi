#pragma once

#include "cat_types.h"

// Processa botões físicos (BtnA, BtnB) e acelerômetro (IMU) do M5StickC Plus 2.
void updateCatInteractions(CatContext &ctx, uint32_t nowMs);
