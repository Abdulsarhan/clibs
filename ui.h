/*  ui.h  –  immediate-mode UI with automatic two-pass layout
 *
 *  USAGE
 *  -----
 *  #define UI_IMPLEMENTATION in exactly one .c / .cpp file before including.
 *
 *  LAYOUT MODEL (CSS flexbox-inspired)
 *  ------------------------------------
 *  Every widget lives in a flat arena (ui_widget_pool).  Nodes form a tree via
 *  parent / first_child / next_sibling links.
 *
 *  Pass 1 – bottom-up BFS (sizing)
 *      Fixed nodes   → computed size = the value you gave (pixels).
 *      Percent nodes → computed size = parent's computed size × fraction.
 *                      Resolved in pass 2 once the parent size is known,
 *                      exactly like GROW (contributes 0 to FIT parents).
 *      Grow  nodes   → computed size = parent's available space distributed
 *                      proportionally by weight among all GROW siblings.
 *      Children that are FIXED contribute their size to the parent's minimum
 *      footprint; children that are GROW/PERCENT do not (the parent must
 *      itself be fixed or have an ancestor that anchors it).
 *
 *  Pass 2 – top-down BFS (positioning)
 *      Resolves GROW and PERCENT sizes now that parent rects are known, then
 *      places every child according to direction / gap / align_main /
 *      align_cross.
 *
 *  FLOATING CHILDREN
 *  -----------------
 *  A parent node with the UI_WIDGET_FLOAT_CHILDREN flag set causes ALL of its
 *  direct children to be positioned absolutely rather than flowed.
 *  Each child is placed at (float_x, float_y) relative to the parent's inner
 *  top-left corner (i.e. after padding is applied), where 0.0 maps to the
 *  start edge and 1.0 maps to the end edge on each axis.
 *
 *  Rules:
 *    - Floating children must have FIXED sizes on both axes; their size_x /
 *      size_y kinds are ignored and their computed_width / computed_height come
 *      solely from size_x.value / size_y.value.
 *    - Floating children do NOT contribute to a FIT parent's size.  The parent
 *      must therefore be FIXED, GROW, or PERCENT to have a meaningful size.
 *    - The flag is all-or-nothing: every direct child of the parent floats.
 *    - A floating child's own subtree is laid out normally.
 *    - Interaction (ui_comm) works as normal since it uses the resolved rect.
 *
 *  TEXT MEASUREMENT CACHE
 *  ----------------------
 *  ui_measure_text() can be expensive (font atlas lookups, kerning, etc.).
 *  Measurements are cached in a fixed-size open-addressing hash table keyed
 *  on an FNV-1a hash of (string bytes || font_size bits || spacing bits).
 *  The cache is allocated inside ui_ctx and lives for the process lifetime –
 *  no dynamic allocation.  Call ui_clear_text_cache() to flush it manually
 *  (e.g. after a font change).  ui_text_cache_stats() returns hit/miss counts
 *  for profiling.
 *
 *  EXTERNAL DEPENDENCY
 *  -------------------
 *  float ui_measure_text(ui_string text, ui_font_config config, void *userdata);
 *  You must provide this.  It returns the *width* of the rendered text.
 *  `userdata` is whatever you stored in ui_font_config.userdata.
 */

#ifndef UI_H
#define UI_H

#include <limits.h>
/* ── basic types ──────────────────────────────────────────────────────────── */

/* 8-bit type */
/* according to the c standard, char is guarunteed to be 1 byte. */
#if UCHAR_MAX == 0xFF
typedef unsigned char ui_u8;
typedef signed char ui_i8;
#else
#error "No 8-bit type available on this platform."
#endif /* 8-bit type */

/* 16-bit type */
/* according to the c standard, short is guarunteed to be at least 2 bytes, since it has to be at least bigger than a char. */
#if USHRT_MAX == 0xFFFF
typedef unsigned short ui_u16;
typedef signed short ui_i16;
#elif UINT_MAX == 0xFFFF
typedef unsigned int uint16_t;
typedef signed int int16_t;
#else
#error "No 16-bit type available on this platform."
#endif /* 16-bit types */

/* 32-bit type */
#if UINT_MAX == 0xFFFFFFFFUL
typedef unsigned int ui_u32;
typedef signed int ui_i32;
#elif ULONG_MAX == 0xFFFFFFFFUL
typedef unsigned long uint32_t;
typedef signed long int32_t;
#else
#error "No 32-bit type available on this platform."
#endif /* 32 bit types */

#if ULONG_MAX == 0xFFFFFFFFFFFFFFFFUL
typedef unsigned long uint64_t;
typedef signed long int64_t;
#elif defined(ULLONG_MAX) && ULLONG_MAX == 0xFFFFFFFFFFFFFFFFULL
typedef unsigned long long ui_u64;
typedef signed long long ui_i64;
#else
#error "No 64-bit type available on this platform."
#endif

typedef ui_u8 ui_bool;

#define ui_false 0
#define ui_true 1

typedef struct {
    float x, y;
} ui_vec2;

typedef struct {
    float r, g, b, a;
} ui_color;

typedef struct {
    float x, y, width, height;
} ui_rect;

typedef struct {
    const char *data;
    int length;
} ui_string;

/* Convenience: wrap a string literal or null-terminated pointer.
   Use UI_STRING("hello") for literals; for runtime strings supply .data/.length directly. */
#define UI_STRING(s)              \
    (ui_string) {                 \
        (s), (int)(sizeof(s) - 1) \
    }

/* ── colour palette ───────────────────────────────────────────────────────── */

