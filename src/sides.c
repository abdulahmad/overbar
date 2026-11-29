/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (c) 2026 abdulahmad
 *
 * The select-sides screen (overbar/sides.h). Its messages (OB_NET_TYPE_SIDES), kind u8 first:
 *   ADD     local u8, name (length u8, bytes)          a guest's device, to the host
 *   REMOVE  local u8                                   a guest's device gone, to the host
 *   INPUT   local u8, input u8                         a press on a guest's device, to the host
 *   STATE   open u8, done u8, the teams' names (each length u8, bytes), devices u8, then each:
 *           owner u8, local u8, team + 1 u8, ready u8, name     the host's, to every guest; then for each team
 *           its jerseys u8, the one chosen u8, their names (a host from before jerseys sends none: no choice) */
#include "overbar/sides.h"
#include <stdio.h>
#include <string.h>
#include "sides_icons.h"
#include "mdrt/menu.h"

enum { K_ADD = 1, K_REMOVE, K_INPUT, K_STATE };

static void name_copy(char *to, const char *from, size_t n)
{
    size_t i = 0;
    if (from)
        for (; i < n && i < OB_SIDES_NAME && from[i]; i++) to[i] = (from[i] >= 32 && from[i] < 127) ? from[i] : '?';
    to[i] = 0;
}

void ob_sides_init(ob_sides *s, const ob_sides_game *g, int me, void (*send)(void *, int, const void *, size_t), void *ud)
{
    int t;
    memset(s, 0, sizeof *s);
    s->g = *g;
    if (s->g.teams < 1) s->g.teams = 1;
    if (s->g.teams > OB_SIDES_MAX_TEAMS) s->g.teams = OB_SIDES_MAX_TEAMS;
    if (s->g.seats < 1 || s->g.seats > OB_SIDES_MAX_SEATS) s->g.seats = s->g.seats < 1 ? 1 : OB_SIDES_MAX_SEATS;
    if (s->g.per_team <= 0 || s->g.per_team > s->g.seats) s->g.per_team = s->g.seats;
    for (t = 0; t < s->g.teams; t++) name_copy(s->team[t], g->team_name[t] ? g->team_name[t] : (t ? "Home" : "Away"), 64);
    s->me = me;
    s->online = send != NULL;
    s->host = !s->online || me == 0;
    s->send = send;
    s->send_ud = ud;
}

/* ---- the messages ---- */

typedef struct wr { uint8_t b[16 + OB_SIDES_MAX_TEAMS * (25 + 2 + OB_SIDES_MAX_JERSEYS * 25) + OB_SIDES_MAX_DEVICES * 28]; size_t n; } wr;
static void w8(wr *w, int v) { if (w->n < sizeof w->b) w->b[w->n++] = (uint8_t)v; }
static void wstr(wr *w, const char *s) { size_t i, n = strlen(s); w8(w, (int)n); for (i = 0; i < n; i++) w8(w, s[i]); }

typedef struct rd { const uint8_t *b; size_t n, at; int bad; } rd;
static int r8(rd *r) { if (r->at >= r->n) { r->bad = 1; return 0; } return r->b[r->at++]; }
static void rstr(rd *r, char *to)
{
    size_t n = (size_t)r8(r);
    if (r->at + n > r->n) { r->bad = 1; to[0] = 0; return; }
    name_copy(to, (const char *)r->b + r->at, n);
    r->at += n;
}

static void send_state(ob_sides *s, int to)
{
    wr w;
    int t, i;
    if (!s->send || !s->host) return;
    w.n = 0;
    w8(&w, K_STATE); w8(&w, s->open); w8(&w, s->done);
    for (t = 0; t < s->g.teams; t++) wstr(&w, s->team[t]);
    w8(&w, s->n);
    for (i = 0; i < s->n; i++) {
        const ob_sides_device *d = &s->d[i];
        w8(&w, d->owner); w8(&w, d->local); w8(&w, d->team + 1); w8(&w, d->ready); wstr(&w, d->name);
    }
    for (t = 0; t < s->g.teams; t++) {
        w8(&w, s->jerseys[t]); w8(&w, s->jersey[t]);
        for (i = 0; i < s->jerseys[t]; i++) wstr(&w, s->jersey_name[t][i]);
    }
    s->send(s->send_ud, to, w.b, w.n);
}

static void changed(ob_sides *s)
{
    s->changes++;
    send_state(s, -1);
}

/* ---- the model ---- */

int ob_sides_find(const ob_sides *s, int owner, int local)
{
    int i;
    for (i = 0; i < s->n; i++) if (s->d[i].owner == owner && s->d[i].local == local) return i;
    return -1;
}

