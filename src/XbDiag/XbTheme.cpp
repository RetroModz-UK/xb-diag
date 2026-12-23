// XbTheme.cpp
// RetroModz look for XB-Diag.
//
// Every screen draws through the shared helpers in DiagCommon.cpp, so the whole
// program is restyled from here:
//   Theme_FillRectGrad  rectangles, with the old blue palette mapped to the skin's
//   Theme_DrawText      smooth monospaced text (same metrics as the old 5x7 font)
//   Theme_DrawChrome    page header and button hints
//   Theme_DrawMenu      the tile menu
//
// Fixed-function D3D8 only. If the two textures are missing, Theme_Ready() is
// false and the callers fall back to the original drawing code.
//
// Based on XbDiag, Copyright (c) 2026 Darkone83, MIT License. See LICENSE.

#include "XbThemePlatform.h"
#include "XbThemeAtlas.h"

bool g_themeRaw = false;            // true while drawing test patterns: no colour mapping

static LPDIRECT3DTEXTURE8 s_font = NULL;
static LPDIRECT3DTEXTURE8 s_ui = NULL;
static bool s_tried = false;

static const DWORD TC_BG = 0xFF0F1213;
static const DWORD TC_TILE = 0xFF1B2125;
static const DWORD TC_TILE_ON = 0xFF232B30;
static const DWORD TC_LINE = 0xFF2A3135;
static const DWORD TC_GREEN = 0xFF6CC93A;
static const DWORD TC_WHITE = 0xFFFFFFFF;
static const DWORD TC_TEXT = 0xFFC3CCD0;
static const DWORD TC_MUTED = 0xFF8A9499;

bool Theme_Ready()
{
    if (!s_tried)
    {
        int w = 0, h = 0;
        s_tried = true;
        s_font = DiagLoadDDS("D:\\tex\\xdfont.dds", w, h);
        s_ui = DiagLoadDDS("D:\\tex\\xdui.dds", w, h);
    }
    return s_font != NULL && s_ui != NULL;
}

// ---------------------------------------------------------------------------
// Colours: old palette -> skin palette
// ---------------------------------------------------------------------------

struct ColPair { DWORD from, to; };
static const ColPair k_map[] =
{
    { 0x0A0A1A, 0x0F1213 },     // COL_BG
    { 0xDCDCDC, 0xDDE3E5 },     // COL_WHITE
    { 0x50DCFF, 0xFFFFFF },     // COL_CYAN    values
    { 0xFFDC3C, 0x6CC93A },     // COL_YELLOW  headings
    { 0x828296, 0x8A9499 },     // COL_GRAY    labels
    { 0x50DC64, 0x6CC93A },     // COL_GREEN
    { 0xDC3C3C, 0xF0554A },     // COL_RED
    { 0xFFA028, 0xF5A524 },     // COL_ORANGE
    { 0x3250A0, 0x2F373C },     // COL_BORDER
    { 0x1E376E, 0x27323A },     // COL_SEL_BAR
    { 0x12234B, 0x202A30 },     // COL_SEL_BAR2
    { 0x46465A, 0x707A7F },     // COL_DIM
    { 0x508CFF, 0x6CC93A },     // selection stripe
    { 0x3CB4FF, 0x6CC93A }, { 0x1450A0, 0x3F8420 },     // progress bars
    { 0x3CA0FF, 0x6CC93A }, { 0x1E5AB4, 0x3F8420 },
    { 0x2878DC, 0x6CC93A },
    { 0x008CDC, 0x4A555B },     // dialog frame
    { 0x1E50A0, 0x3F8420 },     // selected key / port
    { 0x2850A0, 0x33502A }, { 0x14326E, 0x283D22 },     // selected test
};

