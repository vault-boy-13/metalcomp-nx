/* Exact signed BT.601 expansion and 8:15 nearest projection for scanout.
 * XFB memory keeps the original packed YUYV, including its stride/padding. */
typedef struct { int32x4_t lo,hi; } XfbWide;
static inline XfbWide xfb_product(int16x8_t a,int coefficient) {
    return (XfbWide){vmull_n_s16(vget_low_s16(a),coefficient),vmull_n_s16(vget_high_s16(a),coefficient)};
}
static inline XfbWide xfb_sum(XfbWide a,XfbWide b) {
    return (XfbWide){vaddq_s32(a.lo,b.lo),vaddq_s32(a.hi,b.hi)};
}
static inline uint8x8_t xfb_channel(XfbWide luma,XfbWide chroma) {
    const XfbWide v=xfb_sum(luma,chroma);
    return vqmovn_u16(vcombine_u16(vqshrun_n_s32(v.lo,8),vqshrun_n_s32(v.hi,8)));
}
static inline uint8x16_t xfb_even_odd(uint8x8_t even,uint8x8_t odd) {
    const uint8x8x2_t out=vzip_u8(even,odd);
    return vcombine_u8(out.val[0],out.val[1]);
}
static inline uint8x16x4_t xfb_expand16(uint8x8x4_t yuyv){
    const int16x8_t biasY=vdupq_n_s16(16),biasC=vdupq_n_s16(128);
    const int32x4_t round=vdupq_n_s32(128);
    const XfbWide add_round={round,round};
    const int16x8_t u=vsubq_s16(vreinterpretq_s16_u16(vmovl_u8(yuyv.val[1])),biasC);
    const int16x8_t v=vsubq_s16(vreinterpretq_s16_u16(vmovl_u8(yuyv.val[3])),biasC);
    const XfbWide r=xfb_product(v,409),g=xfb_sum(xfb_product(u,-100),xfb_product(v,-208)),b=xfb_product(u,516);
    const XfbWide y0=xfb_sum(xfb_product(vsubq_s16(vreinterpretq_s16_u16(vmovl_u8(yuyv.val[0])),biasY),298),add_round);
    const XfbWide y1=xfb_sum(xfb_product(vsubq_s16(vreinterpretq_s16_u16(vmovl_u8(yuyv.val[2])),biasY),298),add_round);
    return (uint8x16x4_t){{xfb_even_odd(xfb_channel(y0,r),xfb_channel(y1,r)),
                           xfb_even_odd(xfb_channel(y0,g),xfb_channel(y1,g)),
                           xfb_even_odd(xfb_channel(y0,b),xfb_channel(y1,b)),vdupq_n_u8(255)}};
}
static void expand_xfb_row(const u8 *src,u32 *dst,unsigned w) {
    unsigned x=0;
    for(;x+16<=w;x+=16,src+=32)vst4q_u8((u8*)(dst+x),xfb_expand16(vld4_u8(src)));
    for(;x<w;x+=2,src+=4){
        yuv_rgb(src[0],src[1],src[3],(u8*)&dst[x]);
        yuv_rgb(src[2],src[1],src[3],(u8*)&dst[x+1]);
    }
}

/* floor(x*512/960) = 8*g + floor(8*i/15) for x=15*g+i.
 * 64 groups consumed exactly; output group tail writes 12, never 16 bytes. */
static void xfb_scale_512_960(const u32 *expanded,u32 *scaled) {
    _Alignas(16) static const u8 offsets[4][16]={
        {0,1,2,3,0,1,2,3,4,5,6,7,4,5,6,7},
        {8,9,10,11,8,9,10,11,12,13,14,15,12,13,14,15},
        {16,17,18,19,16,17,18,19,20,21,22,23,20,21,22,23},
        {24,25,26,27,24,25,26,27,28,29,30,31,255,255,255,255},
    };
    const uint8x16_t a=vld1q_u8(offsets[0]),b=vld1q_u8(offsets[1]),
                     c=vld1q_u8(offsets[2]),d=vld1q_u8(offsets[3]);
    for(unsigned i=0;i<64;++i,expanded+=8,scaled+=15){
        const uint8x16x2_t p={{vld1q_u8((const u8*)expanded),vld1q_u8((const u8*)(expanded+4))}};
        vst1q_u8((u8*)scaled,vqtbl2q_u8(p,a));
        vst1q_u8((u8*)(scaled+4),vqtbl2q_u8(p,b));
        vst1q_u8((u8*)(scaled+8),vqtbl2q_u8(p,c));
        const uint8x16_t tail=vqtbl2q_u8(p,d);
        vst1_u8((u8*)(scaled+12),vget_low_u8(tail));
        vst1q_lane_u32(scaled+14,vreinterpretq_u32_u8(tail),2);
    }
}

/* One 8->15 group = {0,0,1,1,2,2,3,3,4,4,5,5,6,6,7}. Use real
 * RGBA pixels in lanes; the final store is exactly three pixels, never four. */
static inline void xfb_store15(u32 *a,u32 *b,uint32x4_t lo,uint32x4_t hi){
    const uint32x4_t p0=vzip1q_u32(lo,lo),p1=vzip2q_u32(lo,lo);
    const uint32x4_t p2=vzip1q_u32(hi,hi),p3=vzip2q_u32(hi,hi);
    vst1q_u32(a,p0);vst1q_u32(a+4,p1);vst1q_u32(a+8,p2);
    vst1_u32(a+12,vget_low_u32(p3));vst1q_lane_u32(a+14,p3,2);
    if(b){
        vst1q_u32(b,p0);vst1q_u32(b+4,p1);vst1q_u32(b+8,p2);
        vst1_u32(b+12,vget_low_u32(p3));vst1q_lane_u32(b+14,p3,2);
    }
}
static inline void xfb_rgba8_to15(u32 *a,u32 *b,uint8x16_t rg,uint8x16_t ba){
    const uint16x8_t rg16=vreinterpretq_u16_u8(rg),ba16=vreinterpretq_u16_u8(ba);
    xfb_store15(a,b,vreinterpretq_u32_u16(vzip1q_u16(rg16,ba16)),
                    vreinterpretq_u32_u16(vzip2q_u16(rg16,ba16)));
}
/* floor(y*464/720)==i on [ceil(i*720/464),ceil((i+1)*720/464)).
 * One source row writes one/two destination rows directly. No expanded
 * row, scaled row or re-reading uncached destination for repeated rows. */
static void xfb_project_fused_512(const u8 *xfb,unsigned stride,u32 *viewport,unsigned pitch){
    unsigned first=0;
    for(unsigned y=0;y<464u;++y){
        const unsigned end=((y+1u)*720u+463u)/464u;
        u32 *a=viewport+first*pitch;
        u32 *b=end-first==2u?a+pitch:NULL;
        const u8 *src=xfb+y*stride;
        for(unsigned x=0;x<512u;x+=16u){
            const uint8x16x4_t c=xfb_expand16(vld4_u8(src));
            xfb_rgba8_to15(a,b,vzip1q_u8(c.val[0],c.val[1]),vzip1q_u8(c.val[2],c.val[3]));
            xfb_rgba8_to15(a+15,b?b+15:NULL,vzip2q_u8(c.val[0],c.val[1]),vzip2q_u8(c.val[2],c.val[3]));
            src+=32u;a+=30u;if(b)b+=30u;
        }
        first=end;
    }
}
