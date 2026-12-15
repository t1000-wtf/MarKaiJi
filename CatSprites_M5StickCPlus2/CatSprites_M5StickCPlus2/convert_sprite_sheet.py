from PIL import Image
import numpy as np

sheet = Image.open("sprite_sheet.png").convert("RGB")
W, H = sheet.size
CELL_W, CELL_H = W // 4, H // 2
NAMES = [
    "frame_0_idle_0", "frame_1_idle_1", "frame_2_blink", "frame_3_look_side",
    "frame_4_head_tilt", "frame_5_shake", "frame_6_paw_up", "frame_7_sleep"
]

header = [
    "#pragma once", "#include <Arduino.h>", "#include <pgmspace.h>",
    "#include <stdint.h>", "", "#define CAT_SPRITE_W 120",
    "#define CAT_SPRITE_H 120", ""
]
for i, name in enumerate(NAMES):
    c, r = i % 4, i // 4
    cell = sheet.crop((c*CELL_W, r*CELL_H, (c+1)*CELL_W, (r+1)*CELL_H))
    a = np.asarray(cell)
    mask = np.max(a, axis=2) > 30
    ys, xs = np.where(mask)
    crop = cell.crop((int(xs.min()), int(ys.min()), int(xs.max())+1, int(ys.max())+1))
    crop.thumbnail((120, 120), Image.Resampling.LANCZOS)
    sprite = Image.new("RGB", (120,120), (0,0,0))
    sprite.paste(crop, ((120-crop.width)//2, (120-crop.height)//2))
    sprite.save(name + ".png")
    a = np.asarray(sprite, dtype=np.uint16)
    rr, gg, bb = a[:,:,0], a[:,:,1], a[:,:,2]
    rgb = (((rr & 0xF8) << 8) | ((gg & 0xFC) << 3) | (bb >> 3))
    rgb[(rr < 18) & (gg < 18) & (bb < 18)] = 0
    flat = rgb.flatten()
    header.append(f"const uint16_t {name}[CAT_SPRITE_W * CAT_SPRITE_H] PROGMEM = {{")
    for j in range(0, len(flat), 16):
        header.append("  " + ", ".join(f"0x{int(v):04X}" for v in flat[j:j+16]) + ",")
    header.extend(["};", ""])
header.append("const uint16_t* const CAT_FRAMES[8] = {")
header.extend([f"  {name}," for name in NAMES])
header.append("};")
open("cat_sprites.h", "w", encoding="utf-8").write("\\n".join(header))
