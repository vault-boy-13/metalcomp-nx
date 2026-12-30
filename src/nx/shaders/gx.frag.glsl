#version 460
/* Generic GX TEV pipeline. Combiner equations follow the pinned D runtime
 * (GPLv3); indirect texture dependencies are resolved by the CPU adapter. */
layout(location=0) in vec4 c0;
layout(location=1) in vec4 c1;
layout(location=2) in vec3 tc[8];
layout(location=0) out vec4 outputColor;
layout(binding=0) uniform sampler2D tex0;
layout(binding=1) uniform sampler2D tex1;
layout(binding=2) uniform sampler2D tex2;
layout(binding=3) uniform sampler2D tex3;
layout(binding=4) uniform sampler2D tex4;
layout(binding=5) uniform sampler2D tex5;
layout(binding=6) uniform sampler2D tex6;
layout(binding=7) uniform sampler2D tex7;
layout(std140,binding=0) uniform GXState {
    uvec4 bp[64];
    vec4 initial[4];
    vec4 konst[4];
#ifdef GX_TEV_INDIRECT
    uvec4 indirect;
#endif
} state;
/* Avoid dynamic vector component extraction on packed BP words.
 * The native readback probe observed C1 reading C0 with that lowering.
 * Dynamic row selection remains, each lane is now a literal component. */
uint BP(uint n){
    uvec4 row=state.bp[n>>2];
    uint lo=(n&1u)!=0u?row.y:row.x;
    uint hi=(n&1u)!=0u?row.w:row.z;
    return (n&2u)!=0u?hi:lo;
}
vec4 sampleMap(uint m,vec2 uv){
    switch(m){
        case 0u:return texture(tex0,uv);
        case 1u:return texture(tex1,uv);
        case 2u:return texture(tex2,uv);
        case 3u:return texture(tex3,uv);
        case 4u:return texture(tex4,uv);
        case 5u:return texture(tex5,uv);
        case 6u:return texture(tex6,uv);
        default:return texture(tex7,uv);
    }
}
#ifdef GX_TEV_INDIRECT
/* Indirect offsets are generated in signed GX S17.7 texel units. BP SU
 * dimensions belong to a coordinate; the texture's image size is separate.
 * Register and fixed-point semantics cross-checked against Dolphin's
 * BPMemory and software Tev/PixelShaderGen; no external code is imported. */
