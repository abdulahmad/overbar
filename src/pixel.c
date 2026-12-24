/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (c) 2026 abdulahmad
 *
 * The pixel filters of the Scaling menu: Scale2x (2x, 3x, 4x), MMPX (2x, 4x) and xBR (2x, 3x, 4x). ob_pixel_filter makes the bigger
 * picture; the one rendering path (ob_gl_render, ob_gl_paint, ob_render_cpu) calls it first and then scales the result to the window, so a
 * port does nothing for them.
 *
 *   Scale2x, Scale3x   Andrea Mazzoleni's rules (the AdvanceMAME scalers), written here from their published description
 *   MMPX               Morgan McGuire and Mara Gagiu, "MMPX Style-Preserving Pixel Art Magnification", JCGT 2021: the rules of their
 *                      reference code (MIT, licenses/MIT-MMPX.txt)
 *   xBR                Hyllian's edge rules (level 2) written here from their description; how much of each small pixel an edge covers is
 *                      worked out from the edge's line, so 2x, 3x and 4x are the same code
 */
#include "overbar/overbar.h"
#include "rows.h"

#include <stdlib.h>
#include <string.h>

typedef struct { int y, u, v; } yuv;

typedef struct {
    const uint32_t *src;        /* the source, w x h, pitch in pixels */
    int w, h, pitch, n;         /* n: this pass's size */
    uint32_t *d;                /* n * w across */
    uint32_t *in;               /* the source again with EDGE pixels more on every side, the nearest edge pixel's colour: no filter asks past it */
    yuv *yuv;                   /* (xBR) of the same pixels */
    int *diag;                  /* (xBR) how far each one's colour is from the pixel down right of it, and from the one up right of it */
} pass;
#define EDGE 3
#define ACROSS(p) ((p)->w + 2 * EDGE)
#define PIXEL(p, x, y) ((long)((y) + EDGE) * ACROSS(p) + (x) + EDGE)

static void edge_rows(void *ctx, int from, int to)      /* from..to of h + 2 EDGE rows */
{
    const pass *p = (const pass *)ctx;
    int x, y;
    for (y = from; y < to; y++) {
        int sy = y - EDGE < 0 ? 0 : y - EDGE >= p->h ? p->h - 1 : y - EDGE;
        const uint32_t *s = p->src + (long)sy * p->pitch;
        uint32_t *o = p->in + (long)y * ACROSS(p);
        for (x = 0; x < EDGE; x++) { o[x] = s[0]; o[EDGE + p->w + x] = s[p->w - 1]; }
        memcpy(o + EDGE, s, (size_t)p->w * sizeof *o);
        if (!p->yuv) continue;
        for (x = 0; x < ACROSS(p); x++) {
            int r = o[x] >> 16 & 255, g = o[x] >> 8 & 255, b = o[x] & 255;
            yuv *v = p->yuv + (long)y * ACROSS(p) + x;
            v->y = 48 * (77 * r + 150 * g + 29 * b) >> 8;       /* weighed as xBR does: 48, 7, 6 */
            v->u = 7 * (-43 * r - 85 * g + 128 * b) >> 8;
            v->v = 6 * (128 * r - 107 * g - 21 * b) >> 8;
        }
    }
}

/* ---- Scale2x, Scale3x ---- */

static void scale_rows(void *ctx, int from, int to)
{
    const pass *p = (const pass *)ctx;
    int x, y, i, w = p->w * p->n, a = ACROSS(p);
    for (y = from; y < to; y++)
        for (x = 0; x < p->w; x++) {
            uint32_t *o = p->d + ((long)y * w + x) * p->n;
            const uint32_t *s = p->in + PIXEL(p, x, y);
            uint32_t E = s[0], B = s[-a], D = s[-1], F = s[1], H = s[a];
            uint32_t e[9];
            int edge = B != H && D != F;
            if (p->n == 2) {
                o[0] = edge && D == B ? D : E;
                o[1] = edge && B == F ? F : E;
                o[w] = edge && D == H ? D : E;
                o[w + 1] = edge && H == F ? F : E;
                continue;
            }
            for (i = 0; i < 9; i++) e[i] = E;
            if (edge) {
                uint32_t A = s[-a - 1], C = s[-a + 1], G = s[a - 1], I = s[a + 1];
                if (D == B) e[0] = D;
                if ((D == B && E != C) || (B == F && E != A)) e[1] = B;
                if (B == F) e[2] = F;
                if ((D == B && E != G) || (D == H && E != A)) e[3] = D;
                if ((B == F && E != I) || (H == F && E != C)) e[5] = F;
                if (D == H) e[6] = D;
                if ((D == H && E != I) || (H == F && E != G)) e[7] = H;
                if (H == F) e[8] = F;
            }
            for (i = 0; i < 3; i++) memcpy(o + (long)i * w, e + i * 3, 3 * sizeof *o);
        }
}

