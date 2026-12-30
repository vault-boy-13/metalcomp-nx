#pragma once
#include "gx/gx_internal.h"
typedef struct {
    float clip[4], color[2][4], tex[8][3];
} NXGXVertex;
void nx_gx_transform(NXGXVertex *out,const GXVertex *in,u32 count);