#define UI_WHITE (ui_color){1, 1, 1, 1}
#define UI_GREY (ui_color){0.2f, 0.2f, 0.2f, 1}
#define UI_LIGHTGREY (ui_color){0.8f, 0.8f, 0.8f, 1}
#define UI_YELLOW (ui_color){1, 1, 0, 1}
#define UI_GOLD (ui_color){1, 203 / 255.0f, 0, 1}
#define UI_ORANGE (ui_color){1, 161 / 255.0f, 0, 1}
#define UI_PINK (ui_color){1, 109 / 255.0f, 194 / 255.0f, 1}
#define UI_RED (ui_color){230 / 255.0f, 41 / 255.0f, 55 / 255.0f, 1}
#define UI_MAROON (ui_color){190 / 255.0f, 33 / 255.0f, 55 / 255.0f, 1}
#define UI_GREEN (ui_color){0, 228 / 255.0f, 48 / 255.0f, 1}
#define UI_LIME (ui_color){0, 158 / 255.0f, 47 / 255.0f, 1}
#define UI_DARKGREEN (ui_color){0, 117 / 255.0f, 44 / 255.0f, 1}
#define UI_SKYBLUE (ui_color){102 / 255.0f, 191 / 255.0f, 1, 1}
#define UI_BLUE (ui_color){0, 121 / 255.0f, 241 / 255.0f, 1}
#define UI_DARKBLUE (ui_color){0, 82 / 255.0f, 172 / 255.0f, 1}
#define UI_PURPLE (ui_color){200 / 255.0f, 122 / 255.0f, 1, 1}
#define UI_VIOLET (ui_color){135 / 255.0f, 60 / 255.0f, 190 / 255.0f, 1}
#define UI_DARKPURPLE (ui_color){112 / 255.0f, 31 / 255.0f, 126 / 255.0f, 1}
#define UI_BEIGE (ui_color){211 / 255.0f, 176 / 255.0f, 131 / 255.0f, 1}
#define UI_BROWN (ui_color){127 / 255.0f, 106 / 255.0f, 79 / 255.0f, 1}
#define UI_DARKBROWN (ui_color){76 / 255.0f, 63 / 255.0f, 47 / 255.0f, 1}
#define UI_BLACK (ui_color){0, 0, 0, 1}
#define UI_BLANK (ui_color){0, 0, 0, 0}
#define UI_MAGENTA (ui_color){1, 0, 1, 1}
#define UI_RAYWHITE (ui_color){0.96f, 0.96f, 0.96f, 1}

/* ── sizing ───────────────────────────────────────────────────────────────── */

typedef enum {
    UI_SIZE_FIXED,   /* value = pixel size                                   */
    UI_SIZE_GROW,    /* value = weight relative to siblings that also GROW   */
    UI_SIZE_FIT,     /* value ignored – shrink-wrap around children          */
    UI_SIZE_PERCENT, /* value = fraction of parent's size on this axis [0,1] */
} ui_size_kind;

typedef struct {
    ui_size_kind kind;
    float value; /* pixels (FIXED), weight (GROW), 0 (FIT),
                    or fraction [0,1] (PERCENT)                     */
} ui_size;

#define UI_FIXED(px)               \
    (ui_size) {                    \
        UI_SIZE_FIXED, (float)(px) \
    } /* absolute pixel size */
#define UI_GROW(weight)               \
    (ui_size) {                       \
        UI_SIZE_GROW, (float)(weight) \
    }
#define UI_FIT() (ui_size){UI_SIZE_FIT, 0}
#define UI_PERCENT(frac)               \
    (ui_size) {                        \
        UI_SIZE_PERCENT, (float)(frac) \
    } /* 0.0 - 1.0 */

/* ── direction / alignment ────────────────────────────────────────────────── */

typedef enum {
    UI_DIR_HORIZONTAL,
    UI_DIR_VERTICAL,
} ui_direction;

/* alignment along the main axis (direction of child stacking) */
typedef enum {
    UI_MAIN_START,         /* pack children at the start                    */
    UI_MAIN_CENTER,        /* centre the packed group                       */
    UI_MAIN_END,           /* pack children at the end                      */
    UI_MAIN_SPACE_BETWEEN, /* first at start, last at end, rest distributed */
    UI_MAIN_SPACE_AROUND,  /* equal space around each child                 */
    UI_MAIN_SPACE_EVENLY,  /* equal space between all slots                 */
} ui_main_align;

/* alignment along the cross axis (perpendicular to stacking) */
typedef enum {
    UI_CROSS_START,
    UI_CROSS_CENTER,
    UI_CROSS_END,
} ui_cross_align;

/* ── widget content flags / data ─────────────────────────────────────────── */

typedef ui_u32 ui_widget_flags;
enum {
    UI_WIDGET_DRAW_TEXT         = (1 << 0),
    UI_WIDGET_DRAW_IMAGE        = (1 << 1),
    UI_WIDGET_DRAW_COLORED_RECT = (1 << 2),
    UI_WIDGET_DRAW_BORDER       = (1 << 3),
    UI_WIDGET_DRAW_BACKGROUND   = (1 << 4),
    UI_WIDGET_CLICKABLE         = (1 << 5),
    UI_WIDGET_CLIP_CHILDREN     = (1 << 6), /* scissor children to this rect */
    UI_WIDGET_HOT_ANIMATION     = (1 << 7), /* pointer is hovering over node */
    UI_WIDGET_ACTIVE_ANIMATION  = (1 << 8), /* node is being pressed down    */
    UI_WIDGET_FLOAT_CHILDREN    = (1 << 9), /* all direct children are floating (absolute positioned) */
};

/* ── node ─────────────────────────────────────────────────────────────────── */

typedef struct ui_comm ui_comm; /* forward – defined after ui_widget */

#define UI_MAX_WIDGETS 4096
typedef struct ui_widget ui_widget;
struct ui_comm {
    ui_widget *widget;      /* back-pointer to the owning widget           */
    ui_vec2 mouse;          /* pointer position in centre-origin space     */
    ui_vec2 drag_delta;     /* mouse delta while dragging (else {0,0})     */
    ui_bool clicked;        /* left button released inside after a press   */
    ui_bool double_clicked; /* two clicks within UI_DOUBLE_CLICK_FRAMES    */
    ui_bool right_clicked;  /* right button released inside after a press  */
    ui_bool pressed;        /* left button went down inside this frame     */
    ui_bool released;       /* left button came up inside this frame       */
    ui_bool dragging;       /* left held and pointer has moved             */
    ui_bool hovering;       /* pointer is inside the widget rect           */
};

/* ── font config ─────────────────────────────────────────────────────────── */

typedef enum {
    UI_ALIGN_CENTER,
    UI_ALIGN_LEFT,
    UI_ALIGN_RIGHT,
} ui_text_alignment;

typedef struct {
    float font_size;
    float spacing;
    ui_text_alignment alignment;
    void *userdata;
} ui_font_config;

typedef struct {
    float left, right, top, bottom;
} ui_padding;

typedef struct {
    ui_u32 hash;   /* FNV-1a of the string literal */
    ui_u32 offset; /* disambiguates repeated callsites (e.g. loop index) */
    ui_rect rect;  /* resolved rect from last frame */
} ui_widget_id;

struct ui_widget {
    /* ---- tree links (filled by ui_push / ui_pop) ---- */
    int parent;       /* index into pool, -1 = no parent  */
    int first_child;  /* index of first child, -1 = none  */
    int last_child;   /* index of last  child, -1 = none  */
    int next_sibling; /* index of next sibling, -1 = none */
    int prev_sibling; /* index of prev sibling, -1 = none */

