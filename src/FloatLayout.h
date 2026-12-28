#pragma once
enum { FT_SLOTS=8, FT_WIDTH=208, FT_HEIGHT=32 };
typedef struct {float x,y,alpha,row;} FloatQuad;
#ifdef __cplusplus
extern "C"
#endif
int paintFloatAtlas(void *swap,const unsigned *pixels,int dirty,const FloatQuad *quads,int count);
