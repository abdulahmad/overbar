/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (c) 2026 abdulahmad
 *
 * Overbar: host harness around retro game ports. One menu model, one scaler,
 * two shells (overlay + native file menus). v1 is the standalone skeleton:
 * dest-rect, defaults, keys, overlay pages, Win32 file-menu stubs.
 */
#ifndef OVERBAR_H
#define OVERBAR_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "mdrt/menu.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- ports, profiles, scale ------------------------------------------- */

typedef enum {
    OB_PORT_GENERIC = 0,
    OB_PORT_GENESIS,    /* 94 Genesis C: one lo-res class, 224-in-240 DAR */
    OB_PORT_SNES,       /* 94 SNES C: lo-res only; no Native 1:1 */
    OB_PORT_PC94,       /* lo-res VGA 320x200 */
    OB_PORT_PC95,       /* hi-res 640x480 + lo-res 320x200 */
    OB_PORT_PC96
} ob_port;

typedef enum {
    OB_PROFILE_DESKTOP = 0,   /* windowed or fullscreen on a computer display */
    OB_PROFILE_HANDHELD       /* KMSDRM / RetroPie / PortMaster: overlay only, 60 Hz */
} ob_profile;

/* How the picture is shown. Handheld never picks desktop OpenGL (L6 / RG35XX). */
typedef enum {
    OB_PRESENT_SDL = 0,       /* SDL_Renderer: KMSDRM, GLES2, or software. No libGL */
    OB_PRESENT_GLES2,         /* EGL/GLES2 shaders (MiSTer / Lottes) */
    OB_PRESENT_GL             /* desktop OpenGL; never on handheld */
} ob_present_backend;

typedef enum {
    OB_CLASS_LORES = 0,
    OB_CLASS_HIRES,
    OB_CLASS_MOVIE,             /* a port's movie (ob_screen picture): its own look when host.movie_own, drawn like lo-res */
    OB_CLASS_COUNT
} ob_class;

typedef enum {
    OB_REFRESH_60 = 0,
    OB_REFRESH_70,
    OB_REFRESH_VRR
} ob_refresh;

typedef enum {
    OB_MODE_SHARP = 0,
    OB_MODE_CRT,
    OB_MODE_MISTER,
    OB_MODE_RETROARCH,
    OB_MODE_SCALE2X,
    OB_MODE_SCALE3X,
    OB_MODE_MMPX2X,
    OB_MODE_MMPX4X,
    OB_MODE_XBR2X,
    OB_MODE_XBR3X,
    OB_MODE_XBR4X,
    OB_MODE_SCALE4X,            /* Scale2x twice (AdvMAME4x) */
    OB_MODE_COUNT
} ob_scale_mode;

typedef enum {
    OB_HEIGHT_FIT = 0,
    OB_HEIGHT_INTEGER,
    OB_HEIGHT_OVERSCAN,
    OB_HEIGHT_AUTO_CROP
} ob_picture_height;

typedef enum {
    OB_CRT_LIGHT = 0,
    OB_CRT_MEDIUM,
    OB_CRT_STRONG,
    OB_CRT_SOFT,
    OB_CRT_SOFT_APERTURE,
    OB_CRT_CUSTOM,
    OB_CRT_COUNT
} ob_crt_look;

/* Integer prescale before the bicubic window fit (see ob_render_plan_get). Lo-res defaults to 3x (2x on a handheld); hi-res to 1x. */
typedef enum {
    OB_SHARP_1X = 0,            /* hi-res only: the native 640x480, no prescale */
    OB_SHARP_2X,
    OB_SHARP_3X,
    OB_SHARP_4X,
    OB_SHARP_5X,
    OB_SHARP_6X,
    OB_SHARP_9X,
    OB_SHARP_COUNT
} ob_sharp_amount;
/* the Sharp steps a class's list leaves out at its start: the game's lo-res has no 1x (hi-res and the movie do) */
static inline int ob_sharp_skip(ob_class cls) { return cls == OB_CLASS_LORES ? 1 : 0; }

enum {
    OB_PAGE_MAIN = 0,
    OB_PAGE_VIDEO,
    OB_PAGE_SOUND,
    OB_PAGE_INPUT,
    OB_PAGE_CAPTURE,
    OB_PAGE_ONLINE,
    OB_PAGE_KEYS,
    OB_PAGE_SCALE_HI,
    OB_PAGE_SCALE_LO,
    OB_PAGE_MODE_HI,
    OB_PAGE_MODE_LO,
    OB_PAGE_OPTS_HI,
    OB_PAGE_OPTS_LO,
    OB_PAGE_MISTER,             /* one directory of the MiSTer tree */
    OB_PAGE_GAME,               /* the client's own game options (ob_game_set_ops) */
    OB_PAGE_SEASON,             /* online season: who has which team, pick a team, sync */
    OB_PAGE_SEASON_TEAMS,       /* a guest picks a team ("Edmonton - Bob") */
    OB_PAGE_SCALE_MOVIE,        /* Scaling (Movie): the movie's own look (host.has_movie) */
    OB_PAGE_MODE_MOVIE,
    OB_PAGE_OPTS_MOVIE,
    OB_PAGE_COUNT
};

