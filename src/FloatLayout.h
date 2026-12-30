#pragma once
enum { FT_SLOTS=8, FT_WIDTH=208, FT_HEIGHT=32 };
enum { FX_CAP=16, FX_GLOW=32, FX_ARROW=33, FX_SLASH=34, FX_WARNING=35 };
typedef struct {float x,y,alpha,row,impactY,fxAge,fxStrength; unsigned fxMask; float side,axisX,axisY; unsigned tint;} FloatQuad;
#ifdef __cplusplus
extern "C"
#endif
int paintFloatAtlas(void *swap,const unsigned *pixels,int dirty,const FloatQuad *quads,int count);
