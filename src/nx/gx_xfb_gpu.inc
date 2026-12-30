/* This path reads only tightly staged 512x464 guest YUYV. The normal
 * after-present full fence protects the same allocation on every reuse. */
enum { XFB_GW=512, XFB_GH=464, XFB_GROW=XFB_GW*2, XFB_GBYTES=XFB_GROW*XFB_GH };
static DkMemBlock xfb_pair_mem,xfb_code_mem;
static DkShader xfb_shader[2];
static void gpu_xfb_init(void){
    if(xfb_pair_mem)return;
    const unsigned off=align_up(sizeof gx_xfb_vert_dksh,DK_SHADER_CODE_ALIGNMENT);
    xfb_code_mem=memory(off+sizeof gx_xfb_frag_dksh+DK_SHADER_CODE_UNUSABLE_SIZE,
        DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached|DkMemBlockFlags_Code);
    u8 *buf=dkMemBlockGetCpuAddr(xfb_code_mem);
    memcpy(buf,gx_xfb_vert_dksh,sizeof gx_xfb_vert_dksh);
    memcpy(buf+off,gx_xfb_frag_dksh,sizeof gx_xfb_frag_dksh);
    DkShaderMaker sm;dkShaderMakerDefaults(&sm,xfb_code_mem,0);dkShaderInitialize(&xfb_shader[0],&sm);
    dkShaderMakerDefaults(&sm,xfb_code_mem,off);dkShaderInitialize(&xfb_shader[1],&sm);
    if(!dkShaderIsValid(&xfb_shader[0])||!dkShaderIsValid(&xfb_shader[1]))
        nx_fail(NULL,0,"invalid offline XFB scanout DKSH");
    xfb_pair_mem=memory(XFB_GBYTES,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached);
}
static void gpu_xfb_upload(const u8 *xfb,u32 stride){
    gpu_xfb_init();
    u8 *p=dkMemBlockGetCpuAddr(xfb_pair_mem);
    if(stride==XFB_GROW)memcpy(p,xfb,XFB_GBYTES);
    else for(unsigned y=0;y<XFB_GH;++y)memcpy(p+y*XFB_GROW,xfb+y*stride,XFB_GROW);
}
static void gpu_xfb_draw(int slot){
    const DkShader *sh[]={&xfb_shader[0],&xfb_shader[1]};
    dkCmdBufBindRenderTarget(cmd,&fb_view[slot],NULL);
    DkViewport full={0,0,SW,SH,0,1},vp={160,0,960,SH,0,1};
    DkScissor whole={0,0,SW,SH},clip={160,0,960,SH};
    dkCmdBufSetViewports(cmd,0,&full,1);dkCmdBufSetScissors(cmd,0,&whole,1);
    dkCmdBufClearColorFloat(cmd,0,DkColorMask_RGBA,0,0,0,0);
    dkCmdBufSetViewports(cmd,0,&vp,1);dkCmdBufSetScissors(cmd,0,&clip,1);
    DkRasterizerState rs;dkRasterizerStateDefaults(&rs);rs.cullMode=DkFace_None;
    dkCmdBufBindRasterizerState(cmd,&rs);
    DkDepthStencilState zs;dkDepthStencilStateDefaults(&zs);
    zs.depthTestEnable=false;zs.depthWriteEnable=false;zs.stencilTestEnable=false;
    dkCmdBufBindDepthStencilState(cmd,&zs);
    DkColorState cs;dkColorStateDefaults(&cs);cs.blendEnableMask=0;
    dkCmdBufBindColorState(cmd,&cs);
    DkColorWriteState cw;dkColorWriteStateDefaults(&cw);
    dkColorWriteStateSetMask(&cw,0,DkColorMask_RGBA);dkCmdBufBindColorWriteState(cmd,&cw);
    dkCmdBufBindShaders(cmd,DkStageFlag_GraphicsMask,sh,2);
    /* CpuUncached host writes, defensive GPU cache invalidation in this
     * command list only; no new CPU fence, acquire or present. */
    dkCmdBufBarrier(cmd,DkBarrier_None,DkInvalidateFlags_Shader|DkInvalidateFlags_L2Cache);
    dkCmdBufBindStorageBuffer(cmd,DkStage_Fragment,0,dkMemBlockGetGpuAddr(xfb_pair_mem),XFB_GBYTES);
    dkCmdBufDraw(cmd,DkPrimitive_Triangles,3,1,0,0);
}