/* Shared tree ids. Addons start at OB_ID_ADDON. There is no Picture Native. */
enum {
    OB_ID_RESUME = 1,
    OB_ID_VIDEO,
    OB_ID_SOUND,
    OB_ID_INPUT,
    OB_ID_CAPTURE,
    OB_ID_ONLINE,
    OB_ID_KEYS,
    OB_ID_QUIT,
    OB_ID_BACK,
    OB_ID_REFRESH,
    OB_ID_VSYNC,
    OB_ID_STATS,
    OB_ID_SCALE_MODE,
    OB_ID_VIDEO_CLASS,          /* 95/96: Menus hi-res vs Gameplay lo-res */
    OB_ID_SHARP_AMOUNT,
    OB_ID_CRT_LOOK,
    OB_ID_PICTURE_HEIGHT,
    OB_ID_MONITOR_KHZ,          /* lo-res CRT / MiSTer */
    OB_ID_NTSC_COLORS,          /* CRT TV colors off/on, with any scale mode */
    OB_ID_MISTER_PRESET,
    OB_ID_MISTER_H,
    OB_ID_MISTER_V,
    OB_ID_MISTER_GAMMA,
    OB_ID_MISTER_MASK,
    OB_ID_MISTER_MASK_SCALE,
    OB_ID_MISTER_BRIGHT,
    OB_ID_MISTER_RESET,
    OB_ID_RETROARCH_SHADER,
    OB_ID_BLEND,
    OB_ID_SCALE_HI,
    OB_ID_SCALE_LO,
    OB_ID_FM_CORE,
    OB_ID_FM_CHIP,
    OB_ID_POINTER,
    OB_ID_VOLUME,
    OB_ID_MUTE,
    OB_ID_CONTROLLERS,
    OB_ID_DEVICE,               /* a row of the Input page's device list (nothing to do) */
    OB_ID_CAP_REPLAY,
    OB_ID_CAP_RECORD,
    OB_ID_CAP_SECONDS,
    OB_ID_CAP_GIFSCALE,
    OB_ID_ONLINE_NOTE,
    OB_ID_PRESENT_NOTE,
    OB_ID_MODE_MENU_HI,         /* Scaling: Scale Mode opens this */
    OB_ID_MODE_MENU_LO,
    OB_ID_OPTS_MENU_HI,         /* the selected mode's own knobs */
    OB_ID_OPTS_MENU_LO,
    OB_ID_MISTER_DIR,           /* a folder inside the MiSTer tree */
    OB_ID_MISTER_FILE,          /* a .txt or a preset .ini; value is the kind */
    OB_ID_PIXEL_SIZE,           /* Scale2x, MMPX, xBR: the size (index into ob_pixel_sizes) */
    OB_ID_NET_NAME,             /* Online page: the player's name (a field) */
    OB_ID_NET_ROLE,             /* host, join, both connect */
    OB_ID_NET_ADDR,             /* the host's (or the other's) address (a field) */
    OB_ID_NET_PORT,             /* the UDP port (a field) */
    OB_ID_NET_DELAY,            /* input delay in frames */
    OB_ID_NET_HERE,             /* players at this machine (games for more than two) */
    OB_ID_NET_ALL,              /* players in all (the host's) */
    OB_ID_NET_START,            /* Host game / Connect */
    OB_ID_NET_LEAVE,            /* Leave session */
    OB_ID_GAME,                 /* main page: the Game page */
    OB_ID_SEASON,               /* main page: the Season page (when the client attached one) */
    OB_ID_SEASON_SYNC,          /* a guest: sync this copy with the master */
    OB_ID_SEASON_PICK,          /* a guest: open the team list */
    OB_ID_SEASON_NOTE,          /* a status or error line */
    OB_ID_OSK,                  /* Keys page: F9 on-screen keyboard */
    OB_ID_FRAME_RATE,           /* Video page: how often the game draws (when the client gave choices) */
    OB_ID_SIDES,                /* Input page: Select sides (a port with the screen sets host.sides_menu and shell.sides) */
    OB_ID_MENU_SOUNDS,          /* Main page: the overlay's navigation sounds off / on */
    OB_ID_WIDESCREEN,           /* Scaling page: 4:3 or 16:9 (a port that draws wide pictures sets host.widescreen_ok) */
    OB_ID_GAME_PRESET,          /* Game page: the quick-select row of presets (when the client gave some) */
    OB_ID_SCALE_MOVIE,          /* Main page: Scaling (Movie) (host.has_movie) */
    OB_ID_MODE_MENU_MOVIE,
    OB_ID_OPTS_MENU_MOVIE,
    OB_ID_MOVIE_OWN,            /* Scaling (Movie): the game's scaling or the movie's own */
    OB_ID_SEASON_TEAM = 800,    /* + a team 0..31: claim that team */
    OB_ID_GAME_SECTION = 840,   /* + a section's index: open that Game sub-page (OB_GAME_SECTIONS_MAX) */
    OB_ID_GAME_OPT = 900,       /* + an option's index: one row of the Game page */
    OB_ID_ADDON = 1300          /* (past the Game page's OB_GAME_OPTS_MAX rows: 900 + 384) */
};

/* A horizontal divider between setting groups. Not a PulseMan item kind. */
#define OB_ITEM_SEP 64

/* SDL2 scancodes so a client can pass e.key.keysym.scancode through. */
enum {
    OB_SCANCODE_GRAVE = 53,
    OB_SCANCODE_F9 = 66,
    OB_SCANCODE_F11 = 68,
    OB_SCANCODE_F12 = 69
};

typedef enum {
    OB_HOSTKEY_NONE = 0,
    OB_HOSTKEY_OVERLAY,         /* ` (the tilde key); controller Back too. Esc as well on the console ports (host->esc_toggles) */
    OB_HOSTKEY_STATS,           /* F12 */
    OB_HOSTKEY_OSK              /* F9: on-screen keyboard, by hand */
} ob_hostkey;

#define OB_ADDONS_MAX 16
#define OB_ITEMS_MAX 256         /* one MiSTer folder (the largest is under 70), or the Game page: OB_GAME_OPTS_MAX rows, their dividers and the preset */