static int on_team(const ob_sides *s, int team)
{
    int i, c = 0;
    for (i = 0; i < s->n; i++) if (s->d[i].team == team) c++;
    return c;
}

static int seated(const ob_sides *s)
{
    int i, c = 0;
    for (i = 0; i < s->n; i++) if (s->d[i].team != OB_SIDES_MIDDLE) c++;
    return c;
}

int ob_sides_all_ready(const ob_sides *s)
{
    int i;
    for (i = 0; i < s->n; i++) if (s->d[i].team != OB_SIDES_MIDDLE && !s->d[i].ready) return 0;
    return 1;
}

void ob_sides_open(ob_sides *s)
{
    int i;
    s->dragging = 0;
    if (!s->host) { s->open = 1; return; }        /* a guest's shows; the host's state says what is on it */
    for (i = 0; i < s->n; i++) { s->d[i].team = OB_SIDES_MIDDLE; s->d[i].ready = 0; }
    s->open = 1;
    s->done = 0;
    changed(s);
}

void ob_sides_close(ob_sides *s)
{
    s->open = 0;
    if (s->host) changed(s);
}

void ob_sides_set_team(ob_sides *s, int team, const char *name)
{
    if (!s->host || team < 0 || team >= s->g.teams) return;
    name_copy(s->team[team], name, 64);
    changed(s);
}

static int add(ob_sides *s, int owner, int local, const char *name)
{
    int i = ob_sides_find(s, owner, local);
    if (i < 0) {
        if (s->n >= OB_SIDES_MAX_DEVICES) return -1;
        i = s->n++;
        s->d[i].owner = (int8_t)owner;
        s->d[i].local = (int8_t)local;
        s->d[i].team = OB_SIDES_MIDDLE;
        s->d[i].ready = 0;
    }
    name_copy(s->d[i].name, name, 64);
    changed(s);
    return i;
}

static void drop(ob_sides *s, int i)
{
    memmove(&s->d[i], &s->d[i + 1], (size_t)(s->n - i - 1) * sizeof s->d[0]);
    s->n--;
}

static void say_add(ob_sides *s, int local, const char *name)
{
    wr w;
    w.n = 0;
    w8(&w, K_ADD); w8(&w, local); wstr(&w, name);
    s->send(s->send_ud, 0, w.b, w.n);
}

int ob_sides_add(ob_sides *s, int local, const char *name)
{
    int i;
    if (local < 0 || local > 127) return -1;
    if (!s->host) {
        for (i = 0; i < s->nmine && s->mine[i].local != local; i++) {}
        if (i == s->nmine) {
            if (s->nmine >= OB_SIDES_MAX_DEVICES) return -1;
            s->nmine++;
        }
        s->mine[i].local = (int8_t)local;
        name_copy(s->mine[i].name, name, 64);
        say_add(s, local, s->mine[i].name);
        return ob_sides_find(s, s->me, local);
    }
    return add(s, s->me, local, name);
}

void ob_sides_remove(ob_sides *s, int local)
{
    int i;
    if (!s->host) {
        wr w;
        for (i = 0; i < s->nmine; i++)
            if (s->mine[i].local == local) { memmove(&s->mine[i], &s->mine[i + 1], (size_t)(s->nmine - i - 1) * sizeof s->mine[0]); s->nmine--; break; }
        w.n = 0;
        w8(&w, K_REMOVE); w8(&w, local);
        s->send(s->send_ud, 0, w.b, w.n);
        return;
    }
    if ((i = ob_sides_find(s, s->me, local)) >= 0) { drop(s, i); changed(s); }
}

void ob_sides_machine_gone(ob_sides *s, int machine)
{
    int i, any = 0;
    if (!s->host) return;
    for (i = s->n - 1; i >= 0; i--) if (s->d[i].owner == machine) { drop(s, i); any = 1; }
    if (any) changed(s);
}

void ob_sides_machine_came(ob_sides *s, int machine)
{
    int i;
    if (s->host) { send_state(s, machine); return; }
    if (machine == 0 && s->send)
        for (i = 0; i < s->nmine; i++) say_add(s, s->mine[i].local, s->mine[i].name);
}

static void commit(ob_sides *s)
{
    ob_sides_seat seat[OB_SIDES_MAX_SEATS];
    int n = ob_sides_seats(s, seat, OB_SIDES_MAX_SEATS);
    s->done = 1;
    s->open = 0;
    changed(s);
    if (s->g.apply) s->g.apply(s->g.ud, seat, n);
}

