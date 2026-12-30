#pragma once
/* GX color EFB copy into CPU-visible, tiled MEM1. Register and tile behavior
 * cross-checked against Dolphin BPStructs/BPMemory/TextureConversionShader;
 * this implementation is independent of its backend code. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    unsigned x,y,w,h,ew,eh,fmt,pe,step,top,last;
    unsigned bw,bh,tile,stride,cols,rows,weights[3];
    size_t span;
    bool intensity;
} NxEfbCopy;

static inline bool nx_efb_copy_plan(NxEfbCopy *p,unsigned x,unsigned y,unsigned w,unsigned h,
        unsigned ew,unsigned eh,unsigned ctrl,unsigned pe,unsigned stride,unsigned f0,unsigned f1) {
    const unsigned fmt=((ctrl>>4)&7u)|((ctrl&8u)?8u:0u), step=1u+((ctrl>>9)&1u);
    /* Depth, nonidentity gamma, and texture-copy field modes fail explicitly. */
    if(fmt>12 || pe>2 || (ctrl&~0x18A7Bu) || ew>1024 || eh>1024 ||
       x>=ew || y>=eh || w<step || h<step || w>ew-x || h>eh-y ||
       !stride || stride>0x7FE0 || stride%32) return false;
    const unsigned bw=fmt==0 || fmt==1 || fmt==2 || (fmt>=7 && fmt<=10) ? 8u : 4u;
    const unsigned bh=fmt==0 ? 8u : 4u, tile=fmt==6 ? 64u : 32u;
    const unsigned dw=w/step, dh=h/step, cols=(dw+bw-1)/bw, rows=(dh+bh-1)/bh;
    *p=(NxEfbCopy){.x=x,.y=y,.w=dw,.h=dh,.ew=ew,.eh=eh,.fmt=fmt,.pe=pe,.step=step,
                  .top=ctrl&1u ? y : 0,.last=ctrl&2u ? y+h-1u : eh-1u,
                  .bw=bw,.bh=bh,.tile=tile,.stride=stride,.cols=cols,.rows=rows,
                  .weights={(f0&63u)+((f0>>6)&63u),
                            ((f0>>12)&63u)+((f0>>18)&63u)+(f1&63u),
                            ((f1>>6)&63u)+((f1>>12)&63u)},
                  .span=(size_t)(rows-1)*stride+cols*tile,
                  .intensity=(ctrl&0x18000u)==0x18000u};
    return true;
}

static inline unsigned nx_copy_expand(unsigned c,unsigned shift) {
    return (c&(~0u<<shift)) | (c>>(8u-shift));
}
static inline unsigned nx_copy_pixel(const NxEfbCopy *p,const uint8_t *src,unsigned x,
        int y,unsigned k) {
    /* Filter taps are spaced by the scaled output step; clamp each source
     * texel. Keep a single truncation after the 2x2 box. */
    unsigned sum=0;
    for(unsigned dy=0;dy<p->step;dy++){
        int sy=y+(int)dy;
        unsigned yy=sy<(int)p->top?p->top:sy>(int)p->last?p->last:(unsigned)sy;
        for(unsigned dx=0;dx<p->step;dx++){
            unsigned xx=x+dx<p->ew?x+dx:p->ew-1u;
            sum+=src[((size_t)yy*p->ew+xx)*4+k];
        }
    }
    unsigned c=sum/(p->step*p->step);
    if(k==3 && p->pe!=1)return 255;
    if(p->pe==1)return nx_copy_expand(c,2);
    if(p->pe==2)return nx_copy_expand(c,k==1?2:3);
    return c;
}

static inline void nx_efb_copy_encode(const NxEfbCopy *p,uint8_t *dst,const uint8_t *src) {
    for(unsigned by=0;by<p->rows;by++)
        for(unsigned bx=0;bx<p->cols;bx++){
            uint8_t *b=dst+(size_t)by*p->stride+bx*p->tile;
            for(unsigned iy=0;iy<p->bh;iy++)for(unsigned ix=0;ix<p->bw;ix++){
                const unsigned x=p->x+(bx*p->bw+ix)*p->step;
                const int y=(int)(p->y+(by*p->bh+iy)*p->step);
                const unsigned i=iy*p->bw+ix;
                unsigned c[4];
                for(unsigned k=0;k<4;k++){
                    unsigned mid=nx_copy_pixel(p,src,x,y,k);
                    if(k<3){
                        unsigned sum=mid*p->weights[1];
                        if(p->weights[0])sum+=p->weights[0]*nx_copy_pixel(p,src,x,y-(int)p->step,k);
                        if(p->weights[2])sum+=p->weights[2]*nx_copy_pixel(p,src,x,y+(int)p->step,k);
                        mid=(sum>>6)&511u;
                        if(mid>255)mid=255;
                    }
                    c[k]=mid;
                }
                unsigned r=c[0],g=c[1],bl=c[2],a=c[3];
                unsigned gray=p->intensity?((66*r+129*g+25*bl+128)>>8)+16:r;
                unsigned val;
                switch(p->fmt){
                case 0:
                    if(i&1)b[i/2]|=(uint8_t)(gray>>4);
                    else b[i/2]=(uint8_t)(gray&240u);
                    break;
                case 1: case 8: b[i]=(uint8_t)gray; break;
                case 2: b[i]=(uint8_t)((a&240u)|(gray>>4)); break;
                case 3: b[2*i]=(uint8_t)a; b[2*i+1]=(uint8_t)gray; break;
                case 4:
                    val=((r>>3)<<11)|((g>>2)<<5)|(bl>>3);
                    b[2*i]=(uint8_t)(val>>8); b[2*i+1]=(uint8_t)val;
                    break;
                case 5:
                    val=a>=224?(0x8000u|((r>>3)<<10)|((g>>3)<<5)|(bl>>3)):
                                (((a>>5)<<12)|((r>>4)<<8)|((g>>4)<<4)|(bl>>4));
                    b[2*i]=(uint8_t)(val>>8); b[2*i+1]=(uint8_t)val;
                    break;
                case 6:
                    b[2*i]=(uint8_t)a; b[2*i+1]=(uint8_t)r;
                    b[32+2*i]=(uint8_t)g; b[33+2*i]=(uint8_t)bl;
                    break;
                case 7: b[i]=(uint8_t)a; break;
                case 9: b[i]=(uint8_t)g; break;
                case 10: b[i]=(uint8_t)bl; break;
                case 11: b[2*i]=(uint8_t)g; b[2*i+1]=(uint8_t)r; break;
                case 12: b[2*i]=(uint8_t)bl; b[2*i+1]=(uint8_t)g; break;
                }
            }
        }
}