/* ---- MMPX ---- */

static int luma(uint32_t c) { return (int)((c & 255) + (c >> 8 & 255) + (c >> 16 & 255)); }
#define EQ2(b, a, c) ((b) == (a) && (b) == (c))
#define EQ3(b, a, c, d) (EQ2(b, a, c) && (b) == (d))
#define EQ4(b, a, c, d, e) (EQ3(b, a, c, d) && (b) == (e))
#define ANY3(b, a, c, d) ((b) == (a) || (b) == (c) || (b) == (d))
#define NONE2(b, a, c) ((b) != (a) && (b) != (c))
#define NONE4(b, a, c, d, e) (NONE2(b, a, c) && NONE2(b, d, e))

static void mmpx_rows(void *ctx, int from, int to)
{
    const pass *p = (const pass *)ctx;
    int x, y, w = p->w * 2, a = ACROSS(p);
    for (y = from; y < to; y++)
        for (x = 0; x < p->w; x++) {
            uint32_t *o = p->d + ((long)y * w + x) * 2;
            const uint32_t *s = p->in + PIXEL(p, x, y);
            uint32_t A = s[-a - 1], B = s[-a], C = s[-a + 1];
            uint32_t D = s[-1], E = s[0], F = s[1];
            uint32_t G = s[a - 1], H = s[a], I = s[a + 1];
            uint32_t J = E, K = E, L = E, M = E;
            if (A != E || B != E || C != E || D != E || F != E || G != E || H != E || I != E) {
                uint32_t P = s[-2 * a], S = s[2 * a], Q = s[-2], R = s[2];
                int Bl = luma(B), Dl = luma(D), El = luma(E), Fl = luma(F), Hl = luma(H);
                /* 1:1 slopes */
                if (D == B && D != H && D != F && (El >= Dl || E == A) && ANY3(E, A, C, G) && (El < Dl || A != D || E != P || E != Q)) J = D;
                if (B == F && B != D && B != H && (El >= Bl || E == C) && ANY3(E, A, C, I) && (El < Bl || C != B || E != P || E != R)) K = B;
                if (H == D && H != F && H != B && (El >= Hl || E == G) && ANY3(E, A, G, I) && (El < Hl || G != H || E != S || E != Q)) L = H;
                if (F == H && F != B && F != D && (El >= Fl || E == I) && ANY3(E, C, G, I) && (El < Fl || I != H || E != R || E != S)) M = F;
                /* intersections */
                if (E != F && EQ4(E, C, I, D, Q) && EQ2(F, B, H) && F != s[3]) K = M = F;
                if (E != D && EQ4(E, A, G, F, R) && EQ2(D, B, H) && D != s[-3]) J = L = D;
                if (E != H && EQ4(E, G, I, B, P) && EQ2(H, D, F) && H != s[3 * a]) L = M = H;
                if (E != B && EQ4(E, A, C, H, S) && EQ2(B, D, F) && B != s[-3 * a]) J = K = B;
                if (Bl < El && EQ4(E, G, H, I, S) && NONE4(E, A, D, C, F)) J = K = B;
                if (Hl < El && EQ4(E, A, B, C, P) && NONE4(E, D, G, I, F)) L = M = H;
                if (Fl < El && EQ4(E, A, D, G, Q) && NONE4(E, B, C, I, H)) K = M = F;
                if (Dl < El && EQ4(E, C, F, I, R) && NONE4(E, B, A, G, H)) J = L = D;
                /* 2:1 slopes */
                if (H != B) {
                    if (H != A && H != E && H != C) {
                        if (EQ3(H, G, F, R) && NONE2(H, D, s[-a + 2])) L = M;
                        if (EQ3(H, I, D, Q) && NONE2(H, F, s[-a - 2])) M = L;
                    }
                    if (B != I && B != G && B != E) {
                        if (EQ3(B, A, F, R) && NONE2(B, D, s[a + 2])) J = K;
                        if (EQ3(B, C, D, Q) && NONE2(B, F, s[a - 2])) K = J;
                    }
                }
                if (F != D) {
                    if (D != I && D != E && D != C) {
                        if (EQ3(D, A, H, S) && NONE2(D, B, s[2 * a + 1])) J = L;
                        if (EQ3(D, G, B, P) && NONE2(D, H, s[-2 * a + 1])) L = J;
                    }
                    if (F != E && F != A && F != G) {
                        if (EQ3(F, C, H, S) && NONE2(F, B, s[2 * a - 1])) K = M;
                        if (EQ3(F, I, B, P) && NONE2(F, H, s[-2 * a - 1])) M = K;
                    }
                }
            }
            o[0] = J; o[1] = K; o[w] = L; o[w + 1] = M;
        }
}

