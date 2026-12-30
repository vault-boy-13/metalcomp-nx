#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../src/nx/gx_copy.h"

static unsigned control(unsigned fmt) { return 0x10003u|((fmt&7u)<<4)|((fmt&8u)?8u:0u); }

int main(void) {
    NxEfbCopy p;
    uint8_t image[20*20*4], out[1024];
    const unsigned f0=21u*4096u+22u*262144u, f1=21;
    assert(nx_efb_copy_plan(&p,512,0,128,128,640,528,0x010003,0,512,f0,f1));
    assert(p.span==8192 && p.cols==16 && p.rows==16 && p.fmt==0 && !p.intensity);
    assert(!nx_efb_copy_plan(&p,513,0,128,128,640,528,0x010003,0,512,f0,f1));
    assert(!nx_efb_copy_plan(&p,512,0,128,128,640,528,0x010003,3,512,f0,f1));
    assert(!nx_efb_copy_plan(&p,512,0,128,128,640,528,0x010003,0,0,f0,f1));
    assert(!nx_efb_copy_plan(&p,512,0,128,128,640,528,0x014003,0,512,f0,f1));
    for(unsigned i=0;i<20*20;i++){
        image[4*i]=0xD6; image[4*i+1]=0x51; image[4*i+2]=0x29; image[4*i+3]=0xA6;
    }
    static const uint8_t packed[][4]={
        {0xDD},{0xD7},{0xAD},{0xA6,0xD7},{0xD2,0x85},{0x5D,0x52},{0xA6,0xD7},
        {0xA6},{0xD7},{0x51},{0x28},{0x51,0xD7},{0x28,0x51}
    };
    for(unsigned fmt=0;fmt<13;fmt++){
        assert(nx_efb_copy_plan(&p,1,1,9,10,20,20,control(fmt),1,256,f0,f1));
        memset(out,0xCC,sizeof out);
        nx_efb_copy_encode(&p,out,image);
        for(unsigned by=0;by<p.rows;by++){
            for(unsigned bx=0;bx<p.cols;bx++){
                unsigned start=by*p.stride+bx*p.tile;
                for(unsigned i=0;i<p.tile;i++){
                    unsigned pair=(fmt>=3 && fmt<=6)||fmt>=11;
                    unsigned val=(fmt==6 && i>=32)?((i&1)?0x28u:0x51u):packed[fmt][pair?(i&1):0];
                    assert(out[start+i]==val);
                }
            }
            unsigned start=by*p.stride+p.cols*p.tile, end=by+1<p.rows?(by+1)*p.stride:sizeof out;
            for(unsigned i=start;i<end;i++)assert(out[i]==0xCC);
        }
    }
    /* Horizontal pair order, absolute source position, nontrivial vertical
       filter / clamp, no writes beyond the tiled span, intensity switch. */
    for(unsigned y=0;y<20;y++)for(unsigned x=0;x<20;x++)image[(y*20+x)*4]=(uint8_t)(y*16+x);
    assert(nx_efb_copy_plan(&p,2,2,8,8,20,20,control(0),0,32,f0,f1));
    memset(out,0xCC,sizeof out); nx_efb_copy_encode(&p,out,image);
    assert(out[0]==0x22 && out[4]==0x33 && out[31]==0x99 && out[32]==0xCC);
    assert(nx_efb_copy_plan(&p,2,2,4,4,20,20,control(1)|0x200u,0,32,f0,f1));
    nx_efb_copy_encode(&p,out,image); assert(out[0]==42 && out[1]==44 && out[8]==74);
    assert(nx_efb_copy_plan(&p,2,2,8,8,20,20,control(1),0,32,63,1u<<6));
    nx_efb_copy_encode(&p,out,image); assert(out[0]==34 && out[8]==34);
    assert(nx_efb_copy_plan(&p,2,2,8,8,20,20,control(1)&~1u,0,32,63,1u<<6));
    nx_efb_copy_encode(&p,out,image); assert(out[0]==18 && out[8]==34);
    memset(image,255,sizeof image);
    assert(nx_efb_copy_plan(&p,2,2,8,8,20,20,control(1)|0x8000u,0,32,f0,f1));
    nx_efb_copy_encode(&p,out,image); assert(out[0]==235);
    puts("GX EFB copy: exact-plan register trace, 13 tiled color formats, stride sentinel, crop, half scale, clamp and intensity PASS");
}
