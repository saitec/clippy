/*
 * "Garment": the Clippy Pod FACE app (Muse gadget WebAssembly app).
 *
 * Shows the piece you're wearing as a round card: a tangerine ring that fills
 * with your number in the drop, the brand|piece title and the drop line.
 * The touch ring under the pod's cap rim is the remote:
 *   tap         -> asks Muse for the story of this piece
 *   double tap  -> asks Muse to log today's fit (outfit diary in Muse's memory)
 *   long touch  -> asks Muse how to care for it
 * Muse's replies stream in under the title while it speaks.
 *
 * Build from the Muse SDK's apps folder:
 *   cp garment.c esp32/components/muse_apps/sdk/examples/
 *   python3 build.py examples/garment.c
 * then ask Muse to install it, or `app.install` it.
 *
 * (c) 2026 the Clippy crew. Apache-2.0. Remix it, ship it, tag us.
 */
#include "gadget.h"   /* from the Muse SDK: apps/sdk/gadget.h */

GADGET_MANIFEST("{\"api\":\"1.0\",\"name\":\"garment\",\"title\":\"Garment\",\"icon\":\"spark\",\"color\":\"orange\","
                "\"requires\":[\"round\"],\"uses\":[\"garment\",\"vibration\",\"chat.read\",\"chat.send\"]}");

#define ORANGE 0xFF6A13
#define COBALT 0x1F3FBF
#define INK    0x0C0D12
#define BONE   0xEDE9E0
#define MUTED  0x8A8C99

static int32_t ring, title, line, reply, dev = -1, vib = -1, buzz = -1;
static int32_t ev_locked, ev_unlocked, ev_wearing, ev_touch, ev_double, ev_long;
static int32_t watching;              /* message id we're streaming, 0 when none */
static char desc[640], buf[360];

/* --- tiny string helpers (no libc stdio in apps) -------------------------- */

static int32_t slen(const char *s) { int32_t n = 0; while (s[n]) n++; return n; }

static char *find(char *hay, const char *needle)
{
    int32_t n = slen(needle);
    for (char *p = hay; *p; p++) {
        int32_t i = 0;
        while (i < n && p[i] == needle[i]) i++;
        if (i == n) return p;
    }
    return 0;
}

/* Copies the text between `after` and the next `stop` into out. */
static void between(char *src, const char *after, char stop, char *out, int32_t cap)
{
    char *p = find(src, after);
    int32_t n = 0;
    if (p) for (p += slen(after); *p && *p != stop && n < cap - 1; p++) out[n++] = *p;
    out[n] = 0;
}

static void itoa_into(int32_t v, char *out)
{
    char t[12], *p = t + 11;
    *p = 0;
    do *--p = (char)('0' + v % 10); while ((v /= 10) && p > t);
    for (int32_t i = 0; (out[i] = p[i]); i++) {}
}

/* --- screen ------------------------------------------------------------------ */

static void show_off(void)
{
    ui_set(ring, P_VALUE, 0);
    ui_set_text(title, P_TEXT, "Twist me onto a shirt");
    ui_set_text(line, P_TEXT, "Clippy");
    ui_set_text(reply, P_TEXT, "");
}

static void show_garment(void)
{
    /* The driver writes: "Clippy pod. Locked on a garment. Wearing: <title> (<type>, <gsm> gsm, #<n> of <drop>). Story: <link>." */
    char name[48], meta[64];
    if (dev_describe(dev, desc, sizeof desc) <= 0 || !find(desc, "Locked on") || !find(desc, " gsm")) { show_off(); return; }
    between(desc, "Wearing: ", '(', name, sizeof name);
    between(desc, " (", ')', meta, sizeof meta);

    /* "Brand|Piece" -> two lines */
    char *bar = find(name, "|");
    if (bar) *bar = '\n';
    ui_set_text(title, P_TEXT, name);
    ui_set_text(line, P_TEXT, meta);

    gadget_reading_t r;
    if (dev_read(dev, &r, sizeof r) >= 4 && r.v[3] > 0) {
        int32_t pct = (int32_t)(r.v[2] * 100.f / r.v[3]);
        ui_animate(ring, P_VALUE, pct < 1 ? 1 : pct, 900, EASE_OUT);
    } else {
        ui_animate(ring, P_VALUE, 100, 900, EASE_OUT);       /* open run: full ring */
    }
}

static void ask(const char *what)
{
    if (buzz >= 0) { float ms = 18; dev_call(vib, buzz, &ms, sizeof ms, ""); }
    chat_send(what);
    ui_set_text(reply, P_TEXT, "...");
}

/* --- lifecycle --------------------------------------------------------------- */