typedef struct ob_addon {
    int id;
    const char *label;
    int (*open)(void *ctx);     /* 1 if the client handled it */
    /* a choice row in place of an action (ob_host_add_addon_choice): its choices, the value now and a change (NULL: an action) */
    const char *const *choices;
    int nchoices;
    int (*get)(void *ctx);
    void (*set)(void *ctx, int value);
} ob_addon;

typedef struct ob_look {
    ob_scale_mode mode;
    int sharp;                  /* index into Sharp 1-4X or 3/5/7/11X */
    ob_crt_look crt;
    ob_picture_height height;
    int khz31;                  /* lo-res CRT/MiSTer: 0 = 15 kHz, 1 = 31 kHz */
    int ntsc;                   /* 1: CRT TV colors, on top of any scale mode (see ob_ntsc_color) */
    int mask_scale;             /* 1..4 */
    int bright;                 /* 70..150 step 10 */
    /* CRT custom (95 PC's custom look): scanline gap darkness 0-1, gamma, RGB mask strength
     * 0-0.3, horizontal sharpness (0 bilinear, 1 bicubic). In the ini only. */
    float c_dark, c_gamma, c_mask, c_sharp;
    /* Paths under mister/, kind 0 H, 1 V, 2 gamma, 3 mask, 4 the preset last picked (its
     * filters are copied into 0-3). Empty is none. */
    char mister_path[5][192];
    int blend;                  /* 0 off, 1 dither, 2 soft: the host's Blend, copied into the lo-res and movie looks (ob_blend) */
} ob_look;

/* ---- online play ------------------------------------------------------
 * The Online page is Overbar's; the session is the client's (its netplay, the game it restarts).
 * Roles: 0 host, 1 join, 2 both connect (each types the other's address). */
#define OB_NET_NAME 24
#define OB_NET_PORT_DEFAULT 7000
typedef struct ob_online {
    char name[OB_NET_NAME + 1];
    int role;
    char addr[96];
    int port;
    int delay;                  /* input delay, frames */
    int here, all;              /* players at this machine, and in all (the host's); games for more than two */
} ob_online;

typedef struct ob_online_ops {
    int max_pads;               /* players the game takes (2: no Players rows) */
    int max_delay;              /* the input delay's top (0: 10) */
    int roles;                  /* 2: host and join; 3: also both connect (0: 3) */
    /* start a session from these settings: 0 on the way (the overlay closes), else -1 with msg
     * saying why (it stays on the page) */
    int (*start)(const ob_online *o, char *msg, int msg_size);
    void (*leave)(void);
    /* 1 while a session goes on, else 0; line: what it is doing (ping, delay, rollback) or why the
     * last one ended ("" none) */
    int (*status)(char *line, int line_size);
    /* this machine's LAN address, for the host to share (NULL: not shown) */
    const char *(*lan_address)(char *buf, int size);
} ob_online_ops;

/* ---- game options -------------------------------------------------------
 * The Game page holds options of the client's own game logic (its rules, its feel). What an
 * option does is the client's; Overbar only draws the rows (overlay and menu bar), keeps the
 * choices in the ini (game_<key>=<choice>), and packs the ones marked net for an online session
 * so every machine plays with the host's. */
#define OB_GAME_OPTS_MAX 384     /* (OB_ID_GAME_OPT + index stays under OB_ID_ADDON; a client with more rows loses the last ones: ob_game_set_ops warns) */
typedef struct ob_game_opt {
    const char *key;            /* ini name, letters digits and _ */
    const char *label;          /* NULL: not shown on the page (a row kept for the ini, its value set by the game) */
    const char *const *choices;
    int nchoices;
    int def;                    /* the choice a new install starts with */
    int net;                    /* 1: online, every machine uses the host's choice */
    int group;                  /* a divider before the row when it differs from the row above */
} ob_game_opt;

/* A preset: one choice per Game row, set together from one row on top of the page. values[i] is the
 * choice for option i, or -1 to leave that row as it is (it then plays no part in matching either).
 * The row shows "Custom" whenever the rows match no preset, so changing one row by hand flips it. */
#define OB_GAME_PRESETS_MAX 8
typedef struct ob_game_preset {
    const char *name;
    const signed char *values;  /* one per option, static storage */
} ob_game_preset;

/* one short line a row for the Game page, shown under the title while the row is highlighted (NULL: none; static storage, one per option) */
void ob_game_set_help(const char *const *help);
/* Pictures of what a row changes, shown in a panel beside the Game page's list while the row is highlighted (vector menu only):
 * preview(index, before, after) fills both (ARGB, the alpha ignored; the pixels stay the client's until the next call) and
 * returns 1, or returns 0 for a row without pictures. Asked each time the page is drawn, so keep it cheap (load once, cache).
 * While any row of the shown page has pictures the list narrows to leave the panel room. NULL: no panel */
typedef struct ob_game_pic { const uint32_t *px; int w, h, pitch; } ob_game_pic;
void ob_game_set_preview(int (*preview)(int index, ob_game_pic *before, ob_game_pic *after));
int ob_game_preview(int index, ob_game_pic *before, ob_game_pic *after);   /* 0 when no preview callback or no pictures */
/* rows the game greys out: dimmed(index) returns NULL for a live row, else why it has no effect now (shown as the row's help
 * line in place of its own). A greyed row is still listed with its value, but the value does not change from the page
 * (presets still set it). Asked again each time the page is built, so it follows the other rows. NULL: none greyed */