void ob_sides_set_jerseys(ob_sides *s, int team, const char *const *names, int n)
{
    int i;
    if (!s->host || team < 0 || team >= s->g.teams) return;
    if (n < 0 || !names) n = 0;
    if (n > OB_SIDES_MAX_JERSEYS) n = OB_SIDES_MAX_JERSEYS;
    for (i = 0; i < n; i++) name_copy(s->jersey_name[team][i], names[i], 64);
    s->jerseys[team] = n;
    s->jersey[team] = 0;
    changed(s);
}

int ob_sides_jersey(const ob_sides *s, int team)
{
    if (team < 0 || team >= s->g.teams || s->jerseys[team] < 2) return 0;
    return s->jersey[team];
}

/* (the deciding machine) an input from a device; 1 when used */
static int apply(ob_sides *s, int owner, int local, int in)
{
    int i = ob_sides_find(s, owner, local), to;
    ob_sides_device *d;
    if (!s->open || s->done) return 0;
    if (i < 0) return 1;
    d = &s->d[i];
    switch (in) {
    case MDRT_MENU_UP:
    case MDRT_MENU_DOWN:                               /* its team's jersey: the next, or the one before */
        if (d->team == OB_SIDES_MIDDLE || s->jerseys[d->team] < 2) return 1;
        to = s->jersey[d->team] + (in == MDRT_MENU_DOWN ? 1 : s->jerseys[d->team] - 1);
        s->jersey[d->team] = to % s->jerseys[d->team];
        changed(s);
        return 1;
    case MDRT_MENU_LEFT:
    case MDRT_MENU_RIGHT:
        if (s->g.teams == 1) to = d->team == OB_SIDES_MIDDLE ? 0 : OB_SIDES_MIDDLE;
        else if (in == MDRT_MENU_LEFT) to = d->team == OB_SIDES_MIDDLE ? 0 : d->team == 0 ? 0 : d->team == s->g.teams - 1 ? OB_SIDES_MIDDLE : d->team - 1;
        else to = d->team == OB_SIDES_MIDDLE ? s->g.teams - 1 : d->team == s->g.teams - 1 ? d->team : d->team == 0 ? OB_SIDES_MIDDLE : d->team + 1;
        if (to == d->team) return 1;
        if (to != OB_SIDES_MIDDLE && (on_team(s, to) >= s->g.per_team || (d->team == OB_SIDES_MIDDLE && seated(s) >= s->g.seats)))
            return 1;                                  /* that side is full */
        d->team = (int8_t)to;
        d->ready = 0;
        changed(s);
        return 1;
    case MDRT_MENU_OK:
        if (d->team != OB_SIDES_MIDDLE && !d->ready) { d->ready = 1; changed(s); return 1; }
        if (owner == 0 && d->team != OB_SIDES_MIDDLE && seated(s) > 0 && ob_sides_all_ready(s)) commit(s);   /* the deciding machine starts the game (a device waiting in the middle cannot) */
        return 1;
    case MDRT_MENU_BACK:
        if (d->ready) d->ready = 0;
        else if (d->team != OB_SIDES_MIDDLE) d->team = OB_SIDES_MIDDLE;
        else return 0;                                 /* the port may leave the screen */
        changed(s);
        return 1;
    }
    return 1;
}

int ob_sides_input(ob_sides *s, int local, int in)
{
    if (!s->host) {
        wr w;
        if (!s->open || s->done) return 0;
        w.n = 0;
        w8(&w, K_INPUT); w8(&w, local); w8(&w, in);
        s->send(s->send_ud, 0, w.b, w.n);
        return 1;
    }
    return apply(s, s->me, local, in);
}