/* ---- xBR ---- */

/* how much of small pixel (x, y) of n x n, 0..256, lies past an edge through the pixel's bottom right corner */
enum { CUT_CORNER, CUT_DIAGONAL, CUT_FLAT, CUT_STEEP, CUTS };
static uint16_t cover[5][CUTS][4][4];
static void covers(void)
{
    static const float line[CUTS][3] = { { 1, 1, 1.75f }, { 1, 1, 1.5f }, { 1, 2, 2 }, { 2, 1, 2 } };    /* a x + b y past c */
    int n, k, x, y, i, j;
    if (cover[2][CUT_DIAGONAL][1][1]) return;
    for (n = 2; n <= 4; n++) for (k = 0; k < CUTS; k++) for (y = 0; y < n; y++) for (x = 0; x < n; x++) {
        int in = 0;
        for (j = 0; j < 16; j++) for (i = 0; i < 16; i++)
            in += line[k][0] * (x + (i + 0.5f) / 16) / n + line[k][1] * (y + (j + 0.5f) / 16) / n > line[k][2];
        cover[n][k][y][x] = (uint16_t)in;
    }
}

static uint32_t mix(uint32_t a, uint32_t b, uint32_t t)      /* t of 256 of b */
{
    uint32_t rb = (a & 0xFF00FF) * (256 - t) + (b & 0xFF00FF) * t, g = (a & 0xFF00) * (256 - t) + (b & 0xFF00) * t;
    return 0xFF000000u | (rb >> 8 & 0xFF00FF) | (g >> 8 & 0xFF00);
}

static int dist(const yuv *a, const yuv *b) { return abs(a->y - b->y) + abs(a->u - b->u) + abs(a->v - b->v); }

static void diag_rows(void *ctx, int from, int to)      /* from..to of h + 2 EDGE rows */
{
    const pass *p = (const pass *)ctx;
    int x, y, a = ACROSS(p);
    for (y = from; y < to; y++)
        for (x = 0; x < a - 1; x++) {
            long q = (long)y * a + x;
            p->diag[2 * q] = y < p->h + 2 * EDGE - 1 ? dist(p->yuv + q, p->yuv + q + a + 1) : 0;
            p->diag[2 * q + 1] = y ? dist(p->yuv + q, p->yuv + q - a + 1) : 0;
        }
}

/* The pixels round E for its bottom right corner, as steps from E. Each next corner is the same turned a quarter to the left. */
enum { B, C, D, F, G, H, I, F4, I4, H5, I5, E, AROUND };
static const signed char steps[AROUND][2] = { { 0, -1 }, { 1, -1 }, { -1, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 }, { 2, 0 }, { 2, 1 }, { 0, 2 }, { 1, 2 }, { 0, 0 } };
/* the pairs whose colours xBR compares, all of them diagonal neighbours: the first five along the corner's edge, the rest across it */
enum { HF, EC, EG, IH5, IF4, EI, HD, HI5, FI4, FB, PAIRS };
static const unsigned char pairs[PAIRS][2] = { { H, F }, { E, C }, { E, G }, { I, H5 }, { I, F4 }, { E, I }, { H, D }, { H, I5 }, { F, I4 }, { F, B } };
#define LIKE 155                /* two colours nearer than this are the same edge's */

