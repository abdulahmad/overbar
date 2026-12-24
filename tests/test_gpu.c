/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (c) 2026 abdulahmad
 *
 * The platform layer's two ways to draw the picture, side by side in a real window: the graphics chip (gl.c) and the processor (look.c).
 * Every look of the Scaling menu must come out the same from both, and what the port draws over the picture must be there. Needs a
 * display and any OpenGL 2 (Mesa's will do: xvfb-run make test-gpu). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "overbar/plat.h"

#define W 400
#define H 254
#define WW 1016
#define WH 762
static uint32_t pic[W * H], *shot[2], *now;
static const uint32_t *picture(void) { return pic; }
static void draw_over(const SDL_Rect *dst)
{
    SDL_Rect box = { dst->x + 10, dst->y + 10, 20, 20 };
    SDL_SetRenderDrawColor(ob_plat_renderer(), 1, 2, 250, 255);
    SDL_RenderFillRect(ob_plat_renderer(), &box);
    SDL_RenderReadPixels(ob_plat_renderer(), NULL, SDL_PIXELFORMAT_ARGB8888, now, WW * 4);
}

int main(int argc, char **argv)
{
    static const struct { const char *name; ob_scale_mode mode; int v, blend, within; } looks[] = {
        { "Sharp 2x", OB_MODE_SHARP, OB_SHARP_2X, 0, 3 }, { "Sharp 3x", OB_MODE_SHARP, OB_SHARP_3X, 0, 3 },
        { "CRT light", OB_MODE_CRT, OB_CRT_LIGHT, 0, 4 }, { "CRT strong", OB_MODE_CRT, OB_CRT_STRONG, 0, 4 },
        { "CRT soft", OB_MODE_CRT, OB_CRT_SOFT, 0, 6 }, { "CRT soft + grille", OB_MODE_CRT, OB_CRT_SOFT_APERTURE, 0, 6 },
        { "MiSTer", OB_MODE_MISTER, 0, 0, 8 }, { "Scale2x 3x", OB_MODE_SCALE3X, 0, 0, 3 }, { "MMPX 2x", OB_MODE_MMPX2X, 0, 0, 3 },
        { "xBR 2x", OB_MODE_XBR2X, 0, 0, 3 }, { "xBR 4x", OB_MODE_XBR4X, 0, 0, 3 }, { "Blend", OB_MODE_SHARP, OB_SHARP_3X, 2, 3 } };
    enum { LOOKS = sizeof looks / sizeof looks[0] };
    int bad = 0;
    (void)argc; (void)argv;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        uint32_t g = (uint32_t)(x * 255 / W) << 16 | (uint32_t)(y * 255 / H) << 8 | 0x40;
        pic[y * W + x] = 0xFF000000u | ((x - 200) * (x - 200) + (y - 127) * (y - 127) < 6000 ? 0xF0D060 : (x / 3 + y / 2) % 9 == 0 ? 0x102030 : g);
    }
    for (int way = 0; way < 2; way++) {
        ob_profile profile = OB_PROFILE_DESKTOP;
        ob_host h;
        ob_plat_hooks hooks = { .title = "test_gpu", .win_w = WW, .win_h = WH, .cls = OB_CLASS_LORES, .src_w = W, .src_h = H, .picture = picture, .draw_over = draw_over };
        SDL_setenv("OVERBAR_GPU", way ? "1" : "0", 1);
        if (!ob_plat_init(&profile)) return 1;
        ob_host_init(&h, OB_PORT_GENERIC, OB_PROFILE_DESKTOP);
        h.console_dar = 0;
        if (!ob_plat_open(&hooks, &h)) { printf("no window: %s\n", SDL_GetError()); return 1; }
        if (way != (h.present == OB_PRESENT_GL)) { printf("FAIL: OVERBAR_GPU=%d was not followed\n", way); return 1; }
        shot[way] = calloc(LOOKS, WW * WH * 4);
        for (int i = 0; i < LOOKS; i++) {
            h.lores.mode = looks[i].mode;
            h.lores.blend = looks[i].blend;
            if (looks[i].mode == OB_MODE_SHARP) h.lores.sharp = looks[i].v;
            if (looks[i].mode == OB_MODE_CRT) h.lores.crt = looks[i].v;
            now = shot[way] + (size_t)i * WW * WH;
            ob_plat_pump();
            pic[0] ^= 1;
            ob_plat_present();
            ob_plat_present();                          /* the same picture again takes the kept one: it must be the same shot */
        }
        ob_plat_close();
        SDL_Quit();
    }
    for (int i = 0; i < LOOKS; i++) {
        const uint32_t *a = shot[0] + (size_t)i * WW * WH, *b = shot[1] + (size_t)i * WW * WH;
        int worst = 0, box = 0;
        long off = 0;
        for (int p = 0; p < WW * WH; p++)
            for (int k = 0; k < 24; k += 8) {
                int d = abs((int)(a[p] >> k & 255) - (int)(b[p] >> k & 255));
                if (d > worst) worst = d;
                off += d > looks[i].within;
            }
        for (int p = 0; p < WW * WH; p++) box += (b[p] & 0xFFFFFF) == 0x0102FA;
        int ok = off * 1000 < (long)WW * WH * 3 && box >= 400;     /* (a filter's step may fall the other way on a pixel in a thousand) */
        printf("%s %-18s at most %d of 255 apart, %ld values over %d\n", ok ? "ok  " : "FAIL", looks[i].name, worst, off, looks[i].within);
        bad += !ok;
    }
    printf("%s\n", bad ? "FAILED" : "the graphics chip and the processor draw the same");
    return bad != 0;
}