int ob_sides_message(ob_sides *s, int from, const void *data, size_t size)
{
    rd r;
    int kind, local, t, i, n, was_done;
    char name[OB_SIDES_NAME + 1];
    ob_sides_device d[OB_SIDES_MAX_DEVICES];
    r.b = data; r.n = size; r.at = 0; r.bad = 0;
    kind = r8(&r);
    if (s->host) {
        uint32_t before = s->changes;
        if (from <= 0 || !s->online) return 0;       /* only guests send to the host */
        local = r8(&r);
        switch (kind) {
        case K_ADD: rstr(&r, name); if (!r.bad) add(s, from, local, name); break;
        case K_REMOVE: if ((i = ob_sides_find(s, from, local)) >= 0) { drop(s, i); changed(s); } break;
        case K_INPUT: t = r8(&r); if (!r.bad) apply(s, from, local, t); break;
        }
        return s->changes != before;
    }
    if (kind != K_STATE || from != 0) return 0;
    {
        int open = r8(&r), done = r8(&r);
        char team[OB_SIDES_MAX_TEAMS][OB_SIDES_NAME + 1];
        for (t = 0; t < s->g.teams; t++) rstr(&r, team[t]);
        n = r8(&r);
        if (n > OB_SIDES_MAX_DEVICES) return 0;
        for (i = 0; i < n; i++) {
            d[i].owner = (int8_t)r8(&r);
            d[i].local = (int8_t)r8(&r);
            d[i].team = (int8_t)(r8(&r) - 1);
            d[i].ready = (uint8_t)r8(&r);
            rstr(&r, d[i].name);
            if (d[i].team < OB_SIDES_MIDDLE || d[i].team >= s->g.teams) r.bad = 1;
        }
        {   int jn[OB_SIDES_MAX_TEAMS] = { 0 }, jc[OB_SIDES_MAX_TEAMS] = { 0 }, j;
            char jname[OB_SIDES_MAX_TEAMS][OB_SIDES_MAX_JERSEYS][OB_SIDES_NAME + 1];
            for (t = 0; t < s->g.teams && r.at < r.n; t++) {     /* (none from a host from before jerseys) */
                jn[t] = r8(&r); jc[t] = r8(&r);
                if (jn[t] > OB_SIDES_MAX_JERSEYS || (jn[t] && jc[t] >= jn[t])) { r.bad = 1; break; }
                for (j = 0; j < jn[t]; j++) rstr(&r, jname[t][j]);
            }
            if (r.bad) return 0;
            for (t = 0; t < s->g.teams; t++) {
                s->jerseys[t] = jn[t];
                s->jersey[t] = jc[t];
                for (j = 0; j < jn[t]; j++) memcpy(s->jersey_name[t][j], jname[t][j], sizeof jname[t][j]);
            }
        }
        was_done = s->done;
        s->open = open;
        s->done = done;
        memcpy(s->team, team, sizeof team);
        memcpy(s->d, d, (size_t)n * sizeof d[0]);
        s->n = n;
        s->changes++;
        if (done && !was_done && s->g.apply) {
            ob_sides_seat seat[OB_SIDES_MAX_SEATS];
            int k = ob_sides_seats(s, seat, OB_SIDES_MAX_SEATS);
            s->g.apply(s->g.ud, seat, k);
        }
    }
    return 1;
}

/* ---- what the game takes ---- */

int ob_sides_seats(const ob_sides *s, ob_sides_seat *seat, int max)
{
    int t, i, k = 0;
    for (t = 0; t < s->g.teams; t++)
        for (i = 0; i < s->n; i++)
            if (s->d[i].team == t && k < max && k < s->g.seats) {
                seat[k].team = t;
                seat[k].owner = s->d[i].owner;
                seat[k].local = s->d[i].local;
                seat[k].name = s->d[i].name;
                k++;
            }
    return k;
}

int ob_sides_seat_of(const ob_sides *s, int owner, int local)
{
    ob_sides_seat seat[OB_SIDES_MAX_SEATS];
    int k, n = ob_sides_seats(s, seat, OB_SIDES_MAX_SEATS);
    for (k = 0; k < n; k++) if (seat[k].owner == owner && seat[k].local == local) return k;
    return -1;
}

void ob_sides_owners(const ob_sides *s, int8_t *owner, int pads, int per_seat)
{
    ob_sides_seat seat[OB_SIDES_MAX_SEATS];
    int k, j, n = ob_sides_seats(s, seat, OB_SIDES_MAX_SEATS);
    if (per_seat < 1) per_seat = 1;
    for (j = 0; j < pads; j++) owner[j] = -1;
    for (k = 0; k < n; k++)
        for (j = 0; j < per_seat; j++)
            if (k * per_seat + j < pads) owner[k * per_seat + j] = (int8_t)seat[k].owner;
}

unsigned ob_sides_teams_of(const ob_sides *s, int machine)
{
    ob_sides_seat seat[OB_SIDES_MAX_SEATS];
    int k, n = ob_sides_seats(s, seat, OB_SIDES_MAX_SEATS);
    unsigned m = 0;
    for (k = 0; k < n; k++) if (seat[k].owner == machine) m |= 1u << seat[k].team;
    return m;
}

uint32_t ob_sides_hotkeys_filter(uint32_t in, const ob_sides_hotkey *key, int n, unsigned teams)
{
    int i;
    for (i = 0; i < n; i++)
        if (key[i].team < 0 || key[i].team >= 32 || !(teams & (1u << key[i].team))) in &= ~key[i].bits;
    return in;
}