    /* ---- layout inputs ---- */
    ui_size size_x, size_y;     /* sizing rules                         */
    ui_direction direction;     /* axis children are stacked along      */
    ui_main_align align_main;   /* distribution along main axis         */
    ui_cross_align align_cross; /* alignment on cross axis              */
    ui_padding padding;         /* inner inset on all four sides        */
    float gap;                  /* space inserted between children      */

    /* ---- layout outputs (filled by the two passes) ---- */
    float computed_width;  /* resolved pixel width  (after pass 1 + 2)     */
    float computed_height; /* resolved pixel height (after pass 1 + 2)     */
    ui_rect rect;          /* final screen-space rect, centre-anchored     */

    /* ---- widget content ---- */
    ui_widget_id id;
    ui_widget_flags flags;

    /* text */
    ui_string text;
    float text_length;          /* measured width in the current font       */
    ui_font_config font_config;

    /* image */
    void *image_data;
    float image_width, image_height;

    /* coloured rect / background */
    ui_color color; /* TODO: maybe have separate colors for foreground and background? */
    float rect_width, rect_height;

    /* border */
    float border_thickness;
    ui_color border_color;

    /* ---- float position (used when parent has UI_WIDGET_FLOAT_CHILDREN) ----
     * Pixel offset from the parent's inner top-left corner (inside padding).
     * Set via ui_set_float_pos().  Ignored when parent does not float children. */
    float float_x, float_y;

    /* ---- interaction (filled by ui_button) ---- */
    ui_comm comm;
};

/* ── interaction result ──────────────────────────────────────────────────── */

/* Returned by ui_button() and ui_comm_from_widget().
 * All fields are computed for the current frame only. */

/* How many frames apart two left-clicks may be to count as a double-click. */
#ifndef UI_DOUBLE_CLICK_FRAMES
#define UI_DOUBLE_CLICK_FRAMES 30
#endif

/* ── render command (produced after layout, consumed by your renderer) ────── */

typedef struct {
    ui_widget *widgets; /* pointer into the pool – valid until next ui_begin_layout */
    int count;
} ui_render_commands;

/* ── text measurement cache ───────────────────────────────────────────────── */

/* Open-addressing hash table with linear probing.
 * Key  : FNV-1a hash of (string bytes || font_size bits || spacing bits
 *                        || font_userdata pointer bits).
 *        Folding in the userdata pointer means that swapping the font atlas
 *        (i.e. changing ui_font_config.userdata) naturally produces different
 *        keys, so stale entries are never returned.  Likewise, any change to
 *        font_size or spacing auto-invalidates without any explicit cache flush.
 *        The reserved value 0 marks an empty slot; if the hash happens to
 *        produce 0 we remap it to 1 (a one-in-4-billion false-collision risk
 *        that is acceptable for a measurement cache).
 * Value: the float returned by ui_measure_text().
 * Size : UI_TEXT_CACHE_CAP must be a power of two.
 */
#define UI_TEXT_CACHE_CAP 1024

typedef struct {
    ui_u32 key;  /* FNV-1a hash; 0 = empty slot */
    float value; /* cached measured width        */
} ui_text_cache_entry;

typedef struct {
    ui_u32 hits;
    ui_u32 misses;
} ui_text_cache_stats;

/* ── defer macro ──────────────────────────────────────────────────────────── */

/* UI_CONTAINER(var, ...) opens a container scope using a for-loop trick:
 *   - ui_container(...) runs once on entry, binding the result to `var`
 *   - ui_pop()          runs automatically when the braced body exits
 *
 * Usage:
 *   UI_CONTAINER(root, UI_FIXED(400), UI_FIT(), UI_DIR_VERTICAL,
 *                UI_MAIN_START, UI_CROSS_START, 16, 12) {
 *       ui_label(UI_STRING("hello"));
 *   }
 */
typedef struct {
    ui_size sx;
    ui_size sy;
    ui_direction dir;
    ui_main_align ma;
    ui_cross_align ca;
    ui_padding padding;
    float gap;
    ui_color background_color;
} ui_colored_rect_container_params;

typedef struct {
    ui_size sx;
    ui_size sy;
    ui_direction dir;
    ui_main_align ma;
    ui_cross_align ca;
    ui_padding padding;
    float gap;
} ui_container_params;

typedef struct {
    ui_size sx;
    ui_size sy;
    ui_direction dir;
    ui_main_align ma;
    ui_cross_align ca;
    ui_padding padding;
    float gap;

    /* rect stuff */
    ui_color color;
    float w;
    float h;

    /* text stuff */
    ui_widget_id id;
    ui_string text;
    float text_length;          /* measured width in the current font       */
    ui_font_config font_config;

    void *image_data;
    float image_width, image_height;
} ui_button_container_params;

#define UI_PAD(v)  \
    (ui_padding) { \
        v, v, v, v \
    }
#define UI_PAD_XY(x, y) \
    (ui_padding) {      \
        x, x, y, y      \
    }
#define UI_PAD_SIDES(l, r, t, b) \
    (ui_padding) {               \
        l, r, t, b               \
    }

#define UI_CONTAINER(var, ...)                                   \
    for (ui_widget * (var) = ui_container((ui_container_params){ \
             .padding = UI_PAD(20), .gap = 20, __VA_ARGS__});    \
         (var);                                                  \
         (var) = (ui_pop(), NULL))

#define UI_COLORED_RECT(var, ...)                                                          \
    for (ui_widget * (var) = ui_colored_rect_container((ui_colored_rect_container_params){ \
             .padding = UI_PAD(20), .gap = 20, .background_color = UI_GREY, __VA_ARGS__}); \
         (var);                                                                            \
         (var) = (ui_pop(), NULL))

/* TODO: come back to this later */
#if 0
#define UI_BUTTON(var, ...)                                                     \
    for (ui_widget * (var) = ui_button_container((ui_button_container_params){  \
             .padding = UI_PAD(20), .gap = 20, .color = UI_GREY, __VA_ARGS__}); \
         (var);                                                                 \
         (var) = (ui_pop(), NULL))
#endif

#define UI_ID(s)                                                    \
    (ui_widget_id) {                                                \
        ui__fnv1a((s), (int)(sizeof(s) - 1), 0.0f, 0.0f, 0), 0, {0} \
    }
#define UI_IDI(s, i)                                                  \
    (ui_widget_id) {                                                  \
        ui__fnv1a((s), (int)(sizeof(s) - 1), 0.0f, 0.0f, 0), (i), {0} \
    }
/* ── public API ───────────────────────────────────────────────────────────── */

