#version 460
layout(location=0) noperspective out vec2 pixel;
void main() {
    vec2 p=gl_VertexID==0?vec2(-1.0,-1.0):gl_VertexID==1?vec2(3.0,-1.0):vec2(-1.0,3.0);
    gl_Position=vec4(p,0.0,1.0);
    // deko3d's default upper-left viewport negates NDC Y scale.
    pixel=vec2((p.x+1.0)*480.0,(1.0-p.y)*360.0);
}