void ob_game_set_dimmed(const char *(*dimmed)(int index));
int ob_game_dimmed(int index);
/* the Game page's rows in this order (option indexes; static storage; the options it leaves out follow in their own order; NULL:
 * the options' own order), and a heading over each group (names[group]; NULL or a NULL name: a divider alone) */
void ob_game_set_order(const int *order, int n);
void ob_game_set_group_names(const char *const *names, int n);
const char *ob_game_help(int index);
/* Sub-pages (ob_game_set_sections): the Game page becomes a tree. Each option's group is then the index of its section
 * (sections[group]); the first page shows the Preset row, the top sections (parent -1), then any row whose group names no
 * section. A section's page shows its own rows first (a family's switch, such as "All fixes"), then its sections. Each
 * section line says how many of its rows (its sections' too) are on: "5 of 7". A row counts as on when its value is not 0,
 * unless counted(index, value) is given: 1 on, 0 off, -1 not counted (a switch for the rows below it). A section with no
 * row shown (labels NULL) is left out. Back goes to the section above. NULL: one flat page (group = headings, as before). */
#define OB_GAME_SECTIONS_MAX 60  /* (OB_ID_GAME_SECTION + index stays under OB_ID_GAME_OPT) */
typedef struct ob_game_section {
    const char *title;
    int parent;                 /* the section above, -1: on the first page */
    const char *help;           /* the line under the title while the section is highlighted (NULL: none) */
} ob_game_section;
void ob_game_set_sections(const ob_game_section *sections, int n);
void ob_game_set_counted(int (*counted)(int index, int value));
const char *ob_game_section_help(int id);           /* the help of a section row by its item id, else NULL */

typedef struct ob_game_ops {
    const char *title;          /* the page and its main-page row ("Game" when NULL) */
    const ob_game_opt *opts;    /* kept by pointer: static storage */
    int nopts;
    /* a choice changed (the menu, the ini, a session): the client applies it. It may move other
     * rows with ob_game_set (a preset); those get no call of their own. */
    void (*changed)(void *ctx, int index, int value);
    void *ctx;
    const ob_game_preset *presets;   /* optional: a "Preset" row on top of the page (static storage) */
    int npresets;
} ob_game_ops;

#define OB_DEVICES_MAX 12

typedef struct ob_host {
    ob_port port;
    ob_profile profile;
    ob_refresh refresh;
    int vsync;
    int stats;
    ob_look lores, hires;
    ob_look movie;              /* the movie's own look (a port's ob_screen picture), used when movie_own */
    int has_movie;              /* the port plays movies: the main page lists Scaling (Movie) */
    int movie_own;              /* 1: movies use the movie look; 0: the game's (lo-res) look */
    int volume, mute;
    int menu_sounds;                  /* the overlay makes a sound when it moves, goes in and goes back (default on; the Menu sounds setting) */
    int blend;                  /* 0 off, 1 dither, 2 soft (PulseMan): the Video page's Blend, drawn by ob_render_cpu / ob_gl_render */
    int blend_ok;               /* the port offers Blend (set before ob_host_load_ini); 0: no row, always off */
    int pointer;                /* 0 auto, 1 show, 2 hide */
    /* Frame rate (Video page, after Refresh): how often the game itself draws, for games whose camera or animation moves a step
     * per drawn frame. The client gives the choices (ob_frame_rate_choices) and reads frame_rate; no choices: no row. */
    const char *const *frame_choices;
    int nframe_choices;
    int frame_rate;
    int fm_core, fm_chip;
    int replay_secs_index;      /* 0 off, 1 10s, 2 20s, 3 30s, 4 60s */
    int gif_scale;              /* 0 1x, 1 2x, 2 3x */
    int recording;
    int sides_menu;             /* the port has the select-sides screen: the Input page lists it */
    int device_n;               /* the Input page's list of connected devices (ob_host_device_*) */
    char device_kind[OB_DEVICES_MAX][24];
    char device_name[OB_DEVICES_MAX][64];
    int online_ready;           /* the client gave Online hooks (ob_online_set_ops); else "not in this build" */
    int has_sound;
    int has_hires;
    int console_dar;            /* 1: source 224, dest unit 240 */
    int widescreen_ok;          /* the port draws wide pictures (16:9): the Scaling page lists Widescreen */
    int widescreen;             /* the Widescreen setting: 0 4:3, 1 16:9 (the port reads it; frames say their own shape) */
    int overlay_open;
    int esc_toggles;                  /* Esc opens and closes the overlay (the console ports); set by the platform layer. On the others Esc still closes it, never opens it */
    int overlay_vec;                  /* the overlay is drawn in vector type at the window's resolution (the layer sets it from the port's game_name) */
    const char *overlay_name, *overlay_platform;   /* the vector overlay's title and the line under it */
    int overlay_page;
    ob_class video_class;       /* which Scale Mode tree the Video page edits */
    int live_preview;           /* 1: a menu change is already in the host (always on) */
    int wrote_defaults;
    int request_quit;           /* overlay Quit: the client should exit */
    int mister_kind;            /* which MiSTer list the mister page is showing */
    char mister_dir[192];       /* that list's directory, under mister/ */
    char mister_row[OB_ITEMS_MAX][192]; /* path behind each row of the mister page */
    ob_present_backend present; /* SDL_Renderer on handheld; never GL there */
    const char *fallback_note;  /* Scale Mode that cannot run on this present */
    char ini_path[512];
    ob_addon addons[OB_ADDONS_MAX];
    int naddons;
    void *addon_ctx;
    mdrt_menu overlay;
    ob_online online;           /* the Online page's settings (kept in the ini) */
    ob_online_ops online_ops;
    char online_msg[128];       /* why the last Host / Connect did not start */
    ob_game_ops game_ops;       /* the Game page (game_ready: the client gave it) */
    int game_ready;
    int game_value[OB_GAME_OPTS_MAX];
    int game_kept[OB_GAME_OPTS_MAX];    /* this machine's choices while a session uses the host's */
    int game_session;
    int game_node;              /* the Game sub-page shown: its section + 1, 0 the first page */
    int ngame_stash;            /* ini lines read before the client gave its options */
    char game_stash[OB_GAME_OPTS_MAX][2][48];
    struct ob_season *season;   /* the Season page (NULL: hidden; the client's, Overbar does not own it) */
    int season_host;            /* the master machine a guest syncs with */
    const char *(*season_team_name)(void *ud, int team);    /* NULL: "Team N" */
    void *season_name_ud;
    int season_ticks;           /* frames on a Season page (a guest asks the host again every ~2 s) */
    unsigned season_seen;       /* the season's changes last drawn */
    const char *season_disk_hint;   /* (a guest) where the game loads a picked team (NULL: a plain line) */
    char season_note[160];      /* the last Sync / Pick a team line */
} ob_host;