/* ---- drawing ---- */

/* The screen is laid out on the console's 320 x 224 and drawn at the largest whole-number scale that fits the picture,
 * centred, with the NHL 94 Rewind look: a blue field, a CONTROLLER SETUP plate, a plate for each team, each device as its
 * icon in the team's column (the middle when it has none) with a star that fills when it is ready. A game gives its own art
 * through ob_sides_skin (the field, its font, the team colours); without them it is drawn with Overbar's. */
#define LW 320
#define LH 224

typedef struct cv { uint32_t *px; int w, h, pitch, s, ox, oy; const ob_sides_skin *k; int grey; } cv;

static void cfill(cv *c, int x, int y, int w, int h, uint32_t rgb)
{
    int i, j, x0 = c->ox + x * c->s, y0 = c->oy + y * c->s, x1 = x0 + w * c->s, y1 = y0 + h * c->s;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > c->w) x1 = c->w;
    if (y1 > c->h) y1 = c->h;
    for (j = y0; j < y1; j++)
        for (i = x0; i < x1; i++) {
            uint32_t *q = &c->px[(size_t)j * c->pitch + i], v = rgb;
            if (c->grey) {                            /* (a device the mouse has taken: a grey ghost of it, half see-through) */
                unsigned l = ((rgb >> 16 & 255) * 3 + (rgb >> 8 & 255) * 6 + (rgb & 255)) / 10, b = *q;
                l = l / 2 + 64;
                v = ((((b >> 16 & 255) + l) / 2) << 16) | ((((b >> 8 & 255) + l) / 2) << 8) | (((b & 255) + l) / 2);
            }
            *q = 0xFF000000u | v;
        }
}

/* the width of s in game pixels at mul times the font's size */
static int cwidth(const cv *c, const char *s, int mul)
{
    if (c->k->text_width) return c->k->text_width(c->k->ud, s, mul > 1);
    return (int)strlen(s) * 6 * mul;
}

/* s with its top left at game pixel x, y, mul times the size, a shadow under it */
static void ctext(cv *c, int x, int y, const char *s, uint32_t rgb, int mul)
{
    char b[80];
    uint32_t t[80 * 6 * 3 * 10 * 3];
    int n, len = (int)strlen(s), i, j, tw, th = 9;
    if (len > 79) len = 79;
    memcpy(b, s, (size_t)len);
    b[len] = 0;
    if (c->k->text) {
        c->k->text(c->k->ud, c->px + (size_t)(c->oy + y * c->s) * c->pitch + (c->ox + x * c->s), c->w - (c->ox + x * c->s), c->h - (c->oy + y * c->s), c->pitch,
                   0, 0, b, 0xFF000000u | rgb, mul > 1, c->s);
        return;
    }
    tw = len * 6 + 1;
    if (tw * th > (int)(sizeof t / sizeof t[0])) return;
    memset(t, 0, (size_t)tw * th * sizeof t[0]);
    mdrt_menu_text(t, tw, th, tw, 0, 0, b, 0xFF000000u | rgb);
    n = c->s * mul;
    for (j = 0; j < th * n; j++) {
        int yy = c->oy + y * c->s + j;
        if (yy < 0 || yy >= c->h) continue;
        for (i = 0; i < tw * n; i++) {
            int xx = c->ox + x * c->s + i;
            uint32_t v = t[(j / n) * tw + i / n];
            if (v && xx >= 0 && xx < c->w) c->px[(size_t)yy * c->pitch + xx] = v | 0xFF000000u;
        }
    }
}

static void ctext_c(cv *c, int x, int w, int y, const char *s, uint32_t rgb, int mul)
{
    ctext(c, x + (w - cwidth(c, s, mul)) / 2, y, s, rgb, mul);
}

static uint32_t icon_rgb(char l)
{
    switch (l) {
    case '0': return 0x000000; case '1': return 0x181818; case '2': return 0x2C2C2C; case '3': return 0x484848;
    case '4': return 0x686868; case 'W': return 0xE0E0E0; case 'B': return 0x3880F0; case 'Y': return 0xF0C820;
    case 'R': return 0xE0506A; case 'G': return 0x50B030; default: return 0;
    }
}

static void cicon(cv *c, int kind, int x, int y)
{
    const ob_icon *ic = &ob_icons[kind];
    int j, i;
    for (j = 0; j < ic->h; j++)
        for (i = 0; i < ic->w; i++) {
            if (ic->px) {
                uint32_t v = ic->px[j * ic->w + i];
                if (v >> 24) cfill(c, x + i, y + j, 1, 1, v & 0xFFFFFF);
            } else if (ic->rows[j][i] != '.')
                cfill(c, x + i, y + j, 1, 1, icon_rgb(ic->rows[j][i]));
        }
}

