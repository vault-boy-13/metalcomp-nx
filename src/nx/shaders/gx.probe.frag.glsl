#version 460
/* Asset-free QA only: same native upload/geometry, with independent
 * observations of statically addressed and dynamically addressed inputs. */
layout(location=2) in vec3 t[8];
layout(location=0) out vec4 outputColor;
layout(binding=0) uniform sampler2D map0;
layout(binding=1) uniform sampler2D map1;
layout(std140,binding=0) uniform ProbeState {uvec4 bp[64];} state;
/* Avoid dynamic vector component extraction on packed BP words.
 * The native readback probe observed C1 reading C0 with that lowering.
 * Dynamic row selection remains, each lane is now a literal component. */
uint BP(uint n){
    uvec4 row=state.bp[n>>2];
    uint lo=(n&1u)!=0u?row.y:row.x;
    uint hi=(n&1u)!=0u?row.w:row.z;
    return (n&2u)!=0u?hi:lo;
}
vec4 bytes(uvec4 v){return vec4(v&255u)/255.0;}
void main(){
    float x=gl_FragCoord.x;
    uint i=(state.bp[0].x>>10u)&15u;
    uint order=(BP(0x28u+i/2u)>>(12u*(i&1u)))&0xFFFu;
    uint ce=BP(0xC0u+2u*i),ae=BP(0xC1u+2u*i);
    uint sw=(ae>>2)&3u;
    uint a=BP(0xF6u+2u*sw),b=BP(0xF7u+2u*sw);
    vec3 uv=t[(order>>3)&7u];
    vec4 tex=(order&7u)==1u?texture(map1,uv.xy/uv.z):texture(map0,uv.xy/uv.z);
    if(x<250.5) outputColor=texelFetch(map1,ivec2(0),0);
    else if(x<252.5) outputColor=texture(map1,t[1].xy/t[1].z);
    else if(x<254.5) outputColor=bytes(uvec4(state.bp[61].yzw,255u));
    else if(x<256.5) outputColor=vec4(t[1].xy,t[1].z,1);
    else if(x<258.5) outputColor=bytes(uvec4(order,ce,ae,255u));
    else if(x<260.5) outputColor=bytes(uvec4(a,b,sw,255u));
    else if(x<262.5) outputColor=tex;
    else outputColor=vec4(tex[a&3u],tex[(a>>2)&3u],tex[b&3u],tex[(b>>2)&3u]);
}