#ifdef __cplusplus
extern "C" {
#endif

/* Lifecycle */
void ui_init(float screen_width, float screen_height);
void ui_begin_layout(void);
ui_render_commands ui_end_layout(void); /* runs both layout passes       */

void ui_set_layout_dimentions(int screen_width, int screen_height);
/* Input */
void ui_set_pointer_state(int mouse_x, int mouse_y, int is_left_down, int is_right_down);

/* Tree building – call ui_push to open a node, ui_pop to close it.
   Returns a pointer to the new node so you can customise it immediately. */
ui_widget *ui_push(void);
void ui_pop(void);

/* Convenience wrappers that push+configure a node in one call */
ui_widget *ui_container(ui_container_params params);
void ui_label(ui_string text);
void ui_image(void *image_data, float w, float h);
void ui_colored_rect(ui_color color, float w, float h);
ui_comm ui_button(ui_widget_id id, ui_string text, void *image_data, ui_color color, float width, float height);
ui_comm ui_comm_from_widget(ui_widget *node);

/* Floating children
 * Call on a child node immediately after ui_push() to set its position
 * relative to the parent's inner top-left corner (inside padding).
 * Only meaningful when the parent has UI_WIDGET_FLOAT_CHILDREN set. */
void ui_set_float_pos(ui_widget *node, float x, float y);

/* Font */
void ui_set_font_config(ui_font_config config);

/* Text measurement cache
 * Font changes (ui_set_font_config with a different config) auto-invalidate
 * entries because the full font config is baked into every cache key.
 * You only need ui_clear_text_cache() to reclaim slots when the table fills
 * up (unlikely: cap >> typical widget count). */
void ui_clear_text_cache(void);
ui_text_cache_stats ui_get_text_cache_stats(void);

ui_bool ui_is_left_click_consumed(void);

/* You must implement this: */
extern float ui_measure_text(ui_string text, ui_font_config config, void *userdata);

#ifdef __cplusplus
}
#endif

#endif /* UI_H */

/* ═══════════════════════════════════════════════════════════════════════════
   IMPLEMENTATION
   ═══════════════════════════════════════════════════════════════════════════ */
#ifdef UI_IMPLEMENTATION

#include <string.h> /* memset */

/* ── BFS queue helpers (index-based, no allocation) ──────────────────────── */

#define UI_QUEUE_CAP UI_MAX_WIDGETS

typedef struct {
    int data[UI_QUEUE_CAP];
    int head, tail;
} ui_queue;

static void uiq_init(ui_queue *q) {
    q->head = q->tail = 0;
}
static int uiq_empty(ui_queue *q) {
    return q->head == q->tail;
}
static void uiq_push(ui_queue *q, int idx) {
    q->data[q->tail++ % UI_QUEUE_CAP] = idx;
}
static int uiq_pop(ui_queue *q) {
    return q->data[q->head++ % UI_QUEUE_CAP];
}

/* ── context ─────────────────────────────────────────────────────────────── */

#define UI_ID_CAP 4096

typedef struct {
    ui_widget pool[UI_MAX_WIDGETS];
    int node_count;

    /* stack for push/pop tree building */
    int stack[UI_MAX_WIDGETS];
    int stack_top; /* index of current open node, -1 = none     */

    int roots[UI_MAX_WIDGETS]; /* indices of root nodes               */
    int root_count;            /* number of active root nodes         */

    ui_font_config font;

    float screen_width, screen_height;
    int mouse_x, mouse_y;
    int prev_mouse_x, prev_mouse_y; /* previous frame position   */
    ui_bool is_left_down;
    ui_bool was_left_down; /* previous frame left state  */
    ui_bool is_right_down;
    ui_bool was_right_down; /* previous frame right state */
    ui_bool is_pressed_this_frame;
    ui_bool left_click_consumed;
    ui_u32 frame_index;             /* incremented each begin_layout */
    ui_u32 last_click_frame;        /* frame of last left click   */
    int drag_start_x, drag_start_y; /* where dragging began       */
    /* giving rects IDs so that we can return inputs for the widgets */
    ui_widget_id id_rects[UI_ID_CAP];
    int id_count;
    int prev_id_count;
    ui_widget_id prev_id_rects[UI_ID_CAP];

    /* ---- text measurement cache ---- */
    ui_text_cache_entry text_cache[UI_TEXT_CACHE_CAP];
    ui_u32 text_cache_hits;
    ui_u32 text_cache_misses;
} ui_ctx_t;

static ui_ctx_t ui_ctx;

/* ── text cache internals ────────────────────────────────────────────────── */

/* FNV-1a over the string bytes, then fold in the raw bits of font_size,
   spacing, and the font_userdata pointer so that any change to the font
   config or atlas automatically produces a different key. */
static ui_u32 ui__fnv1a(const char *data, int len, float font_size, float spacing, void *userdata) {
    ui_u32 hash = 2166136261u; /* FNV offset basis */

    for (int i = 0; i < len; i++) {
        hash ^= (ui_u32)(unsigned char)data[i];
        hash *= 16777619u;
    }

    ui_u32 fs_bits;
    memcpy(&fs_bits, &font_size, sizeof(ui_u32));
    hash ^= fs_bits;
    hash *= 16777619u;

    ui_u32 sp_bits;
    memcpy(&sp_bits, &spacing, sizeof(ui_u32));
    hash ^= sp_bits;
    hash *= 16777619u;

    ui_u32 ud_lo = (ui_u32)(size_t)userdata;
    ui_u32 ud_hi = (ui_u32)((size_t)userdata >> 32);
    hash ^= ud_lo;
    hash *= 16777619u;
    hash ^= ud_hi;
    hash *= 16777619u;

    return hash ? hash : 1u;
}

/* Probe the cache; call ui_measure_text on miss. */
static float ui__measure_cached(ui_string text, ui_font_config cfg) {
    ui_u32 key = ui__fnv1a(text.data, text.length, cfg.font_size, cfg.spacing, cfg.userdata);
    ui_u32 mask = UI_TEXT_CACHE_CAP - 1;
    ui_u32 slot = key & mask;

    for (ui_u32 i = 0; i < UI_TEXT_CACHE_CAP; i++) {
        ui_text_cache_entry *e = &ui_ctx.text_cache[(slot + i) & mask];

        if (e->key == 0) {
            ui_ctx.text_cache_misses++;
            float measured = ui_measure_text(text, cfg, cfg.userdata);
            e->key = key;
            e->value = measured;
            return measured;
        }

        if (e->key == key) {
            ui_ctx.text_cache_hits++;
            return e->value;
        }
    }

    ui_ctx.text_cache_misses++;
    return ui_measure_text(text, cfg, cfg.userdata);
}

static ui_rect ui__get_prev_rect(ui_widget_id id) {
    for (int i = 0; i < ui_ctx.prev_id_count; i++) {
        if (ui_ctx.prev_id_rects[i].hash == id.hash &&
            ui_ctx.prev_id_rects[i].offset == id.offset) {
            return ui_ctx.prev_id_rects[i].rect;
        }
    }
    return (ui_rect){0};
}