// text = true for lettering. Lettering keeps enough contrast to read on a TV, and fills
// keep amber apart from green (the memory test uses both).
DWORD Theme_Colour(DWORD c, bool text)
{
    if (g_themeRaw) return c;
    DWORD rgb = c & 0xFFFFFF, a = c & 0xFF000000;
    if (!text)
    {
        if (rgb == 0xFFDC3C) return a | 0xF2C037;
        if (rgb == 0x50DCFF || rgb == 0x00C8FF) return a | 0x6CC93A;
    }
    for (int i = 0; i < (int)(sizeof(k_map) / sizeof(k_map[0])); ++i)
        if (k_map[i].from == rgb) return a | k_map[i].to;

    // Rectangles are drawn opaque, so a see-through colour is mixed with the background here.
    DWORD al = c >> 24;
    if (!text && al > 0 && al < 255)
    {
        DWORD m = 0;
        for (int sh = 0; sh < 24; sh += 8)
            m |= ((((rgb >> sh) & 255) * al + ((TC_BG >> sh) & 255) * (255 - al)) / 255) << sh;
        return 0xFF000000 | m;
    }

    int r = (int)(rgb >> 16), g = (int)((rgb >> 8) & 255), b = (int)(rgb & 255);
    // Dark navy panels, grid lines and dim blue-greys become the skin's charcoal.
    if (b > r + 5 && b >= g && b <= 110 && g <= b - b / 5)
    {
        int l = (r + g + b) / 3;
        l = (l * 11) / 20 + (text ? 78 : 10);
        if (l > 60 && !text) l = 60;
        return a | ((DWORD)(l - 2) << 16) | ((DWORD)(l + 1) << 8) | (DWORD)(l + 3);
    }
    return c;
}

// ---------------------------------------------------------------------------
// Textured quads. Positions are in real pixels.
// ---------------------------------------------------------------------------

struct TV { float x, y, z, rhw; DWORD c; float u, v; };
static const int MAXQ = 64;
static TV  s_v[MAXQ * 4];
static int s_n = 0;
static LPDIRECT3DTEXTURE8 s_tex = NULL;

static void Flush()
{
    if (s_n == 0) return;
    TH_BeginTextured(s_tex);
    TH_DrawQuads(s_v, s_n, sizeof(TV));
    TH_EndTextured();
    s_n = 0;
}

static void Begin(LPDIRECT3DTEXTURE8 t) { s_tex = t; s_n = 0; }

static void Quad(float x, float y, float w, float h, float tx, float ty, float tw, float th, DWORD c)
{
    if (s_n == MAXQ) Flush();
    TV* v = s_v + s_n * 4;
    float x0 = x - 0.5f, y0 = y - 0.5f, x1 = x0 + w, y1 = y0 + h;    // texel centres on pixel centres
    const float k = 1.f / 512.f;
    float u0 = tx * k, v0 = ty * k, u1 = (tx + tw) * k, v1 = (ty + th) * k;
    for (int i = 0; i < 4; ++i) { v[i].z = 0.f; v[i].rhw = 1.f; v[i].c = c; }
    v[0].x = x0; v[0].y = y0; v[0].u = u0; v[0].v = v0;
    v[1].x = x1; v[1].y = y0; v[1].u = u1; v[1].v = v0;
    v[2].x = x1; v[2].y = y1; v[2].u = u1; v[2].v = v1;
    v[3].x = x0; v[3].y = y1; v[3].u = u0; v[3].v = v1;
    ++s_n;
}

static float Snap(float v) { return (float)Ftoi(v); }

// ---------------------------------------------------------------------------
// Rectangles (design units, like the original helpers)
// ---------------------------------------------------------------------------

void Theme_FillRectGrad(float x0, float y0, float x1, float y1, DWORD cTop, DWORD cBot)
{
    TH_Rect(SX(x0), SY(y0), SX(x1), SY(y1), Theme_Colour(cTop, false), Theme_Colour(cBot, false));
}

// ---------------------------------------------------------------------------
// Monospaced text. x,y = top left of the capitals, advance = Font_GetAdvance() * scale,
// exactly as the 5x7 font measured, so no screen layout moves.
// ---------------------------------------------------------------------------

void Theme_DrawText(float x, float y, const char* s, float scale, DWORD colour)
{
    if (!s) return;
    float ss = SS(scale);
    float em = 10.f * ss;
    int   fi = k_monoCount - 1;
    for (int i = 0; i < k_monoCount; ++i)
        if ((float)k_mono[i].em >= em - 0.3f) { fi = i; break; }
    const ThMono& f = k_mono[fi];
    float k = em / (float)f.em;
    if (k > 0.94f && k < 1.06f) k = 1.f;           // native size: draw 1:1 and sharp
    DWORD c = Theme_Colour(colour, true);
    if ((c >> 24) == 0) return;

    float px = SX(x);
    float top = Snap(SY(y) + 7.f * ss) - (float)f.base * k;
    float adv = Font_GetAdvance() * ss;
    Begin(s_font);
    for (; *s; ++s, px += adv)
    {
        bool dash = false;
        int g = (unsigned char)*s - 32;
        if (g == 0xE2 - 32 && (unsigned char)s[1] == 0x80) { dash = true; px += adv; g = '-' - 32; }    // UTF-8 dash
        else if (g <= 0 || g >= 95) continue;
        Quad(k == 1.f ? Snap(px) - 1.f : px - k, top, (float)f.cw * k, (float)f.ch * k,
            (float)(f.x + (g % f.cols) * f.cw), (float)(f.y + (g / f.cols) * f.ch), (float)f.cw, (float)f.ch, c);
        if (dash) { if (s[2]) s += 2; else ++s; px += adv; }
    }
    Flush();
}

