/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (c) 2026 abdulahmad
 *
 * Overbar's SDL2 platform layer (docs/PLATFORM.md): the window, the picture, the overlay,
 * the event pump and the controllers, shared by every port. A port gives hooks for what is its own.
 * Built with OVERBAR_SDL; the rest of the library does not need SDL.
 */
#ifndef OVERBAR_PLAT_H
#define OVERBAR_PLAT_H

#if defined(OB_SDL_BASE) && !defined(OVERBAR_SDL)
#define OVERBAR_SDL 1             /* a client build (OB_SDL_BASE) has SDL */
#endif
#include "overbar/overbar.h"

#ifdef OVERBAR_SDL
#include <SDL.h>

#define OB_PLAT_SLOTS 8                       /* controllers, each in the slot it was given when plugged in */

typedef struct ob_plat_hooks {
    const char *title;
    int win_w, win_h;                         /* the window's first size on a desktop */
    ob_class cls;                             /* the picture's shape for ob_view */
    int src_w, src_h;                         /* the picture's size */
    int window_only;                          /* the layer makes the window, the bar, the events and the controllers; the port makes its renderer or GL context and presents (picture / frame unused) */
    int no_pads;                              /* the port reads controllers itself (the DOS game port): the layer neither opens them nor reads them for the overlay */
    const char *game_name, *game_platform;    /* the vector overlay's title ("NHL 94") and the line under it ("For Sega Genesis"); NULL game_name: the pixel overlay */
    int esc_opens;                            /* Esc opens the overlay while it is closed (the console ports: the game has no Esc of its own); inside, Esc is Back as before */
    void (*present)(void);                    /* window_only: draws the frame (called by ob_plat_present, also while Windows sizes the window) */
    int gl;                                   /* the window is made for OpenGL (SDL_WINDOW_OPENGL) */
    volatile int *quit_flag;                  /* set when the player closes the window, instead of quit() and leaving at once */
    const uint32_t *(*picture)(void);         /* ARGB8888, src_w pixels a row; the current frame */
    const uint32_t *(*frame)(int *w, int *h); /* instead of picture: a frame whose size changes (src_w, src_h are its first size) */
    void (*wide)(int *num, int *den);         /* optional, asked after frame: that frame is num / den times as wide as the 4:3
                                                 picture (a widescreen frame, its pixels the same shape); left alone = 4:3 */

    /* all optional (NULL: no-op) */
    void (*changed)(void);                    /* after an overlay change (the port saves its settings) */
    int  (*action)(int id);                   /* an overlay action the layer does not know (OB_ID_CONTROLLERS ...) */
    int  (*captures)(void);                   /* 1 while the port reads raw keys and buttons itself (a pad setup screen) */
    void (*raw_key)(int scancode);            /* a key press while captures() */
    void (*raw_button)(int slot, int button); /* a controller button (SDL_CONTROLLER_BUTTON_*, or -1 / -2 for a left / right trigger) while captures() */
    int  (*event)(const SDL_Event *e);        /* every event first; 1: the port used it */
    void (*unused)(const SDL_Event *e);       /* an event the layer did not use itself (the game's keys, mouse and joystick while the overlay is closed) */
    void (*modal)(int on);                    /* (Windows) the window's menu or sizing loop started / ended: the game is not running, so mute the sound */
    void (*draw_over)(const SDL_Rect *dst);   /* the port's own layer over the picture (banner, setup screen), under the overlay */
    void (*key)(int scancode, int down);      /* the on-screen keyboard (osk.h) types: a USB HID scancode (SDL's), the port turns it into the game's own keyboard */
    void (*quit)(void);                       /* the player closed the game: save and leave (should not return) */
    void (*controller)(int slot, int added);  /* a controller came or went */
} ob_plat_hooks;

/* SDL_Init (video, audio, game controllers) and the profile (handheld or desktop); call before ob_host_init. 0 on failure. */
int ob_plat_init(ob_profile *profile);
/* The window, the renderer, the textures, the bar and the controllers already plugged in. 0 on failure. */
int ob_plat_open(const ob_plat_hooks *hooks, ob_host *h);
void ob_plat_close(void);

