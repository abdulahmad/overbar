/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (c) 2026 abdulahmad
 *
 * The OpenGL shader presentation path of the desktop PC ports (src/gl.c, in every SDL client build; it links no OpenGL library): the frame as a texture drawn by a fragment
 * shader with sharp / cubic scaling, the CRT looks and the MiSTer filters. OpenGL 2.0 (compatibility). The window is made by the platform
 * layer with hooks.gl; if ob_gl_init fails the port falls back to SDL's renderer. OVERBAR_SHOT=file.ppm and OVERBAR_SHOT_AT=seconds save what
 * the window shows (a test aid). */
#ifndef OVERBAR_GL_H
#define OVERBAR_GL_H

#include <stdint.h>
#include <SDL.h>
#include "overbar/overbar.h"

extern const char *ob_gl_filter;               /* "nearest", "linear" or "cubic" (default), set before ob_gl_init */
int ob_gl_init(SDL_Window *win);
void ob_gl_draw(SDL_Window *win, const uint32_t *argb, int w, int h, int vx, int vy, int vw, int vh);
/* The one rendering path (ob_render_plan_get): look and class pick the prescale, filter and CRT or MiSTer look; the frame is shown at
 * vx, vy, vw, vh in drawable pixels, origin at the bottom left. CRT TV colors (look->ntsc) are the caller's, on the frame or its palette. */
void ob_gl_render(SDL_Window *win, const ob_look *look, ob_class cls, const uint32_t *argb, int w, int h, int vx, int vy, int vw, int vh);
/* The same picture inside a context someone else owns and flips (SDL's OpenGL renderer: plat.c, after SDL_RenderFlush). ob_gl_attach once,
 * with that context current: 0 when it lacks something, or when its OpenGL is drawn by the processor (any: take that too). ob_gl_paint
 * draws the picture only, and puts the context's state back; argb NULL draws the last one again without preparing or sending it. */
int ob_gl_attach(int any);
void ob_gl_paint(const ob_look *look, ob_class cls, const uint32_t *argb, int w, int h, int vx, int vy, int vw, int vh);
void ob_gl_quit(void);
void ob_gl_set_vsync(int on);
void ob_gl_set_look(int pre, float sigma, float gain, float center, int period, int style);
void ob_gl_set_target(int w, int h);
void ob_gl_mister_tables(const float horiz[64][4], const float vert[2][256][4], const float gamma[256]);
void ob_gl_mister_mask(const float *rgb, int w, int h);
void ob_gl_set_custom(float dark, float gamma, float mask, float sharp);
void ob_gl_set_bright(float b, float maskscale);
void ob_gl_osd_set(const char *l1, const char *l2, const char *l3);
/* a window-sized layer (straight-alpha ARGB, w x h, stretched over the whole window) drawn over the next frame only, the window dimmed by
 * OB_OVERLAY_DIM under it: the vector overlay (ob_plat_overlay_layer). NULL: none. The pixels must stay until that frame is drawn. */
void ob_gl_layer(const uint32_t *argb, int w, int h);

#endif