/* ── init ────────────────────────────────────────────────────────────────── */

void ui_init(float screen_width, float screen_height) {
    memset(&ui_ctx, 0, sizeof(ui_ctx));
    ui_ctx.screen_width = screen_width;
    ui_ctx.screen_height = screen_height;
    ui_ctx.font = (ui_font_config){14.0f, 1.0f, UI_ALIGN_CENTER, 0};
    ui_ctx.root_count = 0;
    ui_ctx.stack_top = -1;
    /* Start the frame counter past the double-click threshold so the very
       first click is never treated as the second half of a double-click. */
    ui_ctx.frame_index = UI_DOUBLE_CLICK_FRAMES + 1;
    ui_ctx.last_click_frame = 0;
}

void ui_begin_layout(void) {
    ui_ctx.node_count = 0;
    ui_ctx.root_count = 0;
    ui_ctx.stack_top = -1;
    ui_ctx.left_click_consumed = ui_false;
    ui_ctx.is_pressed_this_frame = ui_false;
    ui_ctx.frame_index++;

    /* swap id tables so prev contains last frame's rects */
    ui_ctx.prev_id_count = ui_ctx.id_count;
    memcpy(ui_ctx.prev_id_rects, ui_ctx.id_rects, ui_ctx.id_count * sizeof(ui_widget_id));
    ui_ctx.id_count = 0;
}
/* ── text cache public API ───────────────────────────────────────────────── */

void ui_clear_text_cache(void) {
    memset(ui_ctx.text_cache, 0, sizeof(ui_ctx.text_cache));
    ui_ctx.text_cache_hits = 0;
    ui_ctx.text_cache_misses = 0;
}

ui_text_cache_stats ui_get_text_cache_stats(void) {
    return (ui_text_cache_stats){ui_ctx.text_cache_hits, ui_ctx.text_cache_misses};
}

/* ── tree building ───────────────────────────────────────────────────────── */

ui_widget *ui_push(void) {
    int idx = ui_ctx.node_count++;
    ui_widget *n = &ui_ctx.pool[idx];

    memset(n, 0, sizeof(*n));
    n->parent = -1;
    n->first_child = -1;
    n->last_child = -1;
    n->next_sibling = -1;
    n->prev_sibling = -1;

    n->size_x = UI_FIT();
    n->size_y = UI_FIT();
    n->direction = UI_DIR_VERTICAL;
    n->align_main = UI_MAIN_START;
    n->align_cross = UI_CROSS_START;

    if (ui_ctx.stack_top >= 0) {
        int parent_idx = ui_ctx.stack[ui_ctx.stack_top];
        ui_widget *p = &ui_ctx.pool[parent_idx];
        n->parent = parent_idx;
        if (p->last_child >= 0) {
            ui_ctx.pool[p->last_child].next_sibling = idx;
            n->prev_sibling = p->last_child;
        } else {
            p->first_child = idx;
        }
        p->last_child = idx;
    } else {
        ui_ctx.roots[ui_ctx.root_count++] = idx;
    }

    ui_ctx.stack[++ui_ctx.stack_top] = idx;
    return n;
}

void ui_pop(void) {
    if (ui_ctx.stack_top >= 0) {
        ui_ctx.stack_top--;
    }
}

/* ── float position helper ───────────────────────────────────────────────── */

void ui_set_float_pos(ui_widget *node, float x, float y) {
    node->float_x = x;
    node->float_y = y;
}

/* ── convenience builders ─────────────────────────────────────────────────── */

ui_widget *ui_container(ui_container_params params) {
    ui_widget *n = ui_push();
    n->size_x = params.sx;
    n->size_y = params.sy;
    n->direction = params.dir;
    n->align_main = params.ma;
    n->align_cross = params.ca;
    n->padding = params.padding;
    n->gap = params.gap;
    return n;
}

ui_widget *ui_colored_rect_container(ui_colored_rect_container_params params) {
    ui_widget *n = ui_push();
    n->flags = UI_WIDGET_DRAW_BACKGROUND;
    n->color = params.background_color;
    n->size_x = params.sx;
    n->size_y = params.sy;
    n->direction = params.dir;
    n->align_main = params.ma;
    n->align_cross = params.ca;
    n->padding = params.padding;
    n->gap = params.gap;
    return n;
}

ui_widget *ui_button_container(ui_button_container_params params) {
    ui_widget *n = ui_push();
    n->color = params.color;
    n->size_x = params.sx;
    n->size_y = params.sy;
    n->direction = params.dir;
    n->align_main = params.ma;
    n->align_cross = params.ca;
    n->padding = params.padding;
    n->gap = params.gap;

    if (params.color.a != 0) {
        n->flags |= UI_WIDGET_DRAW_COLORED_RECT;
        n->rect_width = params.w;
        n->rect_height = params.h;
    }

    if (params.text.length) {
        n->flags |= UI_WIDGET_DRAW_TEXT;
        n->text = params.text;
        n->font_config = ui_ctx.font;
        n->text_length = ui__measure_cached(params.text, ui_ctx.font);
    }

    if (params.image_data) {
        n->flags |= UI_WIDGET_DRAW_IMAGE;
        n->image_data = params.image_data;
        n->image_width = params.w;
        n->image_height = params.h;
    }

    ui_widget tmp = *n;
    tmp.rect = ui__get_prev_rect(params.id);
    n->comm = ui_comm_from_widget(&tmp);

    if (n->comm.hovering) {
        n->flags |= UI_WIDGET_HOT_ANIMATION;
    }
    if (n->comm.clicked) {
        n->flags |= UI_WIDGET_ACTIVE_ANIMATION;
    }

    /* register this widget's ID so we can save its rect in ui_end_layout */
    n->id = params.id;
    return n;
}

void ui_label(ui_string text) {
    ui_widget *n = ui_push();
    n->flags = UI_WIDGET_DRAW_TEXT;
    n->text = text;
    n->font_config = ui_ctx.font;
    n->text_length = ui__measure_cached(text, ui_ctx.font);
    n->size_x = UI_FIXED(n->text_length);
    n->size_y = UI_FIXED(ui_ctx.font.font_size);
    ui_pop();
}

void ui_image(void *image_data, float w, float h) {
    ui_widget *n = ui_push();
    n->flags = UI_WIDGET_DRAW_IMAGE;
    n->image_data = image_data;
    n->image_width = w;
    n->image_height = h;
    n->size_x = UI_FIXED(w);
    n->size_y = UI_FIXED(h);
    ui_pop();
}