typedef struct ob_item {
    int id;
    int kind;                   /* MDRT_ITEM_* */
    const char *label;
    const char *const *choices;
    int nchoices;
    int value;
    char detail[192];
    char text[96];              /* owned label when it is not a literal */
    int dim;                    /* greyed: shown, its value kept, not changed (ob_game_set_dimmed) */
} ob_item;

/* dest-rect: the pixel shape of a 4:3 screen of dar_h lines (240 for consoles), only src_h drawn. */
typedef struct ob_view_in {
    int src_w, src_h;           /* texture; consoles keep 224 */
    int dar_h;                  /* 240 console, src_h VGA */
    int window_w, window_h;
    ob_picture_height height;
    int line_double;            /* 31 kHz: unit = dar_h * 2 */
    int auto_crop_src_rows;     /* 0: 6 at width 320 (and consoles), 10 otherwise */
    int wide_num, wide_den;     /* a widescreen picture: wide_num / wide_den times as wide as the 4:3 one, its pixels
                                   the same shape (a 400 wide frame of a 320 wide console mode is 5 / 4); 0 = 4:3 */
} ob_view_in;

typedef struct ob_view_out {
    int canvas_x, canvas_y, canvas_w, canvas_h;   /* the picture (same as blit: no border) */
    int blit_x, blit_y, blit_w, blit_h;           /* where the source texture maps */
    int src_w, src_h;                             /* unchanged; no pad in the texture */
} ob_view_out;

/* ---- host ------------------------------------------------------------- */

void ob_host_init(ob_host *h, ob_port port, ob_profile profile);
void ob_host_free(ob_host *h);
int ob_handheld_env(void);                                /* CFW_NAME / PORTMASTER / OVERBAR_HANDHELD / RG35* */
ob_profile ob_profile_from_env(void);                     /* env + SDL_VIDEODRIVER; no SDL_Init needed */
ob_profile ob_profile_detect(const char *sdl_video_driver, int env_handheld);
void ob_defaults_apply(ob_host *h, ob_profile profile);   /* L15 first-launch values */
void ob_host_set_present(ob_host *h, int have_gles2, int have_desktop_gl);
int ob_host_load_ini_beside(ob_host *h, const char *name);   /* name next to the program (the current folder without SDL); 0 missing */
int ob_host_load_ini(ob_host *h, const char *path);       /* 0 missing: apply defaults, save */
int ob_host_save_ini(const ob_host *h);

ob_hostkey ob_map_key(int sdl_scancode);
ob_hostkey ob_map_pad_back(void);                         /* controller Back → overlay */

int ob_has_hires(const ob_host *h);
int ob_snes_has_native(void);                             /* always 0: L12 */
int ob_mode_has_khz(ob_scale_mode m);
int ob_mode_is_pixel(ob_scale_mode m);                    /* Scale2x..xBR: picture height only */
/* The pixel filters are three families on the menu (Scale2x, MMPX, xBR), each with a size.
 * The family's first mode (OB_MODE_SCALE2X, OB_MODE_MMPX2X, OB_MODE_XBR2X), m itself if not one. */
ob_scale_mode ob_mode_family(ob_scale_mode m);
/* the family's sizes: n of them, their labels and modes; 0 if m is not a pixel filter */
int ob_pixel_sizes(ob_scale_mode m, const char *const **labels, const ob_scale_mode **modes);
int ob_mode_has_scanlines(ob_scale_mode m);               /* CRT and MiSTer: they pick Auto Crop */

const char *ob_mode_label(ob_scale_mode m);
int ob_sharp_mul(int index);                          /* 1, 2, 3, 4, 5, 6 or 9 */
int ob_sharp_index(int mul);                          /* nearest step to a multiplier */
const char *const *ob_mode_choice_list(int *n);       /* overlay cycles these in place */
int ob_mode_choice_value(int index);                  /* choice index to ob_scale_mode */
int ob_mode_choice_index(ob_scale_mode m);
/* MiSTer taps as a prescale of the source (factor 3). *dst is owned here.
 * 1 when a frame was written. The caller then scales that image to the aspect rect. */
int ob_mister_prescale(const ob_look *look, const uint32_t *src, int sw, int sh, int spitch,
                       uint32_t **dst, int *dw, int *dh);
/* The CRT looks and the MiSTer filters drawn in software, for hosts with no shaders: the 95 PC
 * shader's maths at the picture's size in window pixels (out_w x out_h, as ob_view places it),
 * so the masks land on whole window pixels. A picture above about 2.1 million pixels is drawn
 * at a whole fraction of it, for the host to scale up. *dst is owned here and stays until the
 * next call. 0 when the look is not one of these (Sharp, the pixel filters). */
