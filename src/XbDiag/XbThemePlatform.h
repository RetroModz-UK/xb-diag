#pragma once
// XbThemePlatform.h - the few D3D calls XbTheme.cpp needs.
#include "DiagCommon.h"
#include "font.h"
#include "input.h"
#include "XbTheme.h"

inline void TH_Clear(DWORD c) { g_pDevice->Clear(0, NULL, D3DCLEAR_TARGET, c, 1.f, 0); }

inline void TH_Rect(float x0, float y0, float x1, float y1, DWORD t, DWORD b)
{
    DV v[4] = { { x0, y0, 0.f, 1.f, t }, { x1, y0, 0.f, 1.f, t }, { x0, y1, 0.f, 1.f, b }, { x1, y1, 0.f, 1.f, b } };
    g_pDevice->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
    g_pDevice->SetTexture(0, NULL);
    g_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DV));
}

inline void TH_BeginTextured(LPDIRECT3DTEXTURE8 tex)
{
    g_pDevice->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    g_pDevice->SetTexture(0, tex);
    g_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    g_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    g_pDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    g_pDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    g_pDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTEXF_NONE);
}

inline void TH_DrawQuads(const void* v, int quads, int stride)
{
    g_pDevice->DrawPrimitiveUP(D3DPT_QUADLIST, quads, v, stride);
}

inline void TH_EndTextured()
{
    g_pDevice->SetTexture(0, NULL);
    g_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
}