void ui_colored_rect(ui_color color, float w, float h) {
    ui_widget *n = ui_push();
    n->flags = UI_WIDGET_DRAW_COLORED_RECT;
    n->color = color;
    n->rect_width = w;
    n->rect_height = h;
    n->size_x = UI_FIXED(w);
    n->size_y = UI_FIXED(h);
    ui_pop();
}

/* ── layout pass 1: bottom-up sizing ─────────────────────────────────────── */

static void ui_pass1_sizing(void) {
    if (ui_ctx.root_count == 0) {
        return;
    }

    static int bfs_order[UI_MAX_WIDGETS];
    int bfs_count = 0;
    ui_queue q;
    uiq_init(&q);

    /* seed BFS with every root */
    for (int r = 0; r < ui_ctx.root_count; r++) {
        uiq_push(&q, ui_ctx.roots[r]);
    }

    while (!uiq_empty(&q)) {
        int idx = uiq_pop(&q);
        bfs_order[bfs_count++] = idx;
        ui_widget *n = &ui_ctx.pool[idx];
        for (int c = n->first_child; c >= 0; c = ui_ctx.pool[c].next_sibling) {
            uiq_push(&q, c);
        }
    }

    for (int i = bfs_count - 1; i >= 0; i--) {
        int idx = bfs_order[i];
        ui_widget *n = &ui_ctx.pool[idx];

        float w = 0, h = 0;

        if (n->size_x.kind == UI_SIZE_FIXED) {
            w = n->size_x.value;
        }
        if (n->size_y.kind == UI_SIZE_FIXED) {
            h = n->size_y.value;
        }

        /* FIT: accumulate children.
         * Floating children (parent has UI_WIDGET_FLOAT_CHILDREN) are skipped
         * entirely – they are out of flow and do not influence the parent size. */
        if (n->size_x.kind == UI_SIZE_FIT || n->size_y.kind == UI_SIZE_FIT) {
            float children_main = 0, children_cross = 0;
            int child_count = 0;

            ui_bool float_children = (n->flags & UI_WIDGET_FLOAT_CHILDREN) != 0;

            if (!float_children) {
                for (int c = n->first_child; c >= 0; c = ui_ctx.pool[c].next_sibling) {
                    ui_widget *ch = &ui_ctx.pool[c];
                    if (n->direction == UI_DIR_HORIZONTAL) {
                        if (ch->size_x.kind != UI_SIZE_GROW &&
                            ch->size_x.kind != UI_SIZE_PERCENT) {
                            children_main += ch->computed_width;
                        }
                        if (ch->computed_height > children_cross) {
                            children_cross = ch->computed_height;
                        }
                    } else {
                        if (ch->size_y.kind != UI_SIZE_GROW &&
                            ch->size_y.kind != UI_SIZE_PERCENT) {
                            children_main += ch->computed_height;
                        }
                        if (ch->computed_width > children_cross) {
                            children_cross = ch->computed_width;
                        }
                    }
                    child_count++;
                }
            }
            /* float_children: child_count stays 0, children_main/cross stay 0 */

            float gap_total = (child_count > 1) ? (child_count - 1) * n->gap : 0;

            float pad_main, pad_cross;
            if (n->direction == UI_DIR_HORIZONTAL) {
                pad_main = n->padding.left + n->padding.right;
                pad_cross = n->padding.top + n->padding.bottom;
            } else {
                pad_main = n->padding.top + n->padding.bottom;
                pad_cross = n->padding.left + n->padding.right;
            }
            if (n->direction == UI_DIR_HORIZONTAL) {
                if (n->size_x.kind == UI_SIZE_FIT) {
                    w = children_main + gap_total + pad_main;
                }
                if (n->size_y.kind == UI_SIZE_FIT) {
                    h = children_cross + pad_cross;
                }
            } else {
                if (n->size_y.kind == UI_SIZE_FIT) {
                    h = children_main + gap_total + pad_main;
                }
                if (n->size_x.kind == UI_SIZE_FIT) {
                    w = children_cross + pad_cross;
                }
            }
        }

        /* GROW and PERCENT both resolve in pass 2; store 0 for now */
        if (n->size_x.kind == UI_SIZE_GROW || n->size_x.kind == UI_SIZE_PERCENT) {
            w = 0;
        }
        if (n->size_y.kind == UI_SIZE_GROW || n->size_y.kind == UI_SIZE_PERCENT) {
            h = 0;
        }

        n->computed_width = w;
        n->computed_height = h;
    }
}

/* ── layout pass 2: top-down positioning ─────────────────────────────────── */