int ob_look_render(const ob_look *look, const uint32_t *src, int sw, int sh, int spitch,
                   int out_w, int out_h, uint32_t **dst, int *dw, int *dh);
int ob_look_renders(const ob_look *look);
/* ---- the one rendering path (src/render.c) ----------------------------
 * What a look means for one frame of sw x sh shown at view_w x view_h. The OpenGL shader (gl.h: ob_gl_render, ob_gl_paint) and the software renderer
 * (ob_render_cpu) both draw from it, so every port shows a look the same way. Sharp is an integer prescale with nearest neighbour, then a
 * bicubic resize to the view; the prescale is capped at the whole multiple that fits the view on each axis, so it never shrinks. */
enum { OB_FILTER_NEAREST = 0, OB_FILTER_LINEAR, OB_FILTER_CUBIC };
enum { OB_STYLE_SHARP = 0, OB_STYLE_SOFT, OB_STYLE_GRILLE, OB_STYLE_MISTER, OB_STYLE_CUSTOM };
typedef struct ob_render_plan {
    int style;                  /* OB_STYLE_: Sharp also draws the CRT scanline looks (scan > 0) */
    int pre_x, pre_y;           /* integer prescale on each axis */
    int filter;                 /* OB_FILTER_ for Sharp */
    float scan, gain, center;   /* scanlines: sigma in source lines (0 none), the gain keeping the brightness, the beam's centre in a line */
    int period;                 /* 2 for 31 kHz (every line twice) */
} ob_render_plan;
void ob_render_plan_get(const ob_look *look, ob_class cls, int sw, int sh, int view_w, int view_h, ob_render_plan *p);
int ob_render_prescale(int want, int src, int view);    /* min(want, view / src), at least 1 */
void ob_render_scan_rows(float sigma, int rows, float *center, float *gain);
void ob_render_weights(int filter, float f, float w[4]); /* the four taps i-1..i+2 at f (0..1) past tap i */
void ob_render_set_filter(const char *name);            /* "nearest", "linear", else cubic (the default); a port's *_FILTER setting */
int ob_render_filter(void);
/* The software renderer: any look (Sharp included) at out_w x out_h, from the same plan as the shader. Above about 2.1 million pixels it
 * draws at a whole fraction of the size, for the host to scale up. *dst is owned here and stays until the next call. 0 on bad input. */
/* Blend, before any look: dither mixes a pixel between two of another colour (with its own colour again two along) with them, as a
 * TV's blur did to the 1-pixel checks and stripes consoles used for more colours and see-through; soft mixes every pixel a quarter with
 * each neighbour across. From PulseMan's mdrt_look_blend. The result is the source again when mode is 0, else a buffer of its own
 * (pitch w) that the next call reuses. */
const uint32_t *ob_blend(int mode, const uint32_t *src, int w, int h, int pitch);
/* Scale2x, MMPX and xBR (src/pixel.c): the picture enlarged by the mode's filter, in a buffer of its own that the next call reuses; w, h and
 * pitch become the new picture's. Any other mode: src itself. The renderers call it (after Blend), so a port only passes the look. */
const uint32_t *ob_pixel_filter(ob_scale_mode mode, const uint32_t *src, int *w, int *h, int *pitch);
int ob_render_cpu(const ob_look *look, ob_class cls, const uint32_t *src, int sw, int sh, int spitch,
                  int out_w, int out_h, uint32_t **dst, int *dw, int *dh);

/* NTSC CRT TV colors (ob_look.ntsc, combines with every scale mode): the raw RGB of a console's palette mapped the way a TV showed it
 * (display gamma 2.4, SMPTE-C phosphors) to what an sRGB monitor needs to show the same. */
uint32_t ob_ntsc_color(uint32_t xrgb);
void ob_ntsc_apply(uint32_t *dst, const uint32_t *src, int w, int h, int spitch);   /* dst is w x h, packed */
             /* 1 for the looks ob_look_render draws */
const char *ob_refresh_label(ob_refresh r);
/* The Video page's Frame rate row: the client's choices (static storage) and the one a new install starts with */
void ob_frame_rate_choices(ob_host *h, const char *const *choices, int n, int def);
const char *ob_height_label(ob_picture_height h);

/* Shared tree. Overlay and the file-menu stub both call these. */
int ob_main_items(const ob_host *h, ob_item *out, int cap);
int ob_video_items(const ob_host *h, ob_class cls, ob_item *out, int cap);
int ob_page_items(const ob_host *h, int page, ob_item *out, int cap);
/* The devices the Input page lists (keyboard, mouse, each controller). The platform layer fills them in; a port without it can too.
 * clear, then add each: kind is the row's label ("Controller 1"), name what it is called. 1 when the list changed since the last clear. */
void ob_host_devices_clear(ob_host *h);
int ob_host_device_add(ob_host *h, const char *kind, const char *name);
/* One directory of the MiSTer tree (folders, then files). at_root adds None for gamma and mask. */
int ob_mister_entries(const char *dir_rel, int kind, int at_root, const char *selected,
                     ob_item *out, int cap);
void ob_mister_pick(ob_host *h, ob_class cls, int kind, const char *rel);
void ob_mister_defaults(ob_look *look);                   /* the 95 PC defaults (GS 060, SLA 030/070, gamma 1.13) */
int ob_mister_read_preset(const char *rel, ob_look *look); /* a Presets/....ini onto the look; 0 unreadable */
int ob_mister_preset_matches(const ob_look *look, const char *rel);
/* Menu rows mark the current choice with OB_MARK (the font's check) in front, others with two
 * spaces. ob_mark_strip gives the bare name (the Win32 bar checks with MF_CHECKED instead). */