/* the star (37 x 21 game pixels, from the game's own screen): an outline in rgb with its dark shadow; always empty */
static void cstar(cv *c, int x, int y, uint32_t rgb)
{
    int j, i;
    for (j = 0; j < ob_star_h; j++)
        for (i = 0; i < ob_star_w; i++) {
            char l = ob_star_rows[j][i];
            if (l == 'c') cfill(c, x + i, y + j, 1, 1, rgb);
            else if (l == 's') cfill(c, x + i, y + j, 1, 1, 0x240024);
        }
}

static uint32_t starrgb_of(int i)
{
    static const uint32_t rgb[4] = { 0xB6496D, 0x0092FF, 0x24B66D, 0xFFDB24 };
    return rgb[i & 3];
}

static int kind_of(const char *name)
{
    char b[16];
    size_t i;
    for (i = 0; i < sizeof b - 1 && name[i]; i++) b[i] = (char)(name[i] >= 'A' && name[i] <= 'Z' ? name[i] + 32 : name[i]);
    b[i] = 0;
    if (!strncmp(b, "keyboard", 8)) return OB_ICON_KEYBOARD;
    if (!strncmp(b, "mouse", 5)) return OB_ICON_MOUSE;
    return OB_ICON_PAD;
}

static void cplate(cv *c, int x, int y, int w, int h, uint32_t fill, uint32_t band, const char *text)
{
    if (c->k->frame && !band) {                       /* the game's frame, black inside */
        c->k->frame(c->k->ud, c->px, c->w, c->h, c->pitch, c->ox + x * c->s, c->oy + y * c->s, w * c->s, h * c->s, c->s);
        return;
    }
    cfill(c, x, y, w, h, 0x8C8CA8);
    cfill(c, x + 2, y + 2, w - 4, h - 4, fill);
    if (band) cfill(c, x + 2, y + h - 7, w - 4, 5, band);
    if (text) ctext_c(c, x, w, y + (h - 8) / 2 - 1, text, 0xFFFFFF, 1);
}