static void ui_pass2_position(void) {
    if (ui_ctx.root_count == 0) {
        return;
    }

    ui_queue q;
    uiq_init(&q);

    /* initialise and seed BFS from every root */
    for (int r = 0; r < ui_ctx.root_count; r++) {
        ui_widget *root = &ui_ctx.pool[ui_ctx.roots[r]];
        root->rect.x = 0;
        root->rect.y = 0;
        if (root->size_x.kind == UI_SIZE_GROW || root->size_x.kind == UI_SIZE_PERCENT) {
            root->computed_width = ui_ctx.screen_width;
        }
        if (root->size_y.kind == UI_SIZE_GROW || root->size_y.kind == UI_SIZE_PERCENT) {
            root->computed_height = ui_ctx.screen_height;
        }
        root->rect.width = root->computed_width;
        root->rect.height = root->computed_height;
        uiq_push(&q, ui_ctx.roots[r]);
    }

    while (!uiq_empty(&q)) {
        int idx = uiq_pop(&q);
        ui_widget *p = &ui_ctx.pool[idx];

        if (p->first_child < 0) {
            continue;
        }

        float inner_w = p->rect.width - p->padding.left - p->padding.right;
        float inner_h = p->rect.height - p->padding.top - p->padding.bottom;

        /* ── Floating children: place each child at its (float_x, float_y)
         *    offset from the parent's inner top-left corner.  Sizing comes
         *    purely from size_x.value / size_y.value (FIXED). ── */
        if (p->flags & UI_WIDGET_FLOAT_CHILDREN) {
            /* Top-left corner of the inner area in centre-origin space. */
            float inner_left = p->rect.x - p->rect.width  / 2.0f + p->padding.left;
            float inner_top  = p->rect.y - p->rect.height / 2.0f + p->padding.top;

            for (int c = p->first_child; c >= 0; c = ui_ctx.pool[c].next_sibling) {
                ui_widget *ch = &ui_ctx.pool[c];

                /* Sizes come from the FIXED value; ignore size_kind. */
                float cw = ch->size_x.value;
                float chh = ch->size_y.value;
                ch->computed_width  = cw;
                ch->computed_height = chh;

                /* Centre-origin rect: top-left of child + half its size. */
                ch->rect.x = inner_left + ch->float_x * (inner_w - cw) + cw / 2.0f;
                ch->rect.y = inner_top  + ch->float_y * (inner_h - chh) + chh / 2.0f;
                ch->rect.width  = cw;
                ch->rect.height = chh;

                uiq_push(&q, c);
            }
            continue; /* skip normal flow logic for this parent */
        }

        float main_available = (p->direction == UI_DIR_HORIZONTAL) ? inner_w : inner_h;

        /* ---- Resolve PERCENT children first (they don't affect grow pool) ---- */
        for (int c = p->first_child; c >= 0; c = ui_ctx.pool[c].next_sibling) {
            ui_widget *ch = &ui_ctx.pool[c];
            if (ch->size_x.kind == UI_SIZE_PERCENT) {
                ch->computed_width = inner_w * ch->size_x.value;
            }
            if (ch->size_y.kind == UI_SIZE_PERCENT) {
                ch->computed_height = inner_h * ch->size_y.value;
            }
        }

        /* ---- Resolve GROW children ---- */
        float fixed_main = 0;
        float total_weight = 0;
        int child_count = 0;

        for (int c = p->first_child; c >= 0; c = ui_ctx.pool[c].next_sibling) {
            ui_widget *ch = &ui_ctx.pool[c];
            ui_size *ms = (p->direction == UI_DIR_HORIZONTAL) ? &ch->size_x : &ch->size_y;
            if (ms->kind == UI_SIZE_GROW) {
                total_weight += ms->value;
            } else {
                fixed_main += (p->direction == UI_DIR_HORIZONTAL)
                                  ? ch->computed_width
                                  : ch->computed_height;
            }
            child_count++;
        }

        float gap_total = (child_count > 1) ? (float)(child_count - 1) * p->gap : 0.0f;
        float grow_pool = main_available - fixed_main - gap_total;
        if (grow_pool < 0) {
            grow_pool = 0;
        }

        for (int c = p->first_child; c >= 0; c = ui_ctx.pool[c].next_sibling) {
            ui_widget *ch = &ui_ctx.pool[c];
            if (p->direction == UI_DIR_HORIZONTAL) {
                if (ch->size_x.kind == UI_SIZE_GROW) {
                    ch->computed_width = (total_weight > 0)
                                             ? grow_pool * ch->size_x.value / total_weight
                                             : 0;
                }
                if (ch->size_y.kind == UI_SIZE_GROW) {
                    ch->computed_height = inner_h;
                }
            } else {
                if (ch->size_y.kind == UI_SIZE_GROW) {
                    ch->computed_height = (total_weight > 0)
                                              ? grow_pool * ch->size_y.value / total_weight
                                              : 0;
                }
                if (ch->size_x.kind == UI_SIZE_GROW) {
                    ch->computed_width = inner_w;
                }
            }
        }

        /* ---- Packed size for alignment ---- */
        float packed_main = 0;
        int nc2 = 0;
        for (int c = p->first_child; c >= 0; c = ui_ctx.pool[c].next_sibling) {
            ui_widget *ch = &ui_ctx.pool[c];
            packed_main += (p->direction == UI_DIR_HORIZONTAL)
                               ? ch->computed_width
                               : ch->computed_height;
            nc2++;
        }
        packed_main += (nc2 > 1) ? (nc2 - 1) * p->gap : 0;

        float origin_x = p->rect.x - p->rect.width / 2.0f + p->padding.left;
        float origin_y = p->rect.y - p->rect.height / 2.0f + p->padding.top;

        float cursor = 0;
        float gap_between = p->gap;

        switch (p->align_main) {
            case UI_MAIN_START:
                cursor = 0;
                break;
            case UI_MAIN_CENTER:
                cursor = (main_available - packed_main) / 2.0f;
                break;
            case UI_MAIN_END:
                cursor = main_available - packed_main;
                break;
            case UI_MAIN_SPACE_BETWEEN:
                cursor = 0;
                if (nc2 > 1) {
                    gap_between = (main_available - packed_main + (nc2 - 1) * p->gap) / (float)(nc2 - 1);
                }
                break;
            case UI_MAIN_SPACE_AROUND:
                if (nc2 > 0) {
                    float extra = main_available - packed_main + (nc2 - 1) * p->gap;
                    gap_between = extra / (float)nc2;
                    cursor = gap_between / 2.0f;
                }
                break;
            case UI_MAIN_SPACE_EVENLY:
                if (nc2 > 0) {
                    float extra = main_available - packed_main + (nc2 - 1) * p->gap;
                    gap_between = extra / (float)(nc2 + 1);
                    cursor = gap_between;
                }
                break;
        }

        for (int c = p->first_child; c >= 0; c = ui_ctx.pool[c].next_sibling) {
            ui_widget *ch = &ui_ctx.pool[c];

            float cw = ch->computed_width;
            float chh = ch->computed_height;
            float cx = 0, cy = 0;

            if (p->direction == UI_DIR_HORIZONTAL) {
                cx = origin_x + cursor + cw / 2.0f;
                switch (p->align_cross) {
                    case UI_CROSS_START:
                        cy = origin_y + chh / 2.0f;
                        break;
                    case UI_CROSS_CENTER:
                        cy = origin_y + inner_h / 2.0f;
                        break;
                    case UI_CROSS_END:
                        cy = origin_y + inner_h - chh / 2.0f;
                        break;
                }
                cursor += cw + gap_between;
            } else {
                cy = origin_y + cursor + chh / 2.0f;
                switch (p->align_cross) {
                    case UI_CROSS_START:
                        cx = origin_x + cw / 2.0f;
                        break;
                    case UI_CROSS_CENTER:
                        cx = origin_x + inner_w / 2.0f;
                        break;
                    case UI_CROSS_END:
                        cx = origin_x + inner_w - cw / 2.0f;
                        break;
                }
                cursor += chh + gap_between;
            }

            ch->rect.x = cx;
            ch->rect.y = cy;
            ch->rect.width = cw;
            ch->rect.height = chh;

            uiq_push(&q, c);
        }
    }
}

/* ── ui_end_layout ───────────────────────────────────────────────────────── */
ui_render_commands ui_end_layout(void) {
    ui_pass1_sizing();
    ui_pass2_position();

    ui_ctx.id_count = 0;
    for (int i = 0; i < ui_ctx.node_count; i++) {
        ui_widget *n = &ui_ctx.pool[i];
        if (n->id.hash == 0) {
            continue;
        }
        ui_ctx.id_rects[ui_ctx.id_count++] = (ui_widget_id){
            .hash = n->id.hash,
            .offset = n->id.offset,
            .rect = n->rect};
    }

    ui_render_commands cmds;
    cmds.widgets = ui_ctx.pool;
    cmds.count = ui_ctx.node_count;
    return cmds;
}