#define OB_MARK "\x82"
const char *ob_mark_strip(const char *label);
const char *ob_mister_selected(const ob_host *h, ob_class cls, int kind);
int ob_items_contain(const ob_item *items, int n, int id);
int ob_items_contain_label(const ob_item *items, int n, const char *label);

/* Apply a choice / action. Overlay does this on every change (live preview). */
/* the look a class's settings live in: hi-res, lo-res or the movie's (drawn only when host.movie_own) */
ob_look *ob_host_look(ob_host *h, ob_class cls);
const ob_look *ob_host_look_c(const ob_host *h, ob_class cls);
int ob_host_apply(ob_host *h, ob_class cls, int id, int value);

/* The client paints and pauses. Overbar does not link SDL or the game host.
 * A NULL hook is a no-op, which is how the library test runs. */
typedef struct ob_shell {
    void (*picture)(const ob_host *h);
    void (*capture)(const ob_host *h, int id);
    void (*hold)(int paused);
    void (*redraw)(void);
    void (*draw_now)(void);
    int (*vsync)(int v);          /* -1 reads the running window */
    int (*stats)(int v);
    void (*quit)(void);
    void (*sides)(void);         /* Input > Select sides: opens the screen (ob_pads_sides_open) */
    void (*controllers)(void);   /* the bar's Input > Controllers: the client's own pad setup (NULL: the overlay's Input page) */
} ob_shell;

void ob_shell_set(const ob_shell *hooks);                 /* NULL clears */
void ob_picture_apply(const ob_host *h);                  /* calls shell.picture */
void ob_capture_apply(const ob_host *h, int id);          /* calls shell.capture */

int ob_host_add_addon(ob_host *h, int id, const char *label, int (*open)(void *ctx));
/* a choice row among the add-ons on the Game page (choices: static storage); set is called when the player changes it */
int ob_host_add_addon_choice(ob_host *h, int id, const char *label, const char *const *choices, int nchoices,
                             int (*get)(void *ctx), void (*set)(void *ctx, int value));
int ob_addon_apply(ob_host *h, int id, int value);   /* an add-on choice changed: 1 if it was one */

/* ---- scaler ----------------------------------------------------------- */

void ob_view(const ob_view_in *in, ob_view_out *out);
/* PAR of one source pixel: (blit_w/src_w) / (blit_h/src_h), as a reduced fraction. */
void ob_view_par(const ob_view_out *v, int *num, int *den);
/* Fill a view_in from the host for a console (dar_h=240) or VGA (dar_h=src_h) frame. */
void ob_view_from_host(const ob_host *h, ob_class cls, int src_w, int src_h,
                       int window_w, int window_h, ob_view_in *in);

/* ---- present (KMSDRM / SDL_Renderer; no desktop GL required) ---------- */

ob_present_backend ob_present_pick(ob_profile profile, int have_gles2, int have_desktop_gl);
int ob_look_supported(ob_scale_mode mode, ob_present_backend backend);
const char *ob_look_fallback_note(ob_scale_mode mode, ob_present_backend backend); /* NULL if ok */
void ob_present_apply_hints(ob_profile profile);          /* env for GLES2 renderer; no-op on desktop */
/* Nearest-neighbour blit of src into view->blit_* of dst (tests + SDL_Renderer upload). */
void ob_present_soft(const uint32_t *src, int src_w, int src_h,
                     uint32_t *dst, int dst_w, int dst_h, int dst_pitch,
                     const ob_view_out *view);

#ifdef OVERBAR_SDL
typedef struct ob_present_sdl {
    void *window;               /* SDL_Window * */
    void *renderer;             /* SDL_Renderer * */
    void *texture;              /* SDL_Texture * */
    int tex_w, tex_h;
} ob_present_sdl;
int ob_present_sdl_open(ob_present_sdl *p, const char *title, ob_host *h, int src_w, int src_h);
void ob_present_sdl_frame(ob_present_sdl *p, ob_host *h, const uint32_t *px, int src_w, int src_h);
void ob_present_sdl_close(ob_present_sdl *p);
#endif

/* ---- overlay ---------------------------------------------------------- */

void ob_overlay_open(ob_host *h);
void ob_overlay_close(ob_host *h);
void ob_overlay_build(ob_host *h);                        /* rebuild current page from the host */
/* F12 stats as 95 PC draws them: lines right aligned in a dark box (ARGB, alpha 0xC0) drawn
 * into px (cap_w x cap_h, pitch pixels a row); the box's size comes back. ob_stats_place puts it
 * flush with the window's top right at a whole scale of the window (2x, more above 540 lines). */
void ob_stats_draw(const char *const lines[3], uint32_t *px, int pitch, int cap_w, int cap_h,
                   int *box_w, int *box_h);
void ob_stats_place(int win_w, int win_h, int box_w, int box_h, int *x, int *y, int *w, int *h);
int ob_overlay_input(ob_host *h, int mdrt_input);         /* applies + live-previews; 1 still open */
/* The click pointer: the overlay (who 0) and the box (who 1) say when the mouse is over something that can be clicked, and
 * the platform layer shows a hand there instead of the arrow. */
