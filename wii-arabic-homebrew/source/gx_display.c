/*
 * gx_display.c — libogc GX / VIDEO 2D Display Helper for Nintendo Wii
 * Part of Wii Arabic Kit
 */

#include "gx_display.h"

#ifdef __wii__
#include <gccore.h>
#include <malloc.h>
#include <string.h>

#define DEFAULT_FIFO_SIZE (256 * 1024)

static GXRModeObj *rmode = NULL;
static void *frameBuffer[2] = { NULL, NULL };
static int fb = 0;
static void *gp_fifo = NULL;

static void unpack_rgba(uint32_t rgba, u8 *r, u8 *g, u8 *b, u8 *a) {
    *r = (u8)((rgba >> 24) & 0xFF);
    *g = (u8)((rgba >> 16) & 0xFF);
    *b = (u8)((rgba >> 8)  & 0xFF);
    *a = (u8)(rgba & 0xFF);
}

void wii_gx_init(void) {
    VIDEO_Init();
    rmode = VIDEO_GetPreferredMode(NULL);

    frameBuffer[0] = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
    frameBuffer[1] = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));

    VIDEO_Configure(rmode);
    VIDEO_SetNextFramebuffer(frameBuffer[fb]);
    VIDEO_SetBlack(FALSE);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    if (rmode->viTVMode & VI_NON_INTERLACE) VIDEO_WaitVSync();

    gp_fifo = memalign(32, DEFAULT_FIFO_SIZE);
    memset(gp_fifo, 0, DEFAULT_FIFO_SIZE);
    GX_Init(gp_fifo, DEFAULT_FIFO_SIZE);

    GXColor bg = { 15, 23, 42, 255 };
    GX_SetCopyClear(bg, 0x00FFFFFF);

    GX_SetViewport(0, 0, rmode->fbWidth, rmode->efbHeight, 0, 1);
    f32 yscale = GX_GetYScaleFactor(rmode->efbHeight, rmode->xfbHeight);
    u32 xfbHeight = GX_SetDispCopyYScale(yscale);
    GX_SetScissor(0, 0, rmode->fbWidth, rmode->efbHeight);
    GX_SetDispCopySrc(0, 0, rmode->fbWidth, rmode->efbHeight);
    GX_SetDispCopyDst(rmode->fbWidth, xfbHeight);
    GX_SetCopyFilter(rmode->aa, rmode->sample_pattern, GX_TRUE, rmode->vfilter);
    GX_SetFieldMode(rmode->field_rendering,
                    ((rmode->viHeight == 2 * rmode->xfbHeight) ? GX_ENABLE : GX_DISABLE));
    GX_SetPixelFmt(rmode->aa ? GX_PF_RGB565_Z16 : GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    GX_SetCullMode(GX_CULL_NONE);
    GX_CopyDisp(frameBuffer[fb], GX_TRUE);
    GX_SetDispCopyGamma(GX_GM_1_0);

    Mtx44 perspective;
    guOrtho(perspective, 0, 480, 0, 640, 0, 300);
    GX_LoadProjectionMtx(perspective, GX_ORTHOGRAPHIC);

    Mtx modelView;
    guMtxIdentity(modelView);
    guMtxTransApply(modelView, modelView, 0.0f, 0.0f, -10.0f);
    GX_LoadPosMtxImm(modelView, GX_PNMTX0);
    GX_SetCurrentMtx(GX_PNMTX0);

    GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GX_SetAlphaUpdate(GX_TRUE);
    GX_SetColorUpdate(GX_TRUE);
    GX_SetZMode(GX_FALSE, GX_LEQUAL, GX_TRUE);
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
}

void wii_gx_begin_frame(uint32_t clear_rgba) {
    u8 r, g, b, a;
    unpack_rgba(clear_rgba, &r, &g, &b, &a);
    GXColor bg = { r, g, b, a };
    GX_SetCopyClear(bg, 0x00FFFFFF);
    GX_SetViewport(0, 0, rmode->fbWidth, rmode->efbHeight, 0, 1);
    GX_InvVtxCache();
    GX_InvalidateTexAll();
}