// ---------------------------------------------------------------------------
// Proportional text and shapes, in pixels
// ---------------------------------------------------------------------------

static int PickSans(float em)
{
    for (int i = 0; i < k_sansCount; ++i)
        if ((float)k_sansEm[i] >= em - 0.6f) return i;
    return k_sansCount - 1;
}

static float SansWidth(const char* s, float em)
{
    int f = PickSans(em);
    float w = 0.f;
    for (; *s; ++s)
    {
        int g = (unsigned char)*s - 32;
        if (g >= 0 && g < 95) w += k_sans[f][g].adv;
    }
    return w * em / (float)k_sansEm[f];
}

// base = baseline
static float Sans(float x, float base, const char* s, float em, DWORD c)
{
    int f = PickSans(em);
    float k = em / (float)k_sansEm[f];
    bool native = k > 0.96f && k < 1.04f;
    float gk = native ? 1.f : k;
    base = Snap(base);
    Begin(s_ui);
    for (; *s; ++s)
    {
        int g = (unsigned char)*s - 32;
        if (g < 0 || g >= 95) continue;
        const ThGlyph& q = k_sans[f][g];
        if (q.w)
            Quad((native ? Snap(x) : x) + (float)q.ox * gk, base + (float)q.oy * gk, (float)q.w * gk, (float)q.h * gk,
                (float)q.x, (float)q.y, (float)q.w, (float)q.h, c);
        x += q.adv * k;
    }
    Flush();
    return x;
}

static void Shape(float x, float y, float w, float h, const ThShape& s, DWORD c)
{
    Quad(Snap(x), Snap(y), Snap(w), Snap(h), (float)s.x, (float)s.y, (float)s.w, (float)s.h, c);
}

// Nine-slice rounded box from a fill or ring shape.
static void Box(float x, float y, float w, float h, const ThShape& s, float corner, DWORD c)
{
    x = Snap(x); y = Snap(y); w = Snap(w); h = Snap(h); corner = Snap(corner);
    float t = (float)(s.w / 2 - 1), mid = (float)s.w - 2.f * t;
    float px[4] = { x, x + corner, x + w - corner, x + w };
    float py[4] = { y, y + corner, y + h - corner, y + h };
    float tx[4] = { 0.f, t, t + mid, (float)s.w };
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 3; ++i)
            Quad(px[i], py[j], px[i + 1] - px[i], py[j + 1] - py[j],
                (float)s.x + (i == 1 ? t + 0.5f : tx[i]), (float)s.y + (j == 1 ? t + 0.5f : tx[j]),
                i == 1 ? 1.f : t, j == 1 ? 1.f : t, c);
}

static bool Large() { return SS(1.f) > 1.2f; }

// ---------------------------------------------------------------------------
// Page chrome
// ---------------------------------------------------------------------------

static bool Same(const char* a, const char* b, int n)
{
    for (int i = 0; i < n; ++i) if (a[i] != b[i]) return false;
    return b[n] == '\0';
}

// "HDD INFO" -> "HDD Info". Titles that already have lower case are left alone.
static void NiceTitle(const char* in, char* out, int len)
{
    static const char* keep[] = { "HDD", "EEPROM", "RAM", "CPU", "GPU", "FTP", "DVD", "SMART", "BIOS", "TSOP",
                                  "NTSC", "PAL", "ATA", "SSD", "MU", "ID", "XB-DIAG", "LCD", "A/V", "NV2A", "USB" };
    bool lower = false;
    for (const char* p = in; *p; ++p) if (*p >= 'a' && *p <= 'z') lower = true;
    int o = 0;
    while (*in && o < len - 1)
    {
        if (*in == ' ') { if (o == 0 || out[o - 1] != ' ') out[o++] = ' '; ++in; continue; }
        int n = 0;
        while (in[n] && in[n] != ' ') ++n;
        bool as_is = lower;
        for (int i = 0; i < (int)(sizeof(keep) / sizeof(keep[0])); ++i) if (Same(in, keep[i], n)) as_is = true;
        bool smb = !as_is && Same(in, "SMBUS", n);
        for (int i = 0; i < n && o < len - 1; ++i)
        {
            char ch = in[i];
            if (!as_is && i > (smb ? 2 : 0) && ch >= 'A' && ch <= 'Z') ch = (char)(ch + 32);
            out[o++] = ch;
        }
        in += n;
    }
    out[o] = '\0';
}

