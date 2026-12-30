#version 460
/* Native passthrough after the exact GX XF transform in the CPU owner. */
layout(location=0) in vec4 position;
layout(location=1) in vec4 color0;
layout(location=2) in vec4 color1;
layout(location=3) in vec3 t0;
layout(location=4) in vec3 t1;
layout(location=5) in vec3 t2;
layout(location=6) in vec3 t3;
layout(location=7) in vec3 t4;
layout(location=8) in vec3 t5;
layout(location=9) in vec3 t6;
layout(location=10) in vec3 t7;
layout(location=0) out vec4 c0;
layout(location=1) out vec4 c1;
layout(location=2) out vec3 tc[8];
void main(){
    gl_Position=position;c0=color0;c1=color1;
    tc[0]=t0;tc[1]=t1;tc[2]=t2;tc[3]=t3;tc[4]=t4;tc[5]=t5;tc[6]=t6;tc[7]=t7;
}