void wii_gx_end_frame(void) {
    GX_DrawDone();
    fb ^= 1;
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GX_SetColorUpdate(GX_TRUE);
    GX_CopyDisp(frameBuffer[fb], GX_TRUE);
    VIDEO_SetNextFramebuffer(frameBuffer[fb]);
    VIDEO_Flush();
    VIDEO_WaitVSync();
}

void wii_gx_draw_rect(int x, int y, int w, int h, uint32_t rgba) {
    u8 r, g, b, a;
    unpack_rgba(rgba, &r, &g, &b, &a);

    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_S16, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetNumTexGens(0);
    GX_SetNumTevStages(1);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);

    GX_Begin(GX_QUADS, GX_VTXFMT0, 4);
    GX_Position2s16((s16)x, (s16)y);
    GX_Color4u8(r, g, b, a);
    GX_Position2s16((s16)(x + w), (s16)y);
    GX_Color4u8(r, g, b, a);
    GX_Position2s16((s16)(x + w), (s16)(y + h));
    GX_Color4u8(r, g, b, a);
    GX_Position2s16((s16)x, (s16)(y + h));
    GX_Color4u8(r, g, b, a);
    GX_End();
}

void wii_gx_draw_i8_glyph(
    uint8_t *tiled_i8_buf,
    int tex_w,
    int tex_h,
    int dst_x,
    int dst_y,
    int draw_w,
    int draw_h,
    uint32_t rgba_color
) {
    if (!tiled_i8_buf || draw_w <= 0 || draw_h <= 0) return;

    u8 r, g, b, a;
    unpack_rgba(rgba_color, &r, &g, &b, &a);

    GXTexObj texObj;
    GX_InitTexObj(&texObj, tiled_i8_buf, (u16)tex_w, (u16)tex_h,
                  GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GX_InitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, 0, 0, GX_ANISO_1);
    GX_LoadTexObj(&texObj, GX_TEXMAP0);

    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_S16, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    GX_SetNumTexGens(1);
    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GX_SetNumTevStages(1);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    /* Output vertex RGB tinted with texture intensity as alpha */
    GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    GX_SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GX_SetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

    f32 u1 = (f32)draw_w / (f32)tex_w;
    f32 v1 = (f32)draw_h / (f32)tex_h;

    GX_Begin(GX_QUADS, GX_VTXFMT0, 4);
    GX_Position2s16((s16)dst_x, (s16)dst_y);
    GX_Color4u8(r, g, b, a);
    GX_TexCoord2f32(0.0f, 0.0f);

    GX_Position2s16((s16)(dst_x + draw_w), (s16)dst_y);
    GX_Color4u8(r, g, b, a);
    GX_TexCoord2f32(u1, 0.0f);

    GX_Position2s16((s16)(dst_x + draw_w), (s16)(dst_y + draw_h));
    GX_Color4u8(r, g, b, a);
    GX_TexCoord2f32(u1, v1);

    GX_Position2s16((s16)dst_x, (s16)(dst_y + draw_h));
    GX_Color4u8(r, g, b, a);
    GX_TexCoord2f32(0.0f, v1);
    GX_End();
}

void wii_gx_shutdown(void) {
    GX_AbortFrame();
    if (gp_fifo) {
        free(gp_fifo);
        gp_fifo = NULL;
    }
}
#else
void wii_gx_init(void) {}
void wii_gx_begin_frame(uint32_t clear_rgba) { (void)clear_rgba; }
void wii_gx_end_frame(void) {}
void wii_gx_draw_rect(int x, int y, int w, int h, uint32_t rgba) {
    (void)x; (void)y; (void)w; (void)h; (void)rgba;
}
void wii_gx_draw_i8_glyph(uint8_t *b, int tw, int th, int dx, int dy, int dw, int dh, uint32_t c) {
    (void)b; (void)tw; (void)th; (void)dx; (void)dy; (void)dw; (void)dh; (void)c;
}
void wii_gx_shutdown(void) {}
#endif
