/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (c) 2026 abdulahmad
 *
 * Overlay shell: PulseMan mdrt_menu pages filled from the shared model.
 * Always available (windowed, fullscreen, handheld). ` toggles it (and Esc on the console ports);
 * F12 toggles stats; F9 toggles the on-screen keyboard. Changes apply immediately (live preview).
 */
#include "overbar/overbar.h"
#include "overbar/vmenu.h"
#include "overbar/vfont.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *page_title(const ob_host *h, int page)
{
    switch (page) {
    case OB_PAGE_VIDEO: return "Video";
    case OB_PAGE_SOUND: return "Sound";
    case OB_PAGE_INPUT: return "Input";
    case OB_PAGE_CAPTURE: return "Capture";
    case OB_PAGE_ONLINE: return "Online Play";
    case OB_PAGE_KEYS: return "Keys";
    case OB_PAGE_GAME: return ob_game_page_title(h);
    case OB_PAGE_SEASON: return "Season";
    case OB_PAGE_SEASON_TEAMS: return "Pick a team";
    case OB_PAGE_SCALE_HI: return "Scaling (Hi-Res)";
    case OB_PAGE_SCALE_LO: return h->has_hires ? "Scaling (Lo-Res)" : "Scaling";
    case OB_PAGE_SCALE_MOVIE: return "Scaling (Movie)";
    case OB_PAGE_MODE_MOVIE: return "Scale Mode";
    case OB_PAGE_OPTS_MOVIE: return "Scale Mode options";
    case OB_PAGE_MODE_HI:
    case OB_PAGE_MODE_LO: return "Scale Mode";
    case OB_PAGE_OPTS_HI:
    case OB_PAGE_OPTS_LO: return "Scale Mode options";
    case OB_PAGE_MISTER: {
        const char *slash = strrchr(h->mister_dir, '/');
        if (slash && slash[1]) return slash + 1;
        if (h->mister_dir[0]) return h->mister_dir;
        return "MiSTer";
    }
    default: return "Overbar";
    }
}

/* the rows greyed (ob_item.dim), by their place in the overlay's list: drawn dim by either menu */
static unsigned char overlay_dim[OB_ITEMS_MAX];

void ob_overlay_build(ob_host *h)
{
    ob_item items[OB_ITEMS_MAX];
    int n = ob_page_items(h, h->overlay_page, items, OB_ITEMS_MAX);
    static const ob_host *built_host;
    static int built_page = -1;
    int i, sel = h->overlay.sel, top = h->overlay.top;
    int same = built_host == h && built_page == h->overlay_page;   /* the page built again (a value changed): its list stays where it was */
    mdrt_menu *m = &h->overlay;
    built_host = h;
    built_page = h->overlay_page;
    mdrt_menu_page(m, page_title(h, h->overlay_page));
    memset(overlay_dim, 0, sizeof overlay_dim);
    if (h->overlay_page == OB_PAGE_MISTER) memset(h->mister_row, 0, sizeof h->mister_row);
    if (h->overlay_page == OB_PAGE_SCALE_MOVIE)
        snprintf(m->subtitle, sizeof m->subtitle, "Used only while a movie plays. Changes show on the next movie frame.");
    else if (h->overlay_page == OB_PAGE_SCALE_HI || h->overlay_page == OB_PAGE_SCALE_LO) {
        if (h->fallback_note)
            snprintf(m->subtitle, sizeof m->subtitle, "%s", h->fallback_note);
        else
            snprintf(m->subtitle, sizeof m->subtitle, "Only this Scale Mode's options. Changes live-preview.");
    }
    else if (h->overlay_page == OB_PAGE_MAIN)
        snprintf(m->subtitle, sizeof m->subtitle, h->esc_toggles ? "[Esc]/[`] overlay   [F12] stats   [F9] keyboard" : "[`] overlay   [F12] stats   [F9] keyboard");
    for (i = 0; i < n; i++) {
        const ob_item *it = &items[i];
        mdrt_menu_item *add;
        if (it->kind == OB_ITEM_SEP) continue;   /* dividers are for the menu bar */
        if (it->id == OB_ID_MODE_MENU_HI || it->id == OB_ID_MODE_MENU_LO || it->id == OB_ID_MODE_MENU_MOVIE) {
            const ob_look *lk = it->id == OB_ID_MODE_MENU_HI ? &h->hires : it->id == OB_ID_MODE_MENU_MOVIE ? &h->movie : &h->lores;
            int nc = 0;
            const char *const *choices = ob_mode_choice_list(&nc);
            /* The bar opens a submenu. The overlay flips the value on this row. */
            mdrt_menu_add_choice(m, OB_ID_SCALE_MODE, "Scale Mode", choices, nc,
                                 ob_mode_choice_index(lk->mode));
            continue;
        }
        if (it->kind == MDRT_ITEM_CHOICE) {
            static const char *const unused[] = { "not in use" };
            if (it->value < 0)
                add = mdrt_menu_add_choice(m, it->id, it->label, unused, 1, 0);
            else
                add = mdrt_menu_add_choice(m, it->id, it->label, it->choices, it->nchoices, it->value);
        }
        else if (it->kind == MDRT_ITEM_NUMBER) {
            int lo, step;
            const char *unit;
            if (ob_online_number_range(it->id, &lo, &step, &unit))
                add = mdrt_menu_add_number(m, it->id, it->label, it->value, lo, it->nchoices, step, unit);
            else
                add = mdrt_menu_add_number(m, it->id, it->label, it->value, 0, it->nchoices ? it->nchoices : 100, 5, "%");
        }
        else if (it->kind == MDRT_ITEM_FIELD) {
            static const char name_chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_.'!?";
            static const char addr_chars[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.:-[]";
            add = it->id == OB_ID_NET_PORT ? mdrt_menu_add_field(m, it->id, it->label, it->detail, 5, "0123456789")
                : it->id == OB_ID_NET_ADDR ? mdrt_menu_add_field(m, it->id, it->label, it->detail, 60, addr_chars)
                : mdrt_menu_add_field(m, it->id, it->label, it->detail, OB_NET_NAME, name_chars);
            continue;
        }
        else
            add = mdrt_menu_add(m, it->id, it->kind, it->label);
        if (add && add - m->items >= 0 && add - m->items < OB_ITEMS_MAX) overlay_dim[add - m->items] = (unsigned char)(it->dim != 0);
        if (add && it->kind == MDRT_ITEM_ACTION) add->value = it->value;
        if (it->id == OB_ID_MISTER_DIR || it->id == OB_ID_MISTER_FILE)
            snprintf(h->mister_row[i], sizeof h->mister_row[i], "%s", it->detail);
        else if (add && it->detail[0]) {
            size_t dn = strlen(it->detail);
            if (dn >= sizeof add->detail) dn = sizeof add->detail - 1;
            memcpy(add->detail, it->detail, dn);
            add->detail[dn] = 0;
        }
    }
    if (sel >= 0 && sel < m->count) m->sel = sel;
    else mdrt_menu_select(m, m->count ? m->items[0].id : 0);
    if (same && top > 0 && top < m->count) m->top = top;   /* (the drawing still scrolls to keep the selection in view) */
}

void ob_overlay_open(ob_host *h)
{
    h->overlay_open = 1;
    h->overlay_page = OB_PAGE_MAIN;
    h->overlay.top = 0;
    ob_overlay_build(h);
}

void ob_overlay_close(ob_host *h)
{
    h->overlay_open = 0;
}

static int parent_page(const ob_host *h, int page)
{
    if (page == OB_PAGE_MISTER)
        return h->video_class == OB_CLASS_HIRES ? OB_PAGE_SCALE_HI : h->video_class == OB_CLASS_MOVIE ? OB_PAGE_SCALE_MOVIE : OB_PAGE_SCALE_LO;
    if (page == OB_PAGE_MODE_MOVIE || page == OB_PAGE_OPTS_MOVIE) return OB_PAGE_SCALE_MOVIE;
    if (page == OB_PAGE_SCALE_MOVIE) return OB_PAGE_MAIN;
    if (page == OB_PAGE_MODE_LO || page == OB_PAGE_OPTS_LO) return OB_PAGE_SCALE_LO;
    if (page == OB_PAGE_MODE_HI || page == OB_PAGE_OPTS_HI) return OB_PAGE_SCALE_HI;
    if (page == OB_PAGE_SCALE_HI || page == OB_PAGE_SCALE_LO) return OB_PAGE_MAIN;
    if (page == OB_PAGE_SEASON_TEAMS) return OB_PAGE_SEASON;
    return OB_PAGE_MAIN;
}

/* Back inside a MiSTer folder returns to the folder above it. */
static int mister_up(ob_host *h)
{
    char *slash;
    if (h->overlay_page != OB_PAGE_MISTER) return 0;
    slash = strrchr(h->mister_dir, '/');
    if (!slash) return 0;
    *slash = 0;
    return 1;
}

static void go_page(ob_host *h, int page)
{
    h->overlay_page = page;
    h->overlay.sel = h->overlay.top = 0;
    ob_overlay_build(h);
}

/* Back on a Game sub-page: the section above it, with the row of the one left highlighted (1); 0 on the first page */
static int game_up(ob_host *h)
{
    int from;
    if (h->overlay_page != OB_PAGE_GAME || h->game_node <= 0) return 0;
    from = ob_game_up(h);
    go_page(h, OB_PAGE_GAME);
    if (from) mdrt_menu_select(&h->overlay, from - 1);
    return 1;
}

static int pointer_hand[3];
void ob_pointer_hand_set(int who, int on) { if (who >= 0 && who < 3) pointer_hand[who] = on != 0; }
int ob_pointer_hand(int who) { return who >= 0 && who < 3 && pointer_hand[who]; }

int ob_overlay_pointer(ob_host *h, int x, int y, int bw, int bh, int what)
{
    int i;
    if (!h || !h->overlay_open) return 0;
    {   int chip = h->overlay_vec ? ob_vmenu_chip(&h->overlay, x, y, bw, bh) : 0;
        if (chip) {
            ob_pointer_hand_set(0, 1);
            if (what == 1) {
                if (chip == 2) { ob_overlay_close(h); return 0; }
                return ob_overlay_input(h, MDRT_MENU_BACK);
            }
            if (what == 0) return 0;
        }
    }
    i = h->overlay_vec ? ob_vmenu_at(&h->overlay, x, y, bw, bh) : mdrt_menu_at(&h->overlay, x, y, bw, bh);
    ob_pointer_hand_set(0, i >= 0 && i < h->overlay.count && h->overlay.items[i].kind != MDRT_ITEM_TEXT);
    if (what == 0) {
        if (i >= 0 && i != h->overlay.sel) { h->overlay.sel = i; return 1; }
        return 0;
    }
    if (what == 2) return ob_overlay_input(h, MDRT_MENU_BACK);
    if (what == 3) return ob_overlay_input(h, MDRT_MENU_UP);
    if (what == 4) return ob_overlay_input(h, MDRT_MENU_DOWN);
    if (what == 1 && i >= 0) {
        h->overlay.sel = i;
        return ob_overlay_input(h, MDRT_MENU_OK);
    }
    return h->overlay_open;
}

/* the pixel menu's list: rows 3 .. rows - 4 of its cell grid (see mdrt_menu_draw) */
static int pixel_edge(const mdrt_menu *m, int x, int y, int w, int hgt)
{
    int cols = w / MDRT_MENU_CELL_W, rows = hgt / MDRT_MENU_CELL_H, x0, y0, list, top, bottom;
    if (cols < 12 || rows < 8) return 0;
    x0 = (w - cols * MDRT_MENU_CELL_W) / 2;
    y0 = (hgt - rows * MDRT_MENU_CELL_H) / 2;
    if (x < x0) return 0;
    list = rows - 6;
    top = y0 + 3 * MDRT_MENU_CELL_H;
    bottom = top + list * MDRT_MENU_CELL_H;
    if (y >= bottom - MDRT_MENU_CELL_H / 2 && m->top + list < m->count) return 1;
    if (y < top + MDRT_MENU_CELL_H / 2 && y >= top - MDRT_MENU_CELL_H && m->top > 0) return -1;
    return 0;
}

int ob_overlay_autoscroll(ob_host *h, int x, int y, int w, int hgt, unsigned now)
{
    static unsigned last;
    static int was_dir;
    mdrt_menu *m = &h->overlay;
    int dir, i, rows;
    if (!h->overlay_open || m->editing >= 0) { was_dir = 0; return 0; }
    dir = h->overlay_vec ? ob_vmenu_edge(m, x, y, w, hgt) : pixel_edge(m, x, y, w, hgt);
    if (!dir) { was_dir = 0; return 0; }
    if (dir != was_dir) { was_dir = dir; last = now; return 0; }       /* the first step comes after the delay too */
    if (now - last < 80u) return 0;
    last = now;
    rows = m->rows > 0 ? m->rows : 1;
    m->top += dir;
    if (m->top < 0) m->top = 0;
    if (m->top > m->count - rows) m->top = m->count - rows > 0 ? m->count - rows : 0;
    /* the selection follows: the item under the pointer, else the nearest visible one */
    i = h->overlay_vec ? ob_vmenu_at(m, x, y, w, hgt) : mdrt_menu_at(m, x, y, w, hgt);
    if (i < 0) i = dir > 0 ? m->top + rows - 1 : m->top;
    if (i >= m->count) i = m->count - 1;
    while (i > 0 && i < m->count - 1 && m->items[i].kind == MDRT_ITEM_TEXT) i += dir > 0 ? -1 : 1;
    if (i >= 0 && m->items[i].kind != MDRT_ITEM_TEXT) m->sel = i;
    return 1;
}

int ob_overlay_input(ob_host *h, int mdrt_input)
{
    int id;
    if (!h->overlay_open) return 0;
    id = mdrt_menu_input(&h->overlay, mdrt_input);
    if (id == MDRT_MENU_CLOSE) {
        if (h->overlay_page == OB_PAGE_MAIN) ob_overlay_close(h);
        else if (mister_up(h)) ob_overlay_build(h);
        else if (game_up(h)) {}
        else go_page(h, parent_page(h, h->overlay_page));
        return h->overlay_open;
    }
    if (id == MDRT_MENU_NOTHING) return 1;
    if (h->overlay_page == OB_PAGE_GAME && ob_game_open(h, id)) { go_page(h, OB_PAGE_GAME); return 1; }
    switch (id) {
    case OB_ID_RESUME: ob_overlay_close(h); return 0;
    case OB_ID_QUIT: h->request_quit = 1; ob_overlay_close(h); return 0;
    case OB_ID_VIDEO: go_page(h, OB_PAGE_VIDEO); return 1;
    case OB_ID_SCALE_HI: h->video_class = OB_CLASS_HIRES; go_page(h, OB_PAGE_SCALE_HI); return 1;
    case OB_ID_SCALE_LO: h->video_class = OB_CLASS_LORES; go_page(h, OB_PAGE_SCALE_LO); return 1;
    case OB_ID_MODE_MENU_HI: h->video_class = OB_CLASS_HIRES; go_page(h, OB_PAGE_MODE_HI); return 1;
    case OB_ID_MODE_MENU_LO: h->video_class = OB_CLASS_LORES; go_page(h, OB_PAGE_MODE_LO); return 1;
    case OB_ID_OPTS_MENU_HI: h->video_class = OB_CLASS_HIRES; go_page(h, OB_PAGE_OPTS_HI); return 1;
    case OB_ID_OPTS_MENU_LO: h->video_class = OB_CLASS_LORES; go_page(h, OB_PAGE_OPTS_LO); return 1;
    case OB_ID_SCALE_MOVIE: h->video_class = OB_CLASS_MOVIE; go_page(h, OB_PAGE_SCALE_MOVIE); return 1;
    case OB_ID_MODE_MENU_MOVIE: h->video_class = OB_CLASS_MOVIE; go_page(h, OB_PAGE_MODE_MOVIE); return 1;
    case OB_ID_OPTS_MENU_MOVIE: h->video_class = OB_CLASS_MOVIE; go_page(h, OB_PAGE_OPTS_MOVIE); return 1;
    case OB_ID_SOUND: go_page(h, OB_PAGE_SOUND); return 1;
    case OB_ID_INPUT: go_page(h, OB_PAGE_INPUT); return 1;
    case OB_ID_CAPTURE: go_page(h, OB_PAGE_CAPTURE); return 1;
    case OB_ID_ONLINE: go_page(h, OB_PAGE_ONLINE); return 1;
    case OB_ID_KEYS: go_page(h, OB_PAGE_KEYS); return 1;
    case OB_ID_GAME: h->game_node = 0; go_page(h, OB_PAGE_GAME); return 1;
    case OB_ID_SEASON: ob_season_opened(h); go_page(h, OB_PAGE_SEASON); return 1;
    case OB_ID_SEASON_PICK:
        ob_season_apply(h, id, 0);
        go_page(h, OB_PAGE_SEASON_TEAMS);
        return 1;
    case OB_ID_NET_NAME:
    case OB_ID_NET_ADDR:
    case OB_ID_NET_PORT: {
        mdrt_menu_item *it = mdrt_menu_find(&h->overlay, id);
        const char *t = it ? it->detail : "";
        if (id == OB_ID_NET_NAME) snprintf(h->online.name, sizeof h->online.name, "%.*s", OB_NET_NAME, t);
        else if (id == OB_ID_NET_ADDR) snprintf(h->online.addr, sizeof h->online.addr, "%s", t);
        else h->online.port = atoi(t) > 0 && atoi(t) < 65536 ? atoi(t) : OB_NET_PORT_DEFAULT;
        h->online_msg[0] = 0;
        if (h->ini_path[0]) ob_host_save_ini(h);
        ob_overlay_build(h);
        mdrt_menu_select(&h->overlay, id);
        return 1;
    }
    case OB_ID_NET_START:
        h->online_msg[0] = 0;
        if (h->online.role != 0 && !h->online.addr[0])
            snprintf(h->online_msg, sizeof h->online_msg, "Type their address first");
        else if (h->online_ops.start
                 && h->online_ops.start(&h->online, h->online_msg, (int)sizeof h->online_msg) == 0) {
            ob_overlay_close(h);
            return 0;
        }
        ob_overlay_build(h);
        mdrt_menu_select(&h->overlay, OB_ID_NET_START);
        return 1;
    case OB_ID_NET_LEAVE:
        if (h->online_ops.leave) h->online_ops.leave();
        ob_overlay_build(h);
        return 1;
    case OB_ID_BACK:
        if (mister_up(h)) { ob_overlay_build(h); return 1; }
        if (game_up(h)) return 1;
        go_page(h, parent_page(h, h->overlay_page));
        return 1;
    case OB_ID_MISTER_PRESET:
    case OB_ID_MISTER_H:
    case OB_ID_MISTER_V:
    case OB_ID_MISTER_GAMMA:
    case OB_ID_MISTER_MASK: {
        const char *root = "Filters";
        h->mister_kind = id == OB_ID_MISTER_PRESET ? 4 : id == OB_ID_MISTER_V ? 1
            : id == OB_ID_MISTER_GAMMA ? 2 : id == OB_ID_MISTER_MASK ? 3 : 0;
        if (h->mister_kind == 4) root = "Presets";
        else if (h->mister_kind == 2) root = "Gamma";
        else if (h->mister_kind == 3) root = "Shadow_Masks";
        snprintf(h->mister_dir, sizeof h->mister_dir, "%s", root);
        go_page(h, OB_PAGE_MISTER);
        return 1;
    }
    case OB_ID_MISTER_DIR:
    case OB_ID_MISTER_FILE: {
        mdrt_menu_item *it = NULL;
        if (h->overlay.sel >= 0 && h->overlay.sel < h->overlay.count)
            it = &h->overlay.items[h->overlay.sel];
        if (id == OB_ID_MISTER_DIR && h->overlay.sel >= 0 && h->overlay.sel < OB_ITEMS_MAX
            && h->mister_row[h->overlay.sel][0]) {
            snprintf(h->mister_dir, sizeof h->mister_dir, "%s", h->mister_row[h->overlay.sel]);
            ob_overlay_build(h);
            return 1;
        }
        if (id == OB_ID_MISTER_FILE) {
            const char *rel = (h->overlay.sel >= 0 && h->overlay.sel < OB_ITEMS_MAX)
                ? h->mister_row[h->overlay.sel] : "";
            ob_mister_pick(h, h->video_class, it ? it->value : h->mister_kind, rel);
            ob_capture_apply(h, id);
            ob_filemenu_after_change(id);
            ob_overlay_build(h);
            return 1;
        }
        return 1;
    }
    default: {
        int i;
        mdrt_menu_item *it = NULL;
        int value;
        /* Several Scale Mode rows share one id. The highlighted row is the one chosen. */
        if (h->overlay.sel >= 0 && h->overlay.sel < h->overlay.count
            && h->overlay.items[h->overlay.sel].id == id)
            it = &h->overlay.items[h->overlay.sel];
        if (!it) it = mdrt_menu_find(&h->overlay, id);
        value = it ? it->value : 0;
        if (it && it->kind == MDRT_ITEM_CHOICE && id == OB_ID_SCALE_MODE)
            value = ob_mode_choice_value(value);
        for (i = 0; i < h->naddons; i++) {
            if (h->addons[i].id == id && h->addons[i].open) {
                h->addons[i].open(h->addon_ctx);
                ob_overlay_build(h);
                mdrt_menu_select(&h->overlay, id);
                return 1;
            }
        }
        if (id == OB_ID_CONTROLLERS || id == OB_ID_SIDES) {
            /* client opens its pad setup; overlay stays */
            return id;
        }
        ob_host_apply(h, h->video_class, id, value);
        ob_capture_apply(h, id);
        ob_filemenu_after_change(id);
        /* Rebuild so Scale Mode sub-options match the new choice (live preview). */
        ob_overlay_build(h);
        if (id == OB_ID_SCALE_MODE) {
            int idx = ob_mode_choice_index((ob_scale_mode)value);
            for (i = 0; i < h->overlay.count; i++)
                if (h->overlay.items[i].id == id
                    && (h->overlay.items[i].kind == MDRT_ITEM_CHOICE
                        ? h->overlay.items[i].value == idx
                        : h->overlay.items[i].value == value)) {
                    h->overlay.sel = i;
                    break;
                }
        } else if (it)
            mdrt_menu_select(&h->overlay, id);
        return 1;
    }
    }
}

/* The Game page's pictures (ob_game_set_preview): the highlighted row's before and after, one over the other in the panel
 * ob_vmenu keeps at the list's right, each under a small label, scaled to fit (bilinear, aspect kept, left aligned) */
#define PREVIEW_W 280                           /* (the panel's width in 540-line units) */
static void draw_pic(uint32_t *px, int w, int hgt, int pitch, const ob_game_pic *p, float x, float y, float bw, float bh)
{
    float k = bw / p->w < bh / p->h ? bw / p->w : bh / p->h;
    int dw = (int)(p->w * k), dh = (int)(p->h * k), X0 = (int)x, Y0 = (int)y;
    for (int yy = 0; yy < dh; yy++) {
        int Y = Y0 + yy;
        float sy = (yy + 0.5f) / k - 0.5f;
        int y0 = sy < 0 ? 0 : (int)sy, y1 = y0 + 1 < p->h ? y0 + 1 : y0;
        float fy = sy < 0 ? 0 : sy - y0;
        if (Y < 0 || Y >= hgt) continue;
        for (int xx = 0; xx < dw; xx++) {
            int X = X0 + xx;
            float sx = (xx + 0.5f) / k - 0.5f;
            int x0 = sx < 0 ? 0 : (int)sx, x1 = x0 + 1 < p->w ? x0 + 1 : x0;
            float fx = sx < 0 ? 0 : sx - x0;
            uint32_t a = p->px[(size_t)y0 * p->pitch + x0], b = p->px[(size_t)y0 * p->pitch + x1],
                     c = p->px[(size_t)y1 * p->pitch + x0], d = p->px[(size_t)y1 * p->pitch + x1], o = 0xFF000000u;
            if (X < 0 || X >= w) continue;
            for (int sh = 0; sh < 24; sh += 8) {
                float t = ((a >> sh) & 255) * (1 - fx) + ((b >> sh) & 255) * fx, u = ((c >> sh) & 255) * (1 - fx) + ((d >> sh) & 255) * fx;
                o |= (uint32_t)(t * (1 - fy) + u * fy + 0.5f) << sh;
            }
            px[(size_t)Y * pitch + X] = o;
        }
    }
}
static void draw_previews(uint32_t *px, int w, int hgt, int pitch, const ob_game_pic *before, const ob_game_pic *after)
{
    float box[4], s = hgt / 540.0f < 0.5f ? 0.5f : hgt / 540.0f, lab = 18 * s, each;
    ob_vmenu_panel(w, hgt, box);
    if (box[2] < 40 * s || box[3] < 80 * s) return;
    each = (box[3] - 2 * lab - 8 * s) / 2;
    ob_vf_draw(px, w, hgt, pitch, box[0], box[1] + 13 * s, OB_VF_REGULAR, 13 * s, 0xB4B4B8, 255, "Before", 0, 1);
    draw_pic(px, w, hgt, pitch, before, box[0], box[1] + lab, box[2], each);
    ob_vf_draw(px, w, hgt, pitch, box[0], box[1] + lab + each + 8 * s + 13 * s, OB_VF_REGULAR, 13 * s, 0xB4B4B8, 255, "After", 0, 1);
    draw_pic(px, w, hgt, pitch, after, box[0], box[1] + 2 * lab + each + 8 * s, box[2], each);
}

void ob_overlay_draw(ob_host *h, uint32_t *px, int w, int hgt, int pitch)
{
    int y, x;
    if (!h->overlay_open) return;
    if (h->overlay_page == OB_PAGE_GAME) {      /* the highlighted row's description, under the title */
        const mdrt_menu *gm = &h->overlay;
        int id = gm->sel >= 0 && gm->sel < gm->count ? gm->items[gm->sel].id : 0, oi = id - OB_ID_GAME_OPT;
        const char *hp = oi >= 0 && oi < h->game_ops.nopts ? ob_game_help(oi) : ob_game_section_help(id);
        snprintf(h->overlay.subtitle, sizeof h->overlay.subtitle, "%s%s", hp && h->overlay_vec ? "\x01" : "", hp ? hp : "");
    }
    if (h->overlay_vec) {                       /* vector type: straight alpha, the shade is in the buffer itself */
        ob_game_pic before, after;
        int sel_pics = 0, any = 0;
        for (y = 0; y < hgt; y++) memset(px + (size_t)y * pitch, 0, (size_t)w * 4);
        if (h->overlay_page == OB_PAGE_GAME) {  /* (a row with pictures on this page: the list makes room for the panel) */
            const mdrt_menu *gm = &h->overlay;
            for (int i = 0; i < gm->count && !any; i++) any = ob_game_preview(gm->items[i].id - OB_ID_GAME_OPT, &before, &after);
            if (any && gm->sel >= 0 && gm->sel < gm->count) sel_pics = ob_game_preview(gm->items[gm->sel].id - OB_ID_GAME_OPT, &before, &after);
        }
        ob_vmenu_set_panel(any ? PREVIEW_W : 0);
        ob_vmenu_set_dim(overlay_dim, OB_ITEMS_MAX);
        ob_vmenu_draw(&h->overlay, px, w, hgt, pitch, h->overlay_name, h->overlay_platform);
        if (sel_pics) draw_previews(px, w, hgt, pitch, &before, &after);
        ob_vmenu_set_panel(0);
        return;
    }
    /* Caller fills the buffer with 0x00040404. The dim turns that into 0x010101,
     * which stays clear so the filtered picture shows through the text. */
    mdrt_menu_draw(&h->overlay, px, w, hgt, pitch);
    for (y = 0; y < hgt; y++)
        for (x = 0; x < w; x++) {
            uint32_t p = px[y * pitch + x];
            if ((p & 0xFFFFFFu) == 0x010101u) px[y * pitch + x] = 0;
            else px[y * pitch + x] = 0xFF000000u | (p & 0xFFFFFFu);
        }
    {   /* greyed rows: their cells at half brightness (the list: rows 3 .. rows - 4 of the cell grid, as pixel_edge) */
        const mdrt_menu *m = &h->overlay;
        int cols = w / MDRT_MENU_CELL_W, rows = hgt / MDRT_MENU_CELL_H, x0, y0, list, r;
        if (cols >= 12 && rows >= 8) {
            x0 = (w - cols * MDRT_MENU_CELL_W) / 2;
            y0 = (hgt - rows * MDRT_MENU_CELL_H) / 2;
            list = rows - 6;
            for (r = 0; r < list; r++) {
                int i = m->top + r, top = y0 + (3 + r) * MDRT_MENU_CELL_H;
                if (i < 0 || i >= m->count || i >= OB_ITEMS_MAX || !overlay_dim[i]) continue;
                for (y = top; y < top + MDRT_MENU_CELL_H && y < hgt; y++)
                    for (x = x0; x < x0 + cols * MDRT_MENU_CELL_W && x < w; x++) {
                        uint32_t p = px[y * pitch + x];
                        if (p) px[y * pitch + x] = 0xFF000000u | ((p & 0xFEFEFEu) >> 1);
                    }
            }
        }
    }
}

int ob_overlay_editing(const ob_host *h)
{
    return h && h->overlay_open && h->overlay.editing >= 0;
}

int ob_overlay_text(ob_host *h, const char *utf8)
{
    if (!ob_overlay_editing(h) || !utf8) return 0;
    mdrt_menu_type(&h->overlay, utf8);
    return 1;
}

int ob_overlay_toggle_key(ob_host *h, int sdl_scancode)
{
    if (ob_map_key(sdl_scancode) != OB_HOSTKEY_OVERLAY) return 0;
    if (h->overlay_open) ob_overlay_close(h);
    else ob_overlay_open(h);
    return 1;
}

int ob_stats_toggle_key(ob_host *h, int sdl_scancode)
{
    if (ob_map_key(sdl_scancode) != OB_HOSTKEY_STATS) return 0;
    h->stats = !h->stats;
    h->live_preview = 1;
    if (h->ini_path[0]) ob_host_save_ini(h);
    return 1;
}

/* F12 stats, drawn as the 95 PC SDL port draws them: up to three lines right aligned in a dark
 * box (alpha 0xC0) that sits flush with the window's top right corner. */
void ob_stats_draw(const char *const lines[3], uint32_t *px, int pitch, int cap_w, int cap_h,
                   int *box_w, int *box_h)
{
    int i, x, y, bw = 0, bh = 3 * 9 + 1;
    for (i = 0; i < 3; i++) {
        int lw = lines[i] ? (int)strlen(lines[i]) * MDRT_MENU_CELL_W + 3 : 0;
        if (lw > bw) bw = lw;
    }
    if (bw > cap_w) bw = cap_w;
    if (bh > cap_h) bh = cap_h;
    for (y = 0; y < cap_h; y++)
        for (x = 0; x < cap_w; x++) px[y * pitch + x] = (x < bw && y < bh) ? 0xC0000000u : 0;
    for (i = 0; i < 3; i++) {
        if (!lines[i]) continue;
        x = bw - 2 - (int)strlen(lines[i]) * MDRT_MENU_CELL_W;
        mdrt_menu_text(px, bw, bh, pitch, x > 1 ? x : 1, 1 + 9 * i, lines[i], 0xFFFFFF);
    }
    *box_w = bw;
    *box_h = bh;
}

/* where it goes: a whole scale of the window, 2x up to 540 lines then one more each 270 (95's
 * rule), not the game picture's scale, so it stays small */
void ob_stats_place(int win_w, int win_h, int box_w, int box_h, int *x, int *y, int *w, int *h)
{
    int s = win_h / 270 < 2 ? 2 : win_h / 270;
    *w = box_w * s;
    *h = box_h * s;
    *x = win_w - *w;
    *y = 0;
}