void ob_pointer_hand_set(int who, int on);
int ob_pointer_hand(int who);
/* A mouse over the overlay buffer. what: 0 move, 1 left click, 2 right click, 3 wheel up, 4 wheel down. */
int ob_overlay_pointer(ob_host *h, int x, int y, int w, int hgt, int what);
/* the mouse at (x, y) of the overlay buffer (w x hgt) rests at the list's bottom or top edge: scroll the list one item per 80 ms (now: a millisecond clock). 1 when it moved */
int ob_overlay_autoscroll(ob_host *h, int x, int y, int w, int hgt, unsigned now);
void ob_overlay_draw(ob_host *h, uint32_t *px, int w, int hgt, int pitch);
/* the black laid over the picture behind the overlay: 153 of 255 leaves it 40% bright */
#define OB_OVERLAY_DIM 153
int ob_overlay_toggle_key(ob_host *h, int sdl_scancode);  /* `; 1 if handled */
/* A field (Name, Address, Port) takes typed text while it is being edited: the client turns on
 * SDL_StartTextInput while ob_overlay_editing says so and passes SDL_TEXTINPUT's text here, and
 * Backspace as MDRT_MENU_LEFT. 1 when the text was used. */
int ob_overlay_editing(const ob_host *h);
int ob_overlay_text(ob_host *h, const char *utf8);
/* Online hooks (NULL clears: the page says "not in this build"). Opens the overlay on the Online
 * page when page is set (the bar's Online Play item). */
void ob_online_set_ops(ob_host *h, const ob_online_ops *ops);
void ob_online_open(ob_host *h);

/* The Game page. Call ob_game_set_ops before or after ob_host_load_ini (choices read earlier are
 * kept and applied here); every option's changed hook runs once with its value. */
void ob_game_set_ops(ob_host *h, const ob_game_ops *ops);
int ob_game_get(const ob_host *h, int index);
/* set a row without a changed call (a preset moving the rows it covers); saved in the ini */
void ob_game_set(ob_host *h, int index, int value);
int ob_game_apply(ob_host *h, int id, int value);      /* a Game page row picked: 1 if it was one */
int ob_game_items(const ob_host *h, ob_item *out, int cap);
const char *ob_game_page_title(const ob_host *h);   /* the Game page's title: "Game", or "Game > Fixes > NOSE4Web" on a sub-page */
int ob_game_open(ob_host *h, int id);               /* a section row picked: its page is now the one shown (1), else 0 */
int ob_game_up(ob_host *h);                         /* Back on a sub-page: the section it is in, its row returned + 1 (OB_ID_GAME_SECTION + s + 1); 0 on the first page */
const char *ob_game_title(const ob_host *h);
void ob_game_write_ini(const ob_host *h, FILE *f);
int ob_game_read_ini(ob_host *h, const char *key, const char *value);   /* 1 if it was a game_ key */
/* Online: the net options as text ("key=choice" lines, the host's), the size written (0: none or
 * no room). A session applies the host's choices (changed runs for each that differs) and does
 * not save them; ending it brings back this machine's own. */
size_t ob_game_pack(const ob_host *h, char *buf, size_t size);
int ob_game_session_begin(ob_host *h, const void *data, size_t size);
void ob_game_session_end(ob_host *h);

/* The Season page (overlay and the menu bar). For any game with a master copy and per-player
 * copies. The client owns the ob_season (its game hooks) and attaches it here so Overbar can draw
 * who has which team ("Edmonton - Bob"), Pick a team and Sync. No file name is shown or typed:
 * copies go through the room. host_machine is who a guest syncs with (0 when the room's host holds
 * the master). dir is unused (kept for older clients). */
void ob_season_set(ob_host *h, struct ob_season *s, int host_machine, const char *dir);
/* (give_as_disk) the line a guest sees for a picked team, in the game's words ("In the game: Season,
 * Import Master League; the disk is in drive A:"); NULL: a plain line */
void ob_season_set_hint(ob_host *h, const char *disk_hint);
void ob_season_set_names(ob_host *h, const char *(*team_name)(void *ud, int team), void *ud);
void ob_season_open(ob_host *h);                    /* the overlay, on the Season page (the bar's Season) */
void ob_season_opened(ob_host *h);                  /* the page was opened: a guest asks the host for its league */
void ob_season_tick(ob_host *h);                    /* each frame: redraw a Season page when the host's answer comes */
int ob_season_ready(const ob_host *h);
int ob_season_apply(ob_host *h, int id, int value); /* 1 if it was a Season row */
int ob_season_items(const ob_host *h, ob_item *out, int cap);
int ob_season_team_items(const ob_host *h, ob_item *out, int cap);

/* the Online page's numbers: their bottom, step and unit (1 for those ids) */
int ob_online_number_range(int id, int *lo, int *step, const char **unit);
int ob_stats_toggle_key(ob_host *h, int sdl_scancode);    /* F12; 1 if handled */

/* ---- file-menu shell (Win32 CreateMenu; other OS bars later) */

/* A Win32 message, copied by the client out of its own window event.
 * Overbar does not include SDL. */
typedef struct ob_wm {
    unsigned msg;
    uintptr_t wparam;
} ob_wm;

int ob_filemenu_wanted(int windowed, int fullscreen, int handheld);
int ob_filemenu_items(const ob_host *h, ob_item *out, int cap);
void ob_filemenu_init(void *native_window);               /* Win32: HWND. Ignored elsewhere. */
void ob_filemenu_sync(const ob_host *h);
void ob_filemenu_after_change(int id);                    /* bar checkmarks track the overlay, and the reverse */
void ob_filemenu_show(int on);
void ob_filemenu_event(const ob_wm *wm);
int ob_filemenu_client_size(int *w, int *h);              /* 0 if unknown (non-Win32) */

#ifdef __cplusplus
}
#endif

#include "overbar/net.h"   /* online play's lockstep core */

#endif
