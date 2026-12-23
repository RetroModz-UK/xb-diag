#pragma once
// XbTheme.h - RetroModz look for XB-Diag. See XbTheme.cpp.
#include <xtl.h>

extern bool g_themeRaw;     // set while drawing colour bars so the pattern stays exact

bool  Theme_Ready();        // loads D:\tex\xdfont.dds and D:\tex\xdui.dds on first use
DWORD Theme_Colour(DWORD c, bool text);
void  Theme_FillRectGrad(float x0, float y0, float x1, float y1, DWORD cTop, DWORD cBot);
void  Theme_DrawText(float x, float y, const char* s, float scale, DWORD colour);
void  Theme_DrawChrome(const char* title, const char* hints);
void  Theme_DrawMenu(int sel, const char* version);
int   Theme_MenuMove(int sel, WORD dpad);