vec2 projected(uint coord){
    vec3 q=tc[coord];
    return q.xy/(q.z==0.0?1.0:q.z);
}
uint coordIndex(uint coord){return coord<(BP(0u)&15u)?coord:0u;}
vec2 coordSize(uint c){
    return vec2((BP(0x30u+2u*c)&65535u)+1u,(BP(0x31u+2u*c)&65535u)+1u);
}
vec2 texSizeBP(uint m){
    uint v=BP(0x88u+(m<4u?m:m+0x1Cu));
    return vec2((v&1023u)+1u,((v>>10)&1023u)+1u);
}
int sx24(int n){return bitfieldExtract(n,0,24);}
ivec2 fixedCoord(uint c){
    vec2 scaled=projected(c)*coordSize(c)*128.0;
    ivec2 q=ivec2(clamp(scaled,vec2(-2147483648.0),vec2(2147483520.0)));
    return ivec2(sx24(q.x),sx24(q.y));
}
int wrapIndirect(int v,uint mode){
    if(mode==0u)return v;
    if(mode>=6u)return 0;
    return v&int((32768u>>(mode-1u))-1u);
}
ivec3 indirectBytes(uint src){
    uint route=(BP(0x27u)>>(6u*src))&63u, map=route&7u;
    uint coord=coordIndex(route>>3);
    uint sc=(BP(0x25u+src/2u)>>(8u*(src&1u)))&255u;
    ivec2 q=fixedCoord(coord)>>ivec2(int(sc&15u),int(sc>>4));
    return ivec3(round(clamp(sampleMap(map,vec2(q)/(texSizeBP(map)*128.0)).abg,0.0,1.0)*255.0));
}
ivec2 matrixDelta(uint index,uint mode,ivec2 uv,ivec3 v){
    if(index==0u)return ivec2(0);
    uint a=6u+3u*(index-1u), p=BP(a),q=BP(a+1u),r=BP(a+2u);
    int s=17-int(((p>>22)&3u)|(((q>>22)&3u)<<2)|(((r>>22)&3u)<<4));
    ivec2 delta;
    if(mode!=0u)delta=(uv*(mode==1u?v.x:v.y))>>8;
    else {
        ivec3 row0=ivec3(bitfieldExtract(int(p),0,11),bitfieldExtract(int(q),0,11),bitfieldExtract(int(r),0,11));
        ivec3 row1=ivec3(bitfieldExtract(int(p),11,11),bitfieldExtract(int(q),11,11),bitfieldExtract(int(r),11,11));
        ivec3 x=row0*v,y=row1*v;
        delta=ivec2(x.x+x.y+x.z,y.x+y.y+y.z)>>3;
    }
    return s>=0?delta>>s:ivec2(uvec2(delta)<<uint((-s)&31));
}
ivec2 indirectCoord(uint cmd,ivec2 base,ivec2 prev,out int bump){
    uint source=cmd&3u, matrix=(cmd>>9)&3u, pick=(cmd>>7)&3u;
    ivec2 delta=ivec2(0);
    bump=0;
    if((pick!=0u||matrix!=0u)&&source<((BP(0u)>>16)&7u)){
        ivec3 bytes=indirectBytes(source);
        uint fmt=(cmd>>2)&3u;
        int shift=fmt==0u?0:int(fmt)+2;
        if(pick!=0u)bump=fmt==0u?bytes[pick-1u]&248:(bytes[pick-1u]<<(8-shift))&255;
        uint flags=(cmd>>4)&7u;
        int bias=fmt==0u?-128:1;
        ivec3 offset=(bytes>>shift)+ivec3((flags&1u)!=0u?bias:0,(flags&2u)!=0u?bias:0,(flags&4u)!=0u?bias:0);
        delta=matrixDelta(matrix,(cmd>>11)&3u,base,offset);
    }
    ivec2 v=ivec2(wrapIndirect(base.x,(cmd>>13)&7u),wrapIndirect(base.y,(cmd>>16)&7u))+delta;
    if((cmd&(1u<<20))!=0u)v+=prev;
    return ivec2(sx24(v.x),sx24(v.y));
}
#endif
vec4 swapColor(vec4 v,uint sw){
    uint a=BP(0xF6u+2u*sw),b=BP(0xF7u+2u*sw);
    return vec4(v[a&3u],v[(a>>2)&3u],v[b&3u],v[(b>>2)&3u]);
}
vec3 konstColor(uint x){
    if(x<8u)return vec3(1.0-float(x)/8.0);
    if(x>=12u&&x<16u)return state.konst[x-12u].rgb;
    if(x>=16u)return vec3(state.konst[(x-16u)&3u][(x-16u)>>2]);
    return vec3(0);
}
float konstAlpha(uint x){
    if(x<8u)return 1.0-float(x)/8.0;
    if(x>=16u)return state.konst[(x-16u)&3u][(x-16u)>>2];
    return 0.0;
}
vec3 colorIn(uint x,vec4 r[4],vec4 tex,vec4 ras,vec4 k){
    if(x<8u){vec4 v=r[x>>1];return (x&1u)!=0u?v.aaa:v.rgb;}
    switch(x){
        case 8u:return tex.rgb;case 9u:return tex.aaa;
        case 10u:return ras.rgb;case 11u:return ras.aaa;
        case 12u:return vec3(1);case 13u:return vec3(0.5);
        case 14u:return k.rgb;default:return vec3(0);
    }
}
float alphaIn(uint x,vec4 r[4],vec4 tex,vec4 ras,vec4 k){
    if(x<4u)return r[x].a;
    if(x==4u)return tex.a;
    if(x==5u)return ras.a;
    if(x==6u)return k.a;
    return 0.0;
}
int i8(float x){return int(round(clamp(x,0.0,1.0)*255.0));}
ivec3 i8v(vec3 x){return ivec3(round(clamp(x,0.0,1.0)*255.0));}
bool cmp(uint op,int a,int b){
    switch(op){case 0u:return false;case 1u:return a<b;case 2u:return a==b;case 3u:return a<=b;
        case 4u:return a>b;case 5u:return a!=b;case 6u:return a>=b;default:return true;}
}
float biasVal(uint bias){return bias==1u?0.5:bias==2u?-0.5:0.0;}
float scaleVal(uint s){return s==3u?0.5:float(1u<<s);}
vec3 tevColor(uint e,vec4 r[4],vec4 tex,vec4 ras,vec4 k){
    vec3 a=clamp(colorIn((e>>12)&15u,r,tex,ras,k),0.0,1.0);
    vec3 b=clamp(colorIn((e>>8)&15u,r,tex,ras,k),0.0,1.0);
    vec3 c=clamp(colorIn((e>>4)&15u,r,tex,ras,k),0.0,1.0);
    vec3 d=colorIn(e&15u,r,tex,ras,k);
    uint bias=(e>>16)&3u,scale=(e>>20)&3u;
    bool sub=(e&(1u<<18))!=0u;
    vec3 v;
    if(bias==3u){
        ivec3 av=i8v(a),bv=i8v(b);
        if(scale==3u){
            bvec3 yes=sub?equal(av,bv):greaterThan(av,bv);
            v=d+mix(vec3(0),c,yes);
        }else{
            int aa=av.x,bb=bv.x;
            if(scale>=1u){aa+=256*av.y;bb+=256*bv.y;}
            if(scale==2u){aa+=65536*av.z;bb+=65536*bv.z;}
            v=d+((sub?aa==bb:aa>bb)?c:vec3(0));
        }
    }else{
        v=(d+(sub?-1.0:1.0)*mix(a,b,c)+biasVal(bias))*scaleVal(scale);
    }
    return (e&(1u<<19))!=0u?clamp(v,0.0,1.0):clamp(v,-1024.0/255.0,1023.0/255.0);
}
float tevAlpha(uint e,vec4 r[4],vec4 tex,vec4 ras,vec4 k){
    float a=clamp(alphaIn((e>>13)&7u,r,tex,ras,k),0.0,1.0);
    float b=clamp(alphaIn((e>>10)&7u,r,tex,ras,k),0.0,1.0);
    float c=clamp(alphaIn((e>>7)&7u,r,tex,ras,k),0.0,1.0);
    float d=alphaIn((e>>4)&7u,r,tex,ras,k);
    uint bias=(e>>16)&3u,scale=(e>>20)&3u;
    bool sub=(e&(1u<<18))!=0u;
    float v=bias==3u?d+((sub?i8(a)==i8(b):i8(a)>i8(b))?c:0.0):
       (d+(sub?-1.0:1.0)*mix(a,b,c)+biasVal(bias))*scaleVal(scale);
    return (e&(1u<<19))!=0u?clamp(v,0.0,1.0):clamp(v,-1024.0/255.0,1023.0/255.0);
}
void main(){
    vec4 r[4];r[0]=state.initial[0];r[1]=state.initial[1];r[2]=state.initial[2];r[3]=state.initial[3];
    uint n=((BP(0u)>>10)&15u)+1u;
#ifdef GX_TEV_INDIRECT
    ivec2 previous=ivec2(0);
#endif
    for(uint i=0u;i<n;i++){
        uint ce=BP(0xC0u+2u*i),ae=BP(0xC1u+2u*i);
        uint order=(BP(0x28u+i/2u)>>(12u*(i&1u)))&0xFFFu;
        uint ks=(BP(0xF6u+i/2u)>>((i&1u)!=0u?14u:4u))&0x3FFu;
        uint chan=(order>>7)&7u;
        vec4 tex=vec4(0);
#ifdef GX_TEV_INDIRECT
        int bump=0;
        uint map=order&7u, coord=coordIndex((order>>3)&7u);
        uint cmd=BP(0x10u+i);
        ivec2 base=fixedCoord(coord);
        previous=((state.indirect.x&(1u<<i))!=0u)?indirectCoord(cmd,base,previous,bump):base;
        if((order&64u)!=0u){
            vec2 uv=vec2(previous)/(texSizeBP(map)*128.0);
            tex=swapColor(sampleMap(map,uv),(ae>>2)&3u);
        }
        float bumpRaw=float(bump)/255.0, bumpNorm=float(bump|(bump>>5))/255.0;
        vec4 ras=swapColor(chan==0u?c0:chan==1u?c1:chan==5u?vec4(bumpRaw):chan==6u?vec4(bumpNorm):vec4(0),ae&3u);
#else
        if((order&64u)!=0u){
            vec3 q=tc[(order>>3)&7u];
            tex=swapColor(sampleMap(order&7u,q.xy/(abs(q.z)>0.000001?q.z:1.0)),(ae>>2)&3u);
        }
        vec4 ras=swapColor(chan==0u?c0:chan==1u?c1:vec4(0),ae&3u);
#endif
        vec4 k=vec4(konstColor(ks&31u),konstAlpha((ks>>5)&31u));
        vec3 cv=tevColor(ce,r,tex,ras,k);
        // Keep color/alpha inputs from the same pre-stage register values.
        float av=tevAlpha(ae,r,tex,ras,k);
        r[(ce>>22)&3u].rgb=cv;
        r[(ae>>22)&3u].a=av;
    }
    uint ac=BP(0xF3u);
    int val=i8(r[0].a);
    bool a=cmp((ac>>16)&7u,val,int(ac&255u));
    bool b=cmp((ac>>19)&7u,val,int((ac>>8)&255u));
    uint op=(ac>>22)&3u;
    bool ok=op==0u?a&&b:op==1u?a||b:op==2u?a!=b:a==b;
    if(!ok)discard;
    outputColor=clamp(r[0],0.0,1.0);
}