static void xbr_rows(void *ctx, int from, int to)
{
    const pass *p = (const pass *)ctx;
    int x, y, i, j, turn, n = p->n, w = p->w * n, a = ACROSS(p), at[4][AROUND], pair[4][PAIRS];
    for (turn = 0; turn < 4; turn++) {
        int px[AROUND], py[AROUND];
        for (i = 0; i < AROUND; i++) {
            px[i] = turn == 0 ? steps[i][0] : turn == 1 ? steps[i][1] : turn == 2 ? -steps[i][0] : -steps[i][1];
            py[i] = turn == 0 ? steps[i][1] : turn == 1 ? -steps[i][0] : turn == 2 ? -steps[i][1] : steps[i][0];
            at[turn][i] = py[i] * a + px[i];
        }
        for (i = 0; i < PAIRS; i++) {
            int l = pairs[i][0], r = pairs[i][1];
            if (px[l] > px[r]) { int t = l; l = r; r = t; }
            pair[turn][i] = 2 * at[turn][l] + (py[r] < py[l]);
        }
    }
    for (y = from; y < to; y++)
        for (x = 0; x < p->w; x++) {
            uint32_t *o = p->d + ((long)y * w + x) * n, big[4][4];
            const uint32_t *s = p->in + PIXEL(p, x, y), e = s[0];
            const yuv *v = p->yuv + PIXEL(p, x, y);
            for (j = 0; j < n; j++) for (i = 0; i < n; i++) big[j][i] = e;
            for (turn = 0; turn < 4; turn++) {
                const int *k = at[turn], *q = pair[turn], *d = p->diag + 2 * PIXEL(p, x, y);
                uint32_t px;
                int along, across, cut[2], cuts = 0;
                if (e == s[k[F]] || e == s[k[H]]) continue;
                along = 4 * d[q[HF]] + d[q[EC]] + d[q[EG]] + d[q[IH5]] + d[q[IF4]];
                across = 4 * d[q[EI]] + d[q[HD]] + d[q[HI5]] + d[q[FI4]] + d[q[FB]];
                if (along > across) continue;
                px = dist(v, v + k[F]) <= dist(v, v + k[H]) ? s[k[F]] : s[k[H]];
                if (along < across && ((d[q[FB]] >= LIKE && d[q[HD]] >= LIKE) || (d[q[EI]] < LIKE && d[q[FI4]] >= LIKE && d[q[HI5]] >= LIKE)
                                       || d[q[EG]] < LIKE || d[q[EC]] < LIKE)) {
                    int fg = dist(v + k[F], v + k[G]), hc = dist(v + k[H], v + k[C]);
                    if (2 * fg <= hc && e != s[k[G]] && s[k[D]] != s[k[G]]) cut[cuts++] = CUT_FLAT;
                    if (fg >= 2 * hc && e != s[k[C]] && s[k[B]] != s[k[C]]) cut[cuts++] = CUT_STEEP;
                    if (!cuts) cut[cuts++] = CUT_DIAGONAL;
                } else cut[cuts++] = CUT_CORNER;
                for (j = 0; j < n; j++) for (i = 0; i < n; i++) {
                    uint32_t t = cover[n][cut[0]][j][i], *small;
                    if (cuts > 1 && cover[n][cut[1]][j][i] > t) t = cover[n][cut[1]][j][i];
                    if (!t) continue;
                    small = turn == 0 ? &big[j][i] : turn == 1 ? &big[n - 1 - i][j] : turn == 2 ? &big[n - 1 - j][n - 1 - i] : &big[i][n - 1 - j];
                    *small = mix(*small, px, t);
                }
            }
            for (j = 0; j < n; j++) memcpy(o + (long)j * w, big[j], (size_t)n * sizeof *o);
        }
}

static int room(void **p, long *cap, long need, size_t size)
{
    if (need <= *cap) return 1;
    free(*p);
    *p = malloc((size_t)need * size);
    *cap = *p ? need : 0;
    return *p != NULL;
}

const uint32_t *ob_pixel_filter(ob_scale_mode mode, const uint32_t *src, int *w, int *h, int *pitch)
{
    static uint32_t *buf[2], *in;
    static yuv *colour;
    static int *diag;
    static long cap[2], in_cap, colour_cap, diag_cap;
    void (*rows)(void *, int, int) = scale_rows;
    int n = 2, passes = 1, i;
    pass p;
    switch (mode) {
    case OB_MODE_SCALE2X: break;
    case OB_MODE_SCALE3X: n = 3; break;
    case OB_MODE_SCALE4X: passes = 2; break;
    case OB_MODE_MMPX2X: rows = mmpx_rows; break;
    case OB_MODE_MMPX4X: rows = mmpx_rows; passes = 2; break;
    case OB_MODE_XBR2X: rows = xbr_rows; break;
    case OB_MODE_XBR3X: rows = xbr_rows; n = 3; break;
    case OB_MODE_XBR4X: rows = xbr_rows; n = 4; break;
    default: return src;
    }
    if (!src || *w < 1 || *h < 1) return src;
    if (rows == xbr_rows) covers();
    for (i = 0; i < passes; i++) {
        long all = (long)(*w + 2 * EDGE) * (*h + 2 * EDGE);
        if (!room((void **)&buf[i], &cap[i], (long)*w * *h * n * n, sizeof *buf[i]) || !room((void **)&in, &in_cap, all, sizeof *in)
            || (rows == xbr_rows && (!room((void **)&colour, &colour_cap, all, sizeof *colour) || !room((void **)&diag, &diag_cap, all * 2, sizeof *diag))))
            return src;
        p.src = src; p.w = *w; p.h = *h; p.pitch = *pitch < *w ? *w : *pitch; p.n = n; p.d = buf[i]; p.in = in;
        p.yuv = rows == xbr_rows ? colour : NULL;
        p.diag = diag;
        ob_rows(edge_rows, &p, p.h + 2 * EDGE);
        if (rows == xbr_rows) ob_rows(diag_rows, &p, p.h + 2 * EDGE);
        ob_rows(rows, &p, p.h);
        src = buf[i];
        *w *= n;
        *h *= n;
        *pitch = *w;
    }
    return src;
}