void ob_plat_pump(void);                      /* the window's events: overlay keys, pads, mouse, text, the bar */
/* The on-screen keyboard. ob_plat_osk_open is the auto-open a port calls when the game waits for
 * text (a line editor): it pops only if the last input was a controller. A mouse or keyboard last
 * leaves it closed; F9 still opens or closes it by hand. While it is open the layer takes the
 * d-pad / arrows, A / Enter (type), B / Esc (delete) and sends the keys through hooks.key. Ports that draw themselves (window_only) call
 * ob_plat_osk_draw over their picture where they draw the overlay. */
void ob_plat_osk_open(void);
void ob_plat_osk_close(void);
int ob_plat_osk_is_open(void);
void ob_plat_osk_draw(uint32_t *px, int w, int h, int pitch);
/* The select-sides screen (sides.h) and chat (chat.h), when the port has them (NULL: none). While the screen is
 * open the layer gives it this machine's devices' presses: the keyboard is device 0 (arrows, Enter, Esc), a
 * controller device 1 + its slot (d-pad, A or Start, B). Chat takes every key while its line is open (T opens it,
 * not over the overlay); the on-screen keyboard types into it then. Both send (ob_room_*_send) from the thread
 * that pumps; ob_plat_frame_done ticks chat. Ports that draw themselves call ob_plat_room_draw over their picture. */
struct ob_sides;
struct ob_chat;
void ob_plat_room(struct ob_sides *sides, struct ob_chat *chat);
/* the keyboard and each controller plugged in, as devices of the screen (names: "Keyboard", the controller's) */
void ob_plat_sides_devices(struct ob_sides *sides);
void ob_plat_room_draw(uint32_t *px, int w, int h, int pitch);
/* The vector overlay for ports that draw themselves (window_only): hooks.game_name turns it on for them too. Once a frame, before drawing,
 * ob_plat_overlay_layered says how the overlay is shown: 1, as a layer at the window's size over the finished picture (draw none of it into
 * the picture; send ob_overlay_pointer window pixels and the window's size); 0, in the picture as before (it is closed, there is no
 * game_name, or the on-screen keyboard is up). ob_plat_overlay_layer draws that layer at w x h (the window's client size) in straight alpha
 * and returns it, or NULL when it is not shown; the GL path hands it to ob_gl_layer. ob_plat_overlay_render is the SDL renderer path: the
 * window dimmed (OB_OVERLAY_DIM) and the layer over it, filling the renderer's target. */
int ob_plat_overlay_layered(void);
const uint32_t *ob_plat_overlay_layer(int w, int h);
void ob_plat_overlay_render(SDL_Renderer *ren, int w, int h);
/* OVERBAR_TEST_DUMP=dir for ports that present with their own SDL renderer: the target as a PPM about every 500 ms (call before the flip) */
void ob_plat_test_dump(SDL_Renderer *ren);
void ob_plat_present(void);                  /* draws the picture, the port's layer, the stats and the overlay, and flips */
void ob_plat_frame_done(int is_new);          /* count a frame shown (is_new: the game produced a new picture) */

SDL_Window *ob_plat_window(void);
SDL_Renderer *ob_plat_renderer(void);
/* High-DPI windows (Windows): call before SDL_Init. The process becomes per-monitor DPI aware, so Windows no longer
 * stretches (blurs) the window when the display is scaled above 100%; window sizes are then real pixels.
 * ob_plat_dpi_scale: the display's scale (1.0 at 96 DPI) for sizing the first window like before. */
void ob_plat_dpi_aware(void);
float ob_plat_dpi_scale(int display);
int ob_window_hz(SDL_Window *win);          /* the refresh rate (Hz) of the display the window is on; 60 when SDL does not know */
int ob_plat_window_size(int *w, int *h);      /* the area the picture is placed in (the bar not counted) */

/* controllers */
SDL_GameController *ob_plat_controller(int slot);       /* NULL: none there */
void ob_plat_devices_refresh(void);
int ob_plat_overlay_open(void);                         /* the overlay is up (the mouse is its) */
void ob_plat_overlay_close(void);                     /* rebuild the Input page's device list (done by the layer itself when one comes or goes) */
int ob_plat_controller_slot(SDL_JoystickID id);         /* -1: none */
#endif /* OVERBAR_SDL */

#endif