/* ── Dimensions ───────────────────────────────────────────────────────────────── */
void ui_set_layout_dimentions(int screen_width, int screen_height) {
    ui_ctx.screen_width = screen_width;
    ui_ctx.screen_height = screen_height;
}

/* ── input ───────────────────────────────────────────────────────────────── */
void ui_set_pointer_state(int mouse_x, int mouse_y, int is_left_down, int is_right_down) {
    ui_ctx.prev_mouse_x = ui_ctx.mouse_x;
    ui_ctx.prev_mouse_y = ui_ctx.mouse_y;
    ui_ctx.was_left_down = ui_ctx.is_left_down;
    ui_ctx.was_right_down = ui_ctx.is_right_down;
    ui_ctx.mouse_x = mouse_x;
    ui_ctx.mouse_y = mouse_y;
    ui_ctx.is_left_down = (ui_bool)is_left_down;
    ui_ctx.is_right_down = (ui_bool)is_right_down;
    if (is_left_down && !ui_ctx.was_left_down) {
        ui_ctx.drag_start_x = mouse_x;
        ui_ctx.drag_start_y = mouse_y;
    }
}

/* ── button ───────────────────────────────────────────────────────────────── */

ui_comm ui_comm_from_widget(ui_widget *node) {
    float mx = (float)ui_ctx.mouse_x - ui_ctx.screen_width / 2.0f;
    float my = (float)ui_ctx.mouse_y - ui_ctx.screen_height / 2.0f;
    float pmx = (float)ui_ctx.prev_mouse_x - ui_ctx.screen_width / 2.0f;
    float pmy = (float)ui_ctx.prev_mouse_y - ui_ctx.screen_height / 2.0f;

    float hw = node->rect.width / 2.0f;
    float hh = node->rect.height / 2.0f;

    ui_bool hovering = (mx > node->rect.x - hw && mx < node->rect.x + hw &&
                        my > node->rect.y - hh && my < node->rect.y + hh);

    ui_bool left_pressed = ui_ctx.is_left_down && !ui_ctx.was_left_down;
    ui_bool left_released = !ui_ctx.is_left_down && ui_ctx.was_left_down;
    ui_bool right_released = !ui_ctx.is_right_down && ui_ctx.was_right_down;

    ui_bool clicked = (hovering && left_released && !ui_ctx.left_click_consumed);
    ui_bool double_clicked = ui_false;
    if (clicked) {
        if (ui_ctx.frame_index - ui_ctx.last_click_frame <= UI_DOUBLE_CLICK_FRAMES) {
            double_clicked = ui_true;
        }
        ui_ctx.last_click_frame = ui_ctx.frame_index;
        ui_ctx.left_click_consumed = ui_true;
    }

    ui_bool right_clicked = (hovering && right_released);

    ui_bool pressed = (hovering && left_pressed && !ui_ctx.is_pressed_this_frame);
    if (pressed) {
        ui_ctx.left_click_consumed = ui_true;
        ui_ctx.is_pressed_this_frame = ui_true;
    }

    if(ui_ctx.is_left_down && hovering) {
        ui_ctx.left_click_consumed = ui_true;
    }

    ui_bool released = (hovering && left_released);

    float ddx = mx - ((float)ui_ctx.drag_start_x - ui_ctx.screen_width / 2.0f);
    float ddy = my - ((float)ui_ctx.drag_start_y - ui_ctx.screen_height / 2.0f);
    ui_bool dragging = (ui_ctx.is_left_down && (ddx != 0.0f || ddy != 0.0f));

    ui_comm comm;
    comm.widget = node;
    comm.mouse = (ui_vec2){mx, my};
    comm.drag_delta = dragging ? (ui_vec2){mx - pmx, my - pmy} : (ui_vec2){0, 0};
    comm.clicked = clicked;
    comm.double_clicked = double_clicked;
    comm.right_clicked = right_clicked;
    comm.pressed = pressed;
    comm.released = released;
    comm.dragging = dragging;
    comm.hovering = hovering;
    return comm;
}

ui_comm ui_button(ui_widget_id id, ui_string text, void *image_data, ui_color color, float width, float height) {
    ui_widget *n = ui_push();
    n->flags = UI_WIDGET_CLICKABLE;
    n->text = text;
    n->text_length = ui__measure_cached(text, ui_ctx.font);
    n->font_config = ui_ctx.font;

    /* start with text dimensions as the baseline computed size */
    float computed_w = (float)n->text_length;
    float computed_h = (float)ui_ctx.font.font_size;

    if (color.a != 0) {
        n->flags |= UI_WIDGET_DRAW_COLORED_RECT;
        n->color = color;
        n->rect_width = width; /* visual size matches user input */
        n->rect_height = height;
        /* expand computed size if the rect is bigger */
        if (width > computed_w) {
            computed_w = width;
        }
        if (height > computed_h) {
            computed_h = height;
        }
    }
    if (text.length) {
        n->flags |= UI_WIDGET_DRAW_TEXT;
        n->text = text;
        n->font_config = ui_ctx.font;
        n->text_length = ui__measure_cached(text, ui_ctx.font);
        /* text dimensions already seeded computed size above */
    }
    if (image_data) {
        n->flags |= UI_WIDGET_DRAW_IMAGE;
        n->image_data = image_data;
        n->image_width = width; /* visual size matches user input */
        n->image_height = height;
        /* expand computed size if the image is bigger */
        if (width > computed_w) {
            computed_w = width;
        }
        if (height > computed_h) {
            computed_h = height;
        }
    }

    /* computed layout size is the largest of all elements */
    n->size_x = UI_FIXED(computed_w);
    n->size_y = UI_FIXED(computed_h);

    ui_widget tmp = *n;
    tmp.rect = ui__get_prev_rect(id);
    n->comm = ui_comm_from_widget(&tmp);
    if (n->comm.hovering) {
        n->flags |= UI_WIDGET_HOT_ANIMATION;
    }
    if (n->comm.clicked) {
        n->flags |= UI_WIDGET_ACTIVE_ANIMATION;
    }
    n->id = id;
    ui_pop();
    return n->comm;
}
/* ── misc ────────────────────────────────────────────────────────────────── */

void ui_set_font_config(ui_font_config config) {
    ui_ctx.font = config;
}

ui_bool ui_is_left_click_consumed(void) {
    return ui_ctx.left_click_consumed;
}

#endif /* UI_IMPLEMENTATION */