void ob_sides_draw(const ob_sides *s, uint32_t *px, int w, int h, int pitch)
{
    static const ob_sides_skin none;
    cv c;
    const ob_sides_skin *k = &s->g.skin;
    int teams = s->g.teams, i, t, cols = 3, cx[3], rowh, top = 90, lbl;
    const char *foot;
    char line[64];
    uint32_t col2[2] = { k->team_rgb[0] ? k->team_rgb[0] : 0xE03030u, k->team_rgb[1] ? k->team_rgb[1] : 0x3060E0u };
    if (!s->open || w < 64 || h < 48) return;
    if (!k) k = &none;
    c.px = px; c.w = w; c.h = h; c.pitch = pitch; c.k = k; c.grey = 0;
    c.s = w / LW < h / LH ? w / LW : h / LH;
    if (c.s < 1) c.s = 1;
    c.ox = (w - LW * c.s) / 2;
    c.oy = (h - LH * c.s) / 2;
    /* the field */
    if (k->background) k->background(k->ud, px, w, h, pitch);
    else {
        int x, y;
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++) px[(size_t)y * pitch + x] = ((x / c.s) * 2 + (y / c.s)) % 56 < 9 ? 0xFF0000A2u : 0xFF0000B6u;
    }
    /* the title's box (a dark shadow round it, as on the game's screen) */
    {
        int x0 = c.ox + 17 * c.s, y0 = c.oy + 8 * c.s, x1 = c.ox + 303 * c.s, y1 = c.oy + 56 * c.s, x, y;
        for (y = y0 < 0 ? 0 : y0; y < y1 && y < h; y++)
            for (x = x0 < 0 ? 0 : x0; x < x1 && x < w; x++) {
                uint32_t v = px[(size_t)y * pitch + x];
                px[(size_t)y * pitch + x] = 0xFF000000u | (((v >> 16 & 255) * 5 / 8) << 16) | (((v >> 8 & 255) * 5 / 8) << 8) | ((v & 255) * 5 / 8);
            }
    }
    cplate(&c, 17, 8, 286, 48, 0x000000, 0, NULL);
    ctext_c(&c, 20, 280, 24, "CONTROLLER SETUP", 0xFFFFFF, 2);
    for (t = 0; t < 2 && t < teams; t++) {
        int x = t == 0 ? 20 : 212;
        if (k->team && k->team_w > 0) k->team(k->ud, px, w, h, pitch, c.ox + x * c.s, c.oy + 56 * c.s, t, c.s);   /* the game's own banner */
        else cplate(&c, x, 56, 88, 16, 0x00005C, col2[t], s->team[t]);
        if (s->jerseys[t] > 1) {                        /* its jersey between two small arrows (a game's font may have no < >): UP / DOWN change it */
            const char *jn = s->jersey_name[t][s->jersey[t]];
            int tw = cwidth(&c, jn, 1), x0 = x + 44 - tw / 2, j;
            ctext(&c, x0, 75, jn, 0xFFFFFF, 1);
            for (j = 0; j < 4; j++) {
                cfill(&c, x0 - 9 + 3 - j, 76 + j, 1 + j, 1, 0xFFFF00);   /* (pointing left) */
                cfill(&c, x0 - 9 + 3 - j, 82 - j, 1 + j, 1, 0xFFFF00);
                cfill(&c, x0 + tw + 4, 76 + j, 1 + j, 1, 0xFFFF00);      /* (pointing right) */
                cfill(&c, x0 + tw + 4, 82 - j, 1 + j, 1, 0xFFFF00);
            }
        }
        if (on_team(s, t) >= s->g.per_team) ctext_c(&c, x, 88, s->jerseys[t] > 1 ? 85 : 75, "TEAM FULL", 0xFFFF00, 1);
    }
    if (k->jersey)                                       /* each team's skater in its jersey, on the screen's outer side */
        for (t = 0; t < 2 && t < teams; t++)
            k->jersey(k->ud, px, w, h, pitch, c.ox + (t == 0 ? 4 : 280) * c.s, c.oy + 88 * c.s, 36 * c.s, 44 * c.s, t, s->jerseys[t] > 1 ? s->jersey[t] : 0, c.s);
    /* each column's devices: the controller, and the player's star beside it (on the middle of the screen's side) */
    for (i = 0; i < s->n; i++) {
        const ob_sides_device *d = &s->d[i];
        int col = d->team == OB_SIDES_MIDDLE ? 1 : d->team == 0 && teams != 1 ? 0 : 2;
        int kind = kind_of(d->name), n = s->n, sp = n <= 2 ? 60 : 120 / n, px0, py0, sx;   /* (a device keeps its row whatever the others do) */
        if (sp < 28) sp = 28;
        py0 = 120 + (i * 2 - (n - 1)) * sp / 2;
        px0 = col == 0 ? 45 : col == 2 ? 237 : 158;
        sx = col == 0 ? px0 + 36 : px0 - 36;
        c.grey = s->dragging && d->owner == s->me && d->local == s->drag_local;   /* (carried by the mouse: a ghost here, the device itself under the pointer) */
        cstar(&c, sx, py0 + 2, starrgb_of(i));
        cicon(&c, kind, px0 + (40 - ob_icons[kind].w) / 2, py0 + (27 - ob_icons[kind].h) / 2);
        if (d->ready && !c.grey) ctext_c(&c, px0 - 20, 80, py0 + 27, "READY", 0x40FF40, 1);            /* (a notice on each device that is ready) */
        c.grey = 0;
    }
    if (s->dragging && (i = ob_sides_find(s, s->me, s->drag_local)) >= 0) {   /* the carried device, solid, its middle at the pointer */
        int kind = kind_of(s->d[i].name), lx = (s->drag_x - c.ox) / c.s, ly = (s->drag_y - c.oy) / c.s;
        cstar(&c, lx - 20 - 36, ly - 13 + 2, starrgb_of(i));
        cicon(&c, kind, lx - ob_icons[kind].w / 2, ly - ob_icons[kind].h / 2);
    }
    (void)cols; (void)cx; (void)rowh; (void)top; (void)lbl; (void)line;
    if (!s->n) ctext_c(&c, 0, LW, 130, "No controller found", 0xFFFFFF, 1);
    {   int kb = ob_sides_find(s, s->me, 0);
        int key = kb >= 0 && s->d[kb].team != OB_SIDES_MIDDLE;      /* the keyboard has a seat: say its key */
        int jer = (s->jerseys[0] > 1 || (s->g.teams > 1 && s->jerseys[1] > 1)) && seated(s);   /* (a seated team has jerseys to choose) */
        if (jer && !ob_sides_all_ready(s)) foot = key ? "Left / Right: side   Up / Down: jersey   Enter: ready" : "Left / Right: side   Up / Down: jersey   OK: ready";
        else if (jer && s->host) foot = key ? "Up / Down: jersey   Press Enter to begin" : "Up / Down: jersey   Press Menu button to begin";
        else if (!seated(s)) foot = "Left / Right: pick a side";
        else if (!ob_sides_all_ready(s)) foot = key ? "Left / Right: pick a side   Enter: ready" : "Left / Right: pick a side   OK: ready";
        else if (s->host) foot = key ? "Press Enter to begin" : "Press Menu button to begin";
        else foot = "Waiting for the host to begin";
    }
    {   const char *gap = strstr(foot, "   ");     /* a line wider than the screen (the game's font is eight wide each) goes on two */
        if (gap && cwidth(&c, foot, 1) > LW - 24) {
            char a[64];
            size_t n = (size_t)(gap - foot);
            if (n > sizeof a - 1) n = sizeof a - 1;
            memcpy(a, foot, n);
            a[n] = 0;
            ctext_c(&c, 0, LW, 200, a, 0xFFFF00, 1);
            ctext_c(&c, 0, LW, 211, gap + 3, 0xFFFF00, 1);
        } else ctext_c(&c, 0, LW, 208, foot, 0xFFFF00, 1);
    }
}

