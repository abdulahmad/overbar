/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (c) 2026 abdulahmad
 *
 * Hold-to-repeat for menu navigation: a direction held down moves once at once, again after a delay, then at a steady rate.
 * Overbar's own timing, not the system's key repeat (Windows' default runs at about 30 a second, too fast to stop on an item),
 * and the same for keys, the d-pad and the stick. No SDL here: the caller says what went down and up and gives the time. */
#ifndef OVERBAR_REPEAT_H
#define OVERBAR_REPEAT_H

#include <stdint.h>

#define OB_REPEAT_DELAY_MS 400u           /* held this long before the first repeat */
#define OB_REPEAT_EVERY_MS 110u           /* then a step this often (about 9 a second) */

typedef struct ob_repeat {
    int in;                               /* the menu input that repeats (MDRT_MENU_*), -1 for none */
    int src;                              /* what holds it (the caller's own number: a key, a pad button), to match its release */
    uint32_t next;                        /* when the next step is due (SDL_GetTicks time) */
} ob_repeat;

static inline void ob_repeat_init(ob_repeat *r) { r->in = -1; r->src = 0; r->next = 0; }

/* a press that was just acted on: it repeats from now while held (a newer press takes over from an older one) */
static inline void ob_repeat_press(ob_repeat *r, int in, int src, uint32_t now) { r->in = in; r->src = src; r->next = now + OB_REPEAT_DELAY_MS; }

/* a release: stops the repeat only when it is the input that holds it */
static inline void ob_repeat_release(ob_repeat *r, int src) { if (r->in >= 0 && r->src == src) r->in = -1; }

static inline void ob_repeat_stop(ob_repeat *r) { r->in = -1; }

/* the input to act on now (one step per call at most, so a long frame does not jump several items), or -1 */
static inline int ob_repeat_due(ob_repeat *r, uint32_t now)
{
    if (r->in < 0 || (int32_t)(now - r->next) < 0) return -1;
    r->next = (int32_t)(now - r->next) > (int32_t)OB_REPEAT_EVERY_MS ? now + OB_REPEAT_EVERY_MS : r->next + OB_REPEAT_EVERY_MS;
    return r->in;
}

#endif