static float Max(float a, float b) { return a > b ? a : b; }

// Draws "[A] Select   [Start] Exit" as coloured buttons. measure = return the width only.
static float Hints(const char* h, float x, float cy, float k, bool measure)
{
    const float ss = SS(1.f) * k;
    const float em = 12.f * ss, d = Snap(16.f * ss), gap = 13.f * ss, pad = 5.f * ss;
    const float base = cy + em * 0.36f;
    const ThShape& disc = Large() ? SH_DISCL : SH_DISCS;
    float start = x;
    char buf[64];
    while (*h)
    {
        while (*h == ' ') ++h;
        if (!*h) break;
        int n = 0;
        if (*h == '[')
        {
            ++h;
            while (*h && *h != ']') { if (n < 63) buf[n++] = *h; ++h; }
            if (*h) ++h;
            buf[n] = '\0';
            DWORD fill = 0xFF343E44, ink = TC_WHITE;
            if (n == 1)
            {
                if (buf[0] == 'A') { fill = TC_GREEN; ink = TC_BG; }
                if (buf[0] == 'B') { fill = 0xFFE5484D; ink = TC_WHITE; }
                if (buf[0] == 'X') { fill = 0xFF3B8BE0; ink = TC_WHITE; }
                if (buf[0] == 'Y') { fill = 0xFFF2C037; ink = TC_BG; }
            }
            float tw = SansWidth(buf, em * 0.88f);
            float w = n == 1 ? d : tw + pad * 2.f;
            if (w < d) w = d;
            w = Snap(w);
            if (!measure)
            {
                float y = Snap(cy - d * 0.5f), hx = Snap(x), half = Snap(d * 0.5f), t = (float)disc.w * 0.5f;
                Begin(s_ui);
                Quad(hx, y, half, d, (float)disc.x, (float)disc.y, t, (float)disc.h, fill);
                if (w > half * 2.f)
                    Quad(hx + half, y, w - half * 2.f, d, (float)disc.x + t - 0.5f, (float)disc.y, 1.f, (float)disc.h, fill);
                Quad(hx + w - half, y, half, d, (float)disc.x + t, (float)disc.y, t, (float)disc.h, fill);
                Flush();
                Sans(hx + (w - tw) * 0.5f, cy + em * 0.33f, buf, em * 0.88f, ink);
            }
            x += w + 5.f * ss;
        }
        else
        {
            while (*h && *h != '[' && !(h[0] == ' ' && h[1] == ' ')) { if (n < 63) buf[n++] = *h; ++h; }
            while (n > 0 && buf[n - 1] == ' ') --n;
            buf[n] = '\0';
            if (!measure) Sans(x, base, buf, em, TC_TEXT);
            x += SansWidth(buf, em) + gap;
        }
    }
    return x - start;
}

static void Chrome(const char* title, const char* right, const char* hints, bool menu)
{
    TH_Clear(TC_BG);
    const float ss = SS(1.f);
    const float left = SX(Max(g_marginL, LM)), rgt = SX(SW - Max(g_marginR, LM));
    const float topB = SY(g_marginT), cy = SY(g_marginT - TOP_BAR_H * 0.5f + 3.f);
    const bool  big = Large();

    // Z mark, then the title
    const ThShape& z = big ? SH_ZL : SH_ZS;
    float zh = Snap(32.f * ss), zw = Snap(zh * (float)z.w / (float)z.h);
    Begin(s_ui);
    Shape(left, cy - zh * 0.5f, zw, zh, z, TC_WHITE);
    float rx = rgt;
    if (menu)
    {
        const ThShape& w = big ? SH_WORDL : SH_WORDS;
        float wh = Snap(28.f * ss), ww = Snap(wh * (float)w.w / (float)w.h);
        rx -= ww;
        Shape(rx, cy - wh * 0.5f, ww, wh, w, TC_WHITE);
    }
    Flush();

    char nice[96];
    NiceTitle(title, nice, sizeof(nice));
    float tx = left + zw + 10.f * ss, em = 22.f * ss;
    float rw = menu ? rgt - rx : SansWidth(right, 12.f * ss);
    float room = rgt - rw - 14.f * ss - tx, tw = SansWidth(nice, em);
    if (tw > room && tw > 0.f) em *= room / tw;
    float tend = Sans(tx, cy + em * 0.36f, nice, em, TC_WHITE);
    if (menu) Sans(tend + 9.f * ss, cy + em * 0.36f, right, 12.f * ss, TC_MUTED);
    else      Sans(rgt - rw, cy + 12.f * ss * 0.36f, right, 12.f * ss, TC_MUTED);

    if (!menu) TH_Rect(left, Snap(topB) - 1.f, rgt, Snap(topB), TC_LINE, TC_LINE);

    // Button hints, with the video mode on the right
    float by = SY(g_marginB + BOT_BAR_H * 0.5f - 4.f);
    float vw = SansWidth(g_videoModeStr, 12.f * ss);
    Sans(rgt - vw, by + 12.f * ss * 0.36f, g_videoModeStr, 12.f * ss, TC_MUTED);
    float avail = rgt - vw - 10.f * ss - left, hw = Hints(hints, left, by, 1.f, true), k = 1.f;
    if (hw > avail && hw > 0.f) k = avail / hw;
    Hints(hints, left, by, k, false);
}