/* the device under a point of the w x h picture the screen is drawn on (the same layout as ob_sides_draw): its index, or -1 */
int ob_sides_device_at(const ob_sides *s, int w, int h, int x, int y)
{
    int teams = s->g.teams, i, sc, ox, oy;
    if (!s->open || w < 64 || h < 48) return -1;
    sc = w / LW < h / LH ? w / LW : h / LH;
    if (sc < 1) sc = 1;
    ox = (w - LW * sc) / 2;
    oy = (h - LH * sc) / 2;
    for (i = 0; i < s->n; i++) {
        const ob_sides_device *d = &s->d[i];
        int col = d->team == OB_SIDES_MIDDLE ? 1 : d->team == 0 && teams != 1 ? 0 : 2;
        int n = s->n, sp = n <= 2 ? 60 : 120 / n, px0, py0, lx, ly;
        if (sp < 28) sp = 28;
        py0 = 120 + (i * 2 - (n - 1)) * sp / 2;
        px0 = col == 0 ? 45 : col == 2 ? 237 : 158;
        lx = (x - ox) / sc; ly = (y - oy) / sc;
        if (x >= ox && y >= oy && lx >= px0 - 4 && lx < px0 + 44 && ly >= py0 - 3 && ly < py0 + 30) return i;
    }
    return -1;
}

void ob_sides_drag(ob_sides *s, int on, int local, int x, int y)
{
    s->dragging = on != 0;
    s->drag_local = local;
    s->drag_x = x;
    s->drag_y = y;
    s->changes++;
}

int ob_sides_column_at(const ob_sides *s, int w, int h, int x)
{
    int sc = w / LW < h / LH ? w / LW : h / LH, lx;
    if (sc < 1) sc = 1;
    lx = (x - (w - LW * sc) / 2) / sc;
    if (s->g.teams == 1) return lx >= LW / 2;
    return lx < LW / 3 ? 0 : lx >= LW * 2 / 3 ? 2 : 1;
}

/* the jersey arrows under a point of the w x h picture (the same layout as ob_sides_draw): team * 2 + 1 for its right arrow (the next
 * jersey), team * 2 for its left (the one before), -1 none. The name between them counts as the right arrow */
int ob_sides_jersey_arrow_at(const ob_sides *s, int w, int h, int x, int y)
{
    cv c;
    int t, lx, ly;
    if (!s->open || w < 64 || h < 48) return -1;
    c.k = &s->g.skin;
    c.s = w / LW < h / LH ? w / LW : h / LH;
    if (c.s < 1) c.s = 1;
    c.ox = (w - LW * c.s) / 2;
    c.oy = (h - LH * c.s) / 2;
    if (x < c.ox || y < c.oy) return -1;
    lx = (x - c.ox) / c.s; ly = (y - c.oy) / c.s;
    if (ly < 72 || ly >= 87) return -1;
    for (t = 0; t < 2 && t < s->g.teams; t++) {
        int tw, x0;
        if (s->jerseys[t] < 2) continue;
        tw = cwidth(&c, s->jersey_name[t][s->jersey[t]], 1);
        x0 = (t == 0 ? 20 : 212) + 44 - tw / 2;
        if (lx >= x0 - 13 && lx < x0 - 1) return t * 2;
        if (lx >= x0 - 1 && lx < x0 + tw + 13) return t * 2 + 1;
    }
    return -1;
}
