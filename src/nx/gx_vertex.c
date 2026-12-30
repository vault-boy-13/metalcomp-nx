/* Route D XF transform/lighting/texgen semantics adapted to scalar C before
 * the first native deko3d draw. Derived from licensed GX vertex shader equations. */
#include "gx_draw.h"

static float xf(unsigned i){if(i>=0x1060u)nx_fail(NULL,0,"XF extent %X",i);return u2f(XF(i));}
static float sat(float x){return fminf(1.0f,fmaxf(0.0f,x));}
static float dot3(const float *a,const float *b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static float dot4(unsigned base,const float *v){return xf(base)*v[0]+xf(base+1)*v[1]+xf(base+2)*v[2]+xf(base+3)*v[3];}
static void norm3(float *v,const float *fallback){
    float len=sqrtf(dot3(v,v));
    if(len>0){for(unsigned j=0;j<3;j++)v[j]/=len;}
    else memcpy(v,fallback,3*sizeof(float));
}
static void rgba(u32 x,float *c){
    for(unsigned j=0;j<4;j++)c[j]=((x>>(24u-j*8u))&255u)/255.0f;
}
static void light(unsigned control,const float *wp,const float *wn,float *sum){
    memset(sum,0,4*sizeof(float));
    const u32 mask=((control>>2)&15)|(((control>>11)&15)<<4);
    unsigned dif=(control>>7)&3,att=(control>>9)&3;
    for(unsigned l=0;l<8;l++)if(mask&(1u<<l)){
        const unsigned base=0x600+16*l;
        float direction[3],pos[3],cosa[3],dista[3],v[3],color[4];
        for(unsigned j=0;j<3;j++){
            pos[j]=xf(base+10+j);direction[j]=xf(base+13+j);
            cosa[j]=xf(base+4+j);dista[j]=xf(base+7+j);
            v[j]=pos[j]-wp[j];
        }
        rgba(XF(base+3),color);
        float a=1,d2=dot3(v,v),d=sqrtf(d2);
        norm3(v,wn);
        if(att==3){
            float c=fmaxf(0.0f,dot3(v,direction));
            a=fmaxf(0,cosa[0]+cosa[1]*c+cosa[2]*c*c)/fmaxf(1e-6f,dista[0]+dista[1]*d+dista[2]*d2);
        }else if(att==1){
            float c=dot3(wn,v)>=0?fmaxf(0,dot3(wn,direction)):0;
            if(dif!=0){const float z[3]={1,0,0};norm3(dista,z);}
            a=fmaxf(0,cosa[0]+cosa[1]*c+cosa[2]*c*c)/fmaxf(1e-6f,dista[0]+dista[1]*c+dista[2]*c*c);
        }
        float nl=dot3(v,wn),f=dif==0?1:dif==1?nl:fmaxf(0,nl);
        for(unsigned j=0;j<4;j++)sum[j]+=a*f*color[j];
    }
}
static void channel(unsigned i,const u8 *input,const float *wp,const float *wn,float *out){
    const u32 cc=XF(0x100E + i),ac=XF(0x1010+i);
    float material[4],amb[4],v[4],colors[4],alpha[4];
    rgba(XF(0x100C+i),material);rgba(XF(0x100A+i),amb);
    for(unsigned k=0;k<4;k++)v[k]=input[k]/255.0f;
    if(cc&2u)light(cc,wp,wn,colors);
    if(ac&2u)light(ac,wp,wn,alpha);
    for(unsigned k=0;k<4;k++){
        u32 ctrl=k<3?cc:ac;
        out[k]=(ctrl&1u)?v[k]:material[k];
        if(ctrl&2u)out[k]*=sat(((ctrl&64u)?v[k]:amb[k])+(k<3?colors[k]:alpha[k]));
    }
}
void nx_gx_transform(NXGXVertex *out,const GXVertex *in,u32 count){
    float proj[6];for(unsigned j=0;j<6;j++)proj[j]=xf(0x1020+j);
    const bool ortho=(XF(0x1026)&1)!=0;
    const unsigned nt=XF(0x103F)&15u;
    if(nt>8)nx_fail(NULL,0,"XF texgen count %u",nt);
    for(u32 vi=0;vi<count;vi++){
        const GXVertex *v=&in[vi]; NXGXVertex *o=&out[vi];
        const unsigned pm=v->posmtx;
        if(pm>61)nx_fail(NULL,0,"GX position matrix %u",pm);
        const float p4[4]={v->pos[0],v->pos[1],v->pos[2],1};
        float wp[3],wn[3];
        for(unsigned j=0;j<3;j++)wp[j]=dot4((pm+j)*4,p4);
        unsigned nb=(pm&31)*3;
        const float z[3]={0,0,1};
        if(nb<=0x60u-9u){
            for(unsigned j=0;j<3;j++){float row[3]={xf(0x400+nb+3*j),xf(0x401+nb+3*j),xf(0x402+nb+3*j)};wn[j]=dot3(row,v->nrm);}
            norm3(wn,z);
        }else nx_fail(NULL,0,"GX normal matrix %u",pm);
        o->clip[0]=ortho?proj[0]*wp[0]+proj[1]:proj[0]*wp[0]+proj[1]*wp[2];
        o->clip[1]=ortho?proj[2]*wp[1]+proj[3]:proj[2]*wp[1]+proj[3]*wp[2];
        o->clip[3]=ortho?1:-wp[2];
        o->clip[2]=proj[4]*wp[2]+proj[5]+o->clip[3];
        for(unsigned j=0;j<4;j++)if(!isfinite(o->clip[j])){
            nx_log("GX vertex %u/%u component=%u pm=%u VCD=%08X/%08X XF proj type=%u",
                   vi,count,j,pm,g_gx.vcd_lo,g_gx.vcd_hi,ortho);
            nx_log("GX vertex p=%08X/%08X/%08X world=%08X/%08X/%08X clip=%08X/%08X/%08X/%08X",
                   f2u(p4[0]),f2u(p4[1]),f2u(p4[2]),f2u(wp[0]),f2u(wp[1]),f2u(wp[2]),
                   f2u(o->clip[0]),f2u(o->clip[1]),f2u(o->clip[2]),f2u(o->clip[3]));
            nx_log("GX projection=%08X/%08X/%08X/%08X/%08X/%08X",
                   XF(0x1020),XF(0x1021),XF(0x1022),XF(0x1023),XF(0x1024),XF(0x1025));
            for(unsigned n=0;n<3;n++){
                const unsigned a=(pm+n)*4;
                nx_log("GX position matrix row %u = %08X/%08X/%08X/%08X",n,XF(a),XF(a+1),XF(a+2),XF(a+3));
            }
            nx_fail(NULL,0,"GX nonfinite transformed vertex in rasterizable packet");
        }
        channel(0,v->col[0],wp,wn,o->color[0]);
        channel(1,v->col[1],wp,wn,o->color[1]);
        for(unsigned j=0;j<8;j++){
            float *t=o->tex[j];t[0]=t[1]=0;t[2]=1;
            if(j>=nt)continue;
            const u32 info=XF(0x1040+j),type=(info>>4)&7u,row=(info>>7)&31u;
            float src[4]={p4[0],p4[1],p4[2],1};
            if(row==1){memcpy(src,v->nrm,3*sizeof(float));src[3]=1;}
            else if(row==2){for(unsigned k=0;k<4;k++)src[k]=v->col[0][k]/255.0f;}
            else if(row>=5&&row<=12){src[0]=v->tex[row-5][0];src[1]=v->tex[row-5][1];src[2]=src[3]=1;}
            else if(row!=0)nx_fail(NULL,0,"GX unsupported texgen source %u",row);
            if(type==2||type==3){t[0]=o->color[0][0];t[1]=o->color[0][1];}
            else if(type==0){
                unsigned m=v->texmtx[j];if(m>61)nx_fail(NULL,0,"GX tex matrix %u",m);
                t[0]=dot4(m*4,src);t[1]=dot4((m+1)*4,src);t[2]=(info&2)?dot4((m+2)*4,src):1;
            }else nx_fail(NULL,0,"GX unsupported emboss texgen %u",type);
            if(XF(0x1012)&1u){
                u32 post=XF(0x1050+j);unsigned m=post&63u;
                if(m>61)nx_fail(NULL,0,"GX post matrix %u",m);
                if(post&256u)norm3(t,z);
                float tmp[4]={t[0],t[1],t[2],1};
                for(unsigned k=0;k<3;k++)t[k]=dot4(0x500+(m+k)*4,tmp);
            }
        }
    }
}