void Theme_DrawChrome(const char* title, const char* hints)
{
    Chrome(title, "XB-Diag", hints, false);
}

// ---------------------------------------------------------------------------
// Main menu: 4 x 3 tiles
// ---------------------------------------------------------------------------

static const char* k_tile[12] = { "System info", "Memory test", "SMBus scan", "Temperatures", "EEPROM", "Video info",
                                  "Hard drive", "Controllers", "Stress test", "File explorer", "About", "Exit" };
static const char* k_tileDesc[12] =
{
    "Everything in this Xbox: CPU, board, RAM, video and storage",
    "Tests free memory and points to the bad bank",
    "Finds and decodes every chip on the SMBus",
    "Live CPU and board temperatures with a history graph",
    "Serial, region, keys and MAC. View, back up and repair",
    "Encoder, AV pack, resolution, test patterns and mode test",
    "Model, SMART health, partitions and speed test",
    "Buttons, sticks, triggers, rumble and memory units",
    "Loads the CPU, RAM and GPU while watching the heat",
    "Browse, copy and edit files, and turn on the FTP server",
    "Version and credits",
    "Back to the dashboard",
};

// Grid movement. dpad = BTN_DPAD_* bits newly pressed this frame.
int Theme_MenuMove(int sel, WORD dpad)
{
    int c = sel % 4, r = sel / 4;
    if (dpad & BTN_DPAD_LEFT)  c = (c + 3) % 4;
    if (dpad & BTN_DPAD_RIGHT) c = (c + 1) % 4;
    if (dpad & BTN_DPAD_UP)    r = (r + 2) % 3;
    if (dpad & BTN_DPAD_DOWN)  r = (r + 1) % 3;
    return r * 4 + c;
}

void Theme_DrawMenu(int sel, const char* version)
{
    Chrome("XB-Diag", version, "[A] Select    [Black] Screen size    [Start] Exit to dashboard", true);
    const float ss = SS(1.f);
    const bool  big = Large();
    const float x0 = SX(Max(g_marginL, LM)), x1 = SX(SW - Max(g_marginR, LM));
    const float y0 = SY(g_marginT + 8.f), y1 = SY(g_marginB - 34.f);
    const float gap = 9.f * ss;
    const float w = (x1 - x0 - gap * 3.f) / 4.f, h = (y1 - y0 - gap * 2.f) / 3.f;
    const float corner = (big ? 12.f * ss / 1.5f : 8.f);
    for (int i = 0; i < 12; ++i)
    {
        float x = x0 + (float)(i % 4) * (w + gap), y = y0 + (float)(i / 4) * (h + gap);
        bool  on = i == sel;
        Begin(s_ui);
        Box(x, y, w, h, big ? SH_FILLL : SH_FILLS, corner, on ? TC_TILE_ON : TC_TILE);
        if (on) Box(x, y, w, h, big ? SH_RINGL : SH_RINGS, corner, TC_GREEN);
        float ic = Snap(24.f * ss);
        Shape(x + 12.f * ss, y + 13.f * ss, ic, ic, big ? k_iconsL[i] : k_iconsS[i], on ? TC_GREEN : TC_TEXT);
        Flush();
        Sans(x + 12.f * ss, y + h - 14.f * ss, k_tile[i], 14.f * ss, on ? TC_WHITE : TC_TEXT);
    }
    Sans(x0 + 2.f * ss, SY(g_marginB - 11.f), k_tileDesc[sel], 14.f * ss, TC_MUTED);
}
