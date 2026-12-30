#version 460
/* Exact 512x464 GameCube YUYV -> 1280x720, same integer origin, nearest
 * 960x720 viewport and alpha-zero black bars as the CPU implementation. */
layout(location=0) noperspective in vec2 pixel;
layout(location=0) out vec4 result;
layout(std430,binding=0) readonly buffer XfbPairs { uint pairs[]; };
void main() {
    // Every covered interpolated value is half a pixel inside its bin.
    // Scissor guarantees no fragments in the pre-cleared alpha-zero bars.
    uint x=uint(pixel.x)*512u/960u, y=uint(pixel.y)*464u/720u;
    uint word=pairs[y*256u+(x>>1u)];
    int c=int((word>>((x&1u)*16u))&255u)-16;
    int d=int((word>>8u)&255u)-128, e=int(word>>24u)-128;
    ivec3 rgb=ivec3((298*c+409*e+128)>>8,
                   (298*c-100*d-208*e+128)>>8,
                   (298*c+516*d+128)>>8);
    result=vec4(vec3(clamp(rgb,ivec3(0),ivec3(255)))*(1.0/255.0),1.0);
}