GADGET_EXPORT(on_start) void on_start(void)
{
    int32_t w = sys_info(INFO_SCREEN_WIDTH), h = sys_info(INFO_SCREEN_HEIGHT);
    int32_t size = w < h ? w : h;
    ui_set(UI_ROOT, P_BG_COLOR, INK);

    ring = ui_create(W_ARC, UI_ROOT);
    ui_set(ring, P_WIDTH, size - 8);
    ui_set(ring, P_HEIGHT, size - 8);
    ui_set(ring, P_BG_START_ANGLE, 0);
    ui_set(ring, P_BG_END_ANGLE, 360);
    ui_set(ring, P_ROTATION, 270);
    ui_set(ring, P_MIN_VALUE, 0);
    ui_set(ring, P_MAX_VALUE, 100);
    ui_set(ring, P_ARC_COLOR, 0x22242E);
    ui_set(ring, P_ARC_WIDTH, 10);
    ui_style(ring, PART_INDICATOR, P_ARC_COLOR, ORANGE);
    ui_style(ring, PART_INDICATOR, P_ARC_WIDTH, 10);
    ui_style(ring, PART_INDICATOR, P_ARC_ROUNDED, 1);
    ui_align(ring, ALIGN_CENTER, 0, 0);

    title = ui_create(W_LABEL, UI_ROOT);
    ui_set(title, P_WIDTH, size * 7 / 10);
    ui_set(title, P_TEXT_FONT, FONT_20);
    ui_set(title, P_TEXT_COLOR, BONE);
    ui_set(title, P_TEXT_ALIGN, TEXT_ALIGN_CENTER);
    ui_set(title, P_LONG_MODE, LONG_WRAP);
    ui_align(title, ALIGN_CENTER, 0, -22);

    line = ui_create(W_LABEL, UI_ROOT);
    ui_set(line, P_TEXT_FONT, FONT_14);
    ui_set(line, P_TEXT_COLOR, ORANGE);
    ui_align(line, ALIGN_CENTER, 0, 22);

    reply = ui_create(W_LABEL, UI_ROOT);
    ui_set(reply, P_WIDTH, size * 6 / 10);
    ui_set(reply, P_TEXT_FONT, FONT_14);
    ui_set(reply, P_TEXT_COLOR, MUTED);
    ui_set(reply, P_TEXT_ALIGN, TEXT_ALIGN_CENTER);
    ui_set(reply, P_LONG_MODE, LONG_WRAP);
    ui_align(reply, ALIGN_CENTER, 0, 56);

    muse_talk_key(1);                         /* the top cap stays Muse's push-to-talk */

    dev = dev_find("garment");
    vib = dev_find("vibration");
    if (vib >= 0) buzz = dev_action(vib, "buzz");
    if (dev < 0) {
        ui_set_text(title, P_TEXT, "No Clippy driver");
        ui_set_text(line, P_TEXT, "flash the Clippy firmware");
        return;
    }
    ev_locked = dev_event(dev, "locked");
    ev_unlocked = dev_event(dev, "unlocked");
    ev_wearing = dev_event(dev, "wearing");
    ev_touch = dev_event(dev, "touch");
    ev_double = dev_event(dev, "double_touch");
    ev_long = dev_event(dev, "long_touch");
    dev_open(dev, 0);                          /* events only */
    chat_open();

    gadget_reading_t r;
    if (dev_read(dev, &r, sizeof r) > 0 && r.v[0] > 0.5f) show_garment();
    else show_off();
}

GADGET_EXPORT(on_event) void on_event(int32_t type, int32_t a, int32_t b)
{
    if (type == EV_DEV_EVENT && a == dev) {
        if (b == ev_locked || b == ev_wearing) show_garment();
        else if (b == ev_unlocked) show_off();
        else if (b == ev_touch) ask("Tell me the story of the piece I'm wearing, in two sentences. Use garment.passport.");
        else if (b == ev_double) ask("Log today's fit in my outfit diary: the piece I'm wearing (garment.passport), the date and the weather.");
        else if (b == ev_long) ask("How do I wash and care for what I'm wearing? Use garment.passport. Keep it short.");
        return;
    }
    if (type == EV_CHAT && (a == CHAT_MESSAGE || a == CHAT_TEXT || a == CHAT_DONE)) {
        if (chat_info(b, CHAT_INFO_ROLE) != ROLE_MUSE) return;   /* only Muse's words */
        if (a == CHAT_MESSAGE) watching = b;          /* a new reply takes over the screen */
        else if (watching && b != watching) return;   /* late text from an older reply */
        int32_t n = chat_text(b, 0, buf, sizeof buf);
        if (n > 0) ui_set_text(reply, P_TEXT, buf);
        if (a == CHAT_DONE) watching = 0;
        return;
    }
    if (type == EV_DONE && b < 0) {
        char e[24] = "couldn't reach Muse ";
        itoa_into(-b, e + 20);
        ui_set_text(reply, P_TEXT, e);
    }
}

GADGET_EXPORT(on_stop) void on_stop(int32_t reason)
{
    (void)reason;
    if (dev >= 0) dev_close(dev);
    chat_close();
}
