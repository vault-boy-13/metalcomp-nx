
/* Native deko3d draw state; every submission uses the actual guest GX FIFO data.
 * Independent fenced in-flight draw slots; no guest FIFO operation is elided. */
static DkMemBlock shader_mem, dummy_mem;
static DkImage dummy_image;
static DkImageView dummy_view;
static DkShader shaders[4];
static bool smoke_force_probe_shader;
static bool draw_ready;
static u64 indirect_draws;
typedef struct { u32 bp[256]; float initial[4][4], konst[4][4]; u32 indirect[4]; } GXUniform;
typedef struct { DkMemBlock mem, staging; DkImage image; DkImageView view; unsigned w,h,levels,staging_bytes,image_bytes; } GXTexture;
/* Slot ownership follows the independent command list ring. CPU rewrites and
 * resizes only a slot not in flight; PE/EFB/XFB all fence the ordered queue. */
typedef struct { DkMemBlock mem; unsigned bytes; } GXDrawBuf;
typedef struct { GXDrawBuf vertex,index,uniform,descriptor; GXTexture textures[8]; } GXDrawSlot;
static GXDrawSlot slots[CMD_SLOTS];
static u64 resident_bytes;
static DkMemBlock draw_memory(unsigned bytes,unsigned flags) {
    DkMemBlock b=memory(bytes,flags);
    resident_bytes+=dkMemBlockGetSize(b);
    return b;
}
static void draw_free(DkMemBlock b) {
    if(b){resident_bytes-=dkMemBlockGetSize(b);dkMemBlockDestroy(b);}
}
static DkMemBlock draw_buf(GXDrawBuf *b,unsigned bytes) {
    if(b->mem && b->bytes>=bytes)return b->mem;
    draw_free(b->mem);
    b->bytes=align_up(bytes,DK_MEMBLOCK_ALIGNMENT);
    b->mem=draw_memory(b->bytes,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached);
    return b->mem;
}
static void draw_cleanup(void) {
    for(unsigned j=0;j<CMD_SLOTS;j++){
        GXDrawSlot *a=&slots[j];
        GXDrawBuf *buffers[]={&a->vertex,&a->index,&a->uniform,&a->descriptor};
        for(unsigned i=0;i<4;i++)draw_free(buffers[i]->mem);
        for(unsigned i=0;i<8;i++){
            draw_free(a->textures[i].staging);draw_free(a->textures[i].mem);
        }
    }
    memset(slots,0,sizeof slots);
    resident_bytes=0;
}

static void draw_init(void){
    if(draw_ready)return;
    const unsigned off=align_up(sizeof gx_vert_dksh,DK_SHADER_CODE_ALIGNMENT);
    const unsigned off_ind=align_up(off+sizeof gx_frag_dksh,DK_SHADER_CODE_ALIGNMENT);
    const unsigned off_probe=align_up(off_ind+sizeof gx_frag_ind_dksh,DK_SHADER_CODE_ALIGNMENT);
    shader_mem=memory(off_probe+sizeof gx_frag_probe_dksh+DK_SHADER_CODE_UNUSABLE_SIZE,
        DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached|DkMemBlockFlags_Code);
    u8 *p=dkMemBlockGetCpuAddr(shader_mem);
    memcpy(p,gx_vert_dksh,sizeof gx_vert_dksh);
    memcpy(p+off,gx_frag_dksh,sizeof gx_frag_dksh);
    memcpy(p+off_ind,gx_frag_ind_dksh,sizeof gx_frag_ind_dksh);
    memcpy(p+off_probe,gx_frag_probe_dksh,sizeof gx_frag_probe_dksh);
    DkShaderMaker sm;dkShaderMakerDefaults(&sm,shader_mem,0);dkShaderInitialize(&shaders[0],&sm);
    dkShaderMakerDefaults(&sm,shader_mem,off);dkShaderInitialize(&shaders[1],&sm);
    dkShaderMakerDefaults(&sm,shader_mem,off_ind);dkShaderInitialize(&shaders[2],&sm);
    dkShaderMakerDefaults(&sm,shader_mem,off_probe);dkShaderInitialize(&shaders[3],&sm);
    for(unsigned i=0;i<4;i++)if(!dkShaderIsValid(&shaders[i]))nx_fail(NULL,0,"invalid offline GX DKSH slot %u",i);
    image(&dummy_image,&dummy_view,&dummy_mem,1,1,DkImageFormat_RGBA8_Unorm,DkImageFlags_Usage2DEngine);
    DkMemBlock initmem=memory(4,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached);
    memset(dkMemBlockGetCpuAddr(initmem),0,4);
    begin();DkCopyBuf src={dkMemBlockGetGpuAddr(initmem),0,0};DkImageRect r={0,0,0,1,1,1};
    dkCmdBufCopyBufferToImage(cmd,&src,&dummy_view,&r,0);submit();dkMemBlockDestroy(initmem);
    draw_ready=true;
    nx_stage("gx-draw","Native GX XF/TEV draw adapter, 12 fenced draw slots, offline DKSH: vertex=%u fragment=%u indirect=%u",
        (unsigned)sizeof gx_vert_dksh,(unsigned)sizeof gx_frag_dksh,(unsigned)sizeof gx_frag_ind_dksh);
}
static unsigned mipdim(unsigned n,unsigned l){return n>>l?n>>l:1;}
/* A fenced slot keeps its mapped color-image storage across layout changes
 * whenever the complete new layout fits. Only the image/view metadata is
 * reinitialized; all original guest texels are still decoded and uploaded. */
static u64 texture_image_allocs, texture_image_reuses;
static void ensure_texture_image(GXTexture *t,unsigned w,unsigned h,unsigned levels){
    if(t->mem && t->w==w && t->h==h && t->levels==levels)return;
    DkImageLayoutMaker lm;dkImageLayoutMakerDefaults(&lm,dev);
    lm.flags=DkImageFlags_Usage2DEngine;lm.format=DkImageFormat_RGBA8_Unorm;
    lm.dimensions[0]=w;lm.dimensions[1]=h;lm.mipLevels=levels;
    DkImageLayout layout;dkImageLayoutInitialize(&layout,&lm);
    const u64 size=dkImageLayoutGetSize(&layout);
    if(!size||size>UINT32_MAX-0x10000u)nx_fail(NULL,0,"GX texture GPU extent");
    if(!t->mem||size>t->image_bytes){
        const unsigned cap=align_up((unsigned)size,0x10000u);
        draw_free(t->mem);
        t->mem=draw_memory(cap,DkMemBlockFlags_GpuCached|DkMemBlockFlags_Image);
        t->image_bytes=dkMemBlockGetSize(t->mem);
        if(t->image_bytes<cap)nx_fail(NULL,0,"GX texture GPU allocation grow");
        ++texture_image_allocs;
    }else ++texture_image_reuses;
    dkImageInitialize(&t->image,&layout,t->mem,0);
    if(dkImageGetGpuAddr(&t->image)==DK_GPU_ADDR_INVALID)
        nx_fail(NULL,0,"GX texture missing GPU mapping %ux%u, mips=%u size=%u cap=%u",w,h,levels,(u32)size,t->image_bytes);
    dkImageViewDefaults(&t->view,&t->image);
    t->w=w;t->h=h;t->levels=levels;
}

static void make_texture(unsigned map,GXTexture *t,DkSampler *s){
    const u64 nx_tex_t=nx_lp_begin();
    unsigned b=map<4?map:map+0x1C;
    u32 img=BP(0x88+b),m0=BP(0x80+b),m1=BP(0x84+b),tl=BP(0x98+b);
    u32 w=(img&1023)+1,h=((img>>10)&1023)+1,fmt=(img>>20)&15;
    u32 addr=(BP(0x94+b)&0xFFFFFFu)<<5,ta=(tl&1023u)<<9,tf=(tl>>10)&3u;
    u32 minf=(m0>>5)&7u,levels=1;
    if(minf>=2&&minf<=5){
        unsigned want=((m1>>8)&255u)/16u+1u;
        for(unsigned d=w>h?w:h;d>1&&levels<want;d>>=1)levels++;
    }
    u32 offset[11],packed=0,decoded=0;
    for(unsigned l=0;l<levels;l++){
        unsigned lw=mipdim(w,l),lh=mipdim(h,l),bytes=gx_texture_size(lw,lh,fmt);
        if(!bytes)nx_fail(NULL,0,"GX texture unsupported fmt=%u map=%u",fmt,map);
        offset[l]=decoded;decoded+=align_up(lw*lh*4,256);packed+=bytes;
    }
    if(fmt>=8&&fmt<=10){
        unsigned table=fmt==8?32:fmt==9?512:32768;
        if(tf>2||ta>sizeof g_tmem||table>sizeof g_tmem-ta)nx_fail(NULL,0,"GX texture TLUT span %X",ta);
    }
    const u8 *input=ppc_ram_span(addr,packed,0);
    if(!t->staging||t->staging_bytes<decoded){
        draw_free(t->staging);
        t->staging_bytes=align_up(decoded,DK_MEMBLOCK_ALIGNMENT);
        t->staging=draw_memory(t->staging_bytes,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached);
    }
    u8 *output=dkMemBlockGetCpuAddr(t->staging);
    ensure_texture_image(t,w,h,levels);
    unsigned ip=0;
    for(unsigned l=0;l<levels;l++){
        unsigned lw=mipdim(w,l),lh=mipdim(h,l);
        const u64 nx_decode_t=nx_lp_begin();
        const bool ok=gx_decode_texture(output+offset[l],input+ip,lw,lh,fmt,ta,tf);
        if(nx_decode_t)nx_lp_end(NXLP_TEX_DECODE,nx_decode_t);
        if(!ok)nx_fail(NULL,0,"GX texture decode unsupported fmt=%u map=%u",fmt,map);
        ip+=gx_texture_size(lw,lh,fmt);
        DkImageView view=t->view; view.mipLevelOffset=l;view.mipLevelCount=1;
        DkGpuAddr linear=dkMemBlockGetGpuAddr(t->staging);
        if(linear==DK_GPU_ADDR_INVALID || offset[l]+lw*lh*4u>t->staging_bytes)
            nx_fail(NULL,0,"GX texture unmapped staging %ux%u map=%u mip=%u cap=%u",lw,lh,map,l,t->staging_bytes);
        DkCopyBuf src={linear+offset[l],0,0};
        DkImageRect r={0,0,0,lw,lh,1};dkCmdBufCopyBufferToImage(cmd,&src,&view,&r,0);
    }
    static const DkWrapMode wrap[]={DkWrapMode_ClampToEdge,DkWrapMode_Repeat,DkWrapMode_MirroredRepeat,DkWrapMode_Repeat};
    dkSamplerDefaults(s);
    s->wrapMode[0]=wrap[m0&3];s->wrapMode[1]=wrap[(m0>>2)&3];s->wrapMode[2]=DkWrapMode_ClampToEdge;
    s->magFilter=(m0&16)?DkFilter_Linear:DkFilter_Nearest;
    s->minFilter=(minf==1||minf==3||minf==5)?DkFilter_Linear:DkFilter_Nearest;
    s->mipFilter=levels==1?DkMipFilter_None:(minf>=4?DkMipFilter_Linear:DkMipFilter_Nearest);
    s->lodBias=(float)(s8)((m0>>9)&255)/32.0f;
    s->lodClampMax=levels==1?0:fminf((float)((m1>>8)&255)/16.0f,levels-1);
    s->lodClampMin=fminf((float)(m1&255)/16.0f,s->lodClampMax);
    if(nx_tex_t)nx_lp_end(NXLP_TEX_TOTAL,nx_tex_t);
}
static DkBlendFactor alpha_factor(DkBlendFactor f){
    switch(f){
        case DkBlendFactor_DstColor:return DkBlendFactor_DstAlpha;
        case DkBlendFactor_InvDstColor:return DkBlendFactor_InvDstAlpha;
        case DkBlendFactor_SrcColor:return DkBlendFactor_SrcAlpha;
        case DkBlendFactor_InvSrcColor:return DkBlendFactor_InvSrcAlpha;
        default:return f;
    }
}
static float unit(float n){return fminf(1,fmaxf(0,n));}
static int bound(int n,int max){return n<0?0:n>max?max:n;}
static void draw_state(int prim){
    const u32 z=BP(0x40),cm=BP(0x41),out=BP(0x42);
    DkDepthStencilState zs;dkDepthStencilStateDefaults(&zs);
    zs.depthCompareOp=z&1?(DkCompareOp)(((z>>1)&7)+1):DkCompareOp_Always;
    zs.depthWriteEnable=(z&1)&&(z&16);dkCmdBufBindDepthStencilState(cmd,&zs);
    DkRasterizerState rs;dkRasterizerStateDefaults(&rs);
    const unsigned cull=prim==PRIM_TRIS?(BP(0)>>14)&3:0;
    rs.cullMode=cull==1?DkFace_Back:cull==2?DkFace_Front:cull==3?DkFace_FrontAndBack:DkFace_None;
    rs.frontFace=DkFrontFace_CW;dkCmdBufBindRasterizerState(cmd,&rs);
    const bool hasalpha=(BP(0x43)&7)==1,dstalpha=hasalpha&&(out&256),sub=cm&(1<<11);
    bool blend=(cm&1)||sub;
    DkColorState cs;dkColorStateDefaults(&cs);cs.blendEnableMask=blend||dstalpha?1:0;
    if(!blend&&(cm&2))cs.logicOp=(DkLogicOp)((cm>>12)&15);
    dkCmdBufBindColorState(cmd,&cs);
    DkColorWriteState cw;dkColorWriteStateDefaults(&cw);
    dkColorWriteStateSetMask(&cw,0,(cm&8?7:0)|(cm&16&&hasalpha?8:0));
    dkCmdBufBindColorWriteState(cmd,&cw);
    static const DkBlendFactor src[]={DkBlendFactor_Zero,DkBlendFactor_One,DkBlendFactor_DstColor,DkBlendFactor_InvDstColor,DkBlendFactor_SrcAlpha,DkBlendFactor_InvSrcAlpha,DkBlendFactor_DstAlpha,DkBlendFactor_InvDstAlpha};
    static const DkBlendFactor dst[]={DkBlendFactor_Zero,DkBlendFactor_One,DkBlendFactor_SrcColor,DkBlendFactor_InvSrcColor,DkBlendFactor_SrcAlpha,DkBlendFactor_InvSrcAlpha,DkBlendFactor_DstAlpha,DkBlendFactor_InvDstAlpha};
    DkBlendFactor sf=blend?(sub?DkBlendFactor_One:src[(cm>>8)&7]):DkBlendFactor_One;
    DkBlendFactor df=blend?(sub?DkBlendFactor_One:dst[(cm>>5)&7]):DkBlendFactor_Zero;
    DkBlendOp op=sub?DkBlendOp_RevSub:DkBlendOp_Add;
    DkBlendState bs;dkBlendStateDefaults(&bs);
    dkBlendStateSetOps(&bs,op,dstalpha?DkBlendOp_Add:op);
    dkBlendStateSetFactors(&bs,sf,df,dstalpha?DkBlendFactor_ConstAlpha:alpha_factor(sf),dstalpha?DkBlendFactor_Zero:alpha_factor(df));
    dkCmdBufBindBlendStates(cmd,0,&bs,1);
    dkCmdBufSetBlendConst(cmd,0,0,0,(out&255)/255.0f);
    const int sx=(BP(0x59)&1023)*2,sy=((BP(0x59)>>10)&1023)*2;
    float wd=u2f(XF(0x101A)),ht=u2f(XF(0x101B)),zr=u2f(XF(0x101C)),
        xo=u2f(XF(0x101D)),yo=u2f(XF(0x101E)),fz=u2f(XF(0x101F));
    DkViewport vp={xo-wd-sx,yo+ht-sy,2*wd,-2*ht,unit((fz-zr)/16777215.0f),unit(fz/16777215.0f)};
    if(vp.width<0){vp.x+=vp.width;vp.width=-vp.width;}if(vp.height<0){vp.y+=vp.height;vp.height=-vp.height;}
    if(!isfinite(vp.width)||!isfinite(vp.height)||vp.width<=0||vp.height<=0)nx_fail(NULL,0,"invalid GX viewport");
    dkCmdBufSetViewports(cmd,0,&vp,1);
    u32 a=BP(0x20),b=BP(0x21);
    int left=bound((int)((a>>12)&2047)-sx,EW),top=bound((int)(a&2047)-sy,EH);
    int right=bound((int)((b>>12)&2047)-sx+1,EW),bottom=bound((int)(b&2047)-sy+1,EH);
    DkScissor sc={left,top,right>left?right-left:0,bottom>top?bottom-top:0};
    dkCmdBufSetScissors(cmd,0,&sc,1);
    if(!game_draws)nx_log("GX viewport %.1f %.1f %.1f %.1f z=%.3f %.3f scissor %d %d %d %d",
        vp.x,vp.y,vp.width,vp.height,vp.near,vp.far,left,top,right,bottom);
}
void gxb_draw(int prim,const GXVertex *v,u32 nverts,const u32 *idx,u32 nidx){
    if(!nidx||!nverts)return;
    GXTevPlan tev;
    const GXTevPlanResult rc=gx_tev_plan(g_gx.bp,&tev);
    if(rc!=GX_TEV_OK){
        report_state("indirect TEV invalid");
        nx_fail(NULL,0,"GX indirect TEV status=%u stage=%u cmd=%06X iref=%06X",
            (unsigned)rc,tev.fault_stage,BP(0x10+tev.fault_stage),BP(0x27));
    }
    const unsigned active=tev.maps;
    if(tev.stages&&indirect_draws++==0){
        nx_log("GX indirect TEV first native draw=%llu stages=%04X tex=%02X gen=%06X iref=%06X sc=%06X/%06X",
            (unsigned long long)(game_draws+1),tev.stages,active,BP(0),BP(0x27),BP(0x25),BP(0x26));
        for(unsigned i=0;i<16;i++)if(tev.stages&(1u<<i))
            nx_log("GX indirect TEV stage=%u cmd=%06X order=%03X",i,BP(0x10+i),(BP(0x28+i/2)>>(12*(i&1)))&0xFFF);
        nx_log("GX indirect matrix1=%06X/%06X/%06X matrix2=%06X/%06X/%06X matrix3=%06X/%06X/%06X",
            BP(6),BP(7),BP(8),BP(9),BP(10),BP(11),BP(12),BP(13),BP(14));
    }
    if(((BP(0xF1)>>21)&7)>=2){report_state("fog TEV");nx_fail(NULL,0,"GX fog mode %u",(BP(0xF1)>>21)&7);}
    init();draw_init();
    if(nverts>65535||nidx>3*65535)nx_fail(NULL,0,"GX draw extent");
    if(resident_bytes>(80u<<20)){
        gpu_wait();
        draw_cleanup();
    }
    begin();
    GXDrawSlot *arena=&slots[pending_draws];
    DkMemBlock vb=draw_buf(&arena->vertex,nverts*sizeof(NXGXVertex));
    DkMemBlock ib=draw_buf(&arena->index,nidx*4);
    DkMemBlock ub=draw_buf(&arena->uniform,sizeof(GXUniform));
    DkMemBlock db=draw_buf(&arena->descriptor,2048);
    NXGXVertex *vv=dkMemBlockGetCpuAddr(vb);
    nx_gx_transform(vv,v,nverts);
    for(unsigned i=0;i<nidx;i++)if(idx[i]>=nverts)nx_fail(NULL,0,"GX index extent");
    memcpy(dkMemBlockGetCpuAddr(ib),idx,nidx*4);
    GXUniform *u=dkMemBlockGetCpuAddr(ub);memcpy(u->bp,g_gx.bp,sizeof u->bp);
    u->indirect[0]=tev.stages;u->indirect[1]=u->indirect[2]=u->indirect[3]=0;
    for(unsigned i=0;i<4;i++)for(unsigned j=0;j<4;j++){u->initial[i][j]=g_tev_reg[i][j]/255.0f;u->konst[i][j]=g_tev_konst[i][j]/255.0f;}
    unsigned char *dp=dkMemBlockGetCpuAddr(db);
    DkImageDescriptor *id=(DkImageDescriptor *)dp;
    DkSamplerDescriptor *sd=(DkSamplerDescriptor *)(dp+1024);
    DkResHandle handles[8];
    for(unsigned i=0;i<8;i++){
        DkSampler sampler;dkSamplerDefaults(&sampler);
        if(active&(1u<<i))make_texture(i,&arena->textures[i],&sampler);
        dkImageDescriptorInitialize(&id[i],(active&(1u<<i))?&arena->textures[i].view:&dummy_view,false,false);
        dkSamplerDescriptorInitialize(&sd[i],&sampler);handles[i]=dkMakeTextureHandle(i,i);
    }
    dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_Descriptors|DkInvalidateFlags_Shader|DkInvalidateFlags_L2Cache);
    dkCmdBufBindRenderTarget(cmd,&efb_view,&depth_view);
    DkShader const *sh[]={&shaders[0],&shaders[smoke_force_probe_shader?3:tev.stages?2:1]};
    dkCmdBufBindShaders(cmd,DkStageFlag_GraphicsMask,sh,2);
    draw_state(prim);
    dkCmdBufBindImageDescriptorSet(cmd,dkMemBlockGetGpuAddr(db),8);
    dkCmdBufBindSamplerDescriptorSet(cmd,dkMemBlockGetGpuAddr(db)+1024,8);
    dkCmdBufBindTextures(cmd,DkStage_Fragment,0,handles,8);
    dkCmdBufBindUniformBuffer(cmd,DkStage_Fragment,0,dkMemBlockGetGpuAddr(ub),align_up(sizeof(GXUniform),DK_UNIFORM_BUF_ALIGNMENT));
    DkVtxBufferState vbs={sizeof(NXGXVertex),0};DkVtxAttribState attr[11]={{0}};
    for(unsigned i=0;i<11;i++){attr[i].offset=i<3?i*16:48+(i-3)*12;attr[i].size=i<3?DkVtxAttribSize_4x32:DkVtxAttribSize_3x32;attr[i].type=DkVtxAttribType_Float;}
    dkCmdBufBindVtxBufferState(cmd,&vbs,1);dkCmdBufBindVtxAttribState(cmd,attr,11);
    dkCmdBufBindVtxBuffer(cmd,0,dkMemBlockGetGpuAddr(vb),nverts*sizeof(NXGXVertex));
    dkCmdBufBindIdxBuffer(cmd,DkIdxFormat_Uint32,dkMemBlockGetGpuAddr(ib));
    DkPrimitive p=prim==PRIM_TRIS?DkPrimitive_Triangles:prim==PRIM_LINES?DkPrimitive_Lines:DkPrimitive_Points;
    if(prim!=PRIM_TRIS&&prim!=PRIM_LINES&&prim!=PRIM_POINTS)nx_fail(NULL,0,"GX primitive %d",prim);
    dkCmdBufDrawIndexed(cmd,p,nidx,1,0,0,0); dkCmdBufTiledCacheOp(cmd,DkTiledCacheOp_Flush); submit_draw();
    ++game_draws;
    if(game_draws<=2){
        nx_log("GX clip/indices first tri: %f %f %f %f; %f %f %f %f; %f %f %f %f", vv[idx[0]].clip[0],vv[idx[0]].clip[1],vv[idx[0]].clip[2],vv[idx[0]].clip[3], vv[idx[1]].clip[0],vv[idx[1]].clip[1],vv[idx[1]].clip[2],vv[idx[1]].clip[3], vv[idx[2]].clip[0],vv[idx[2]].clip[1],vv[idx[2]].clip[2],vv[idx[2]].clip[3]);
        report_state("draw evidence");
        const u8 *pixels=read_efb();
        const u8 *center=pixels+(240*EW+256)*4;
        unsigned different=0;
        for(unsigned j=0;j<EW*EH;j++)if(memcmp(pixels,pixels+4*j,3))different++;
        nx_stage("gx-draw-check","draw %llu EFB corner=%02X%02X%02X%02X center=%02X%02X%02X%02X differing=%u BP0=%06X BP40=%06X BP41=%06X alpha=%06X",
        (unsigned long long)game_draws,pixels[0],pixels[1],pixels[2],pixels[3],center[0],center[1],center[2],center[3],different,BP(0),BP(0x40),BP(0x41),BP(0xF3));
    }
    if(game_draws<=6)nx_log("GX native draw #%llu prim=%d verts=%u idx=%u tex=%02X clip0=%.3f %.3f %.3f %.3f color0=%.3f %.3f %.3f %.3f",
        (unsigned long long)game_draws,prim,nverts,nidx,active,vv[0].clip[0],vv[0].clip[1],vv[0].clip[2],vv[0].clip[3],vv[0].color[0][0],vv[0].color[0][1],vv[0].color[0][2],vv[0].color[0][3]);

}

/* Synthetic GPU pixel witness: the exact reached BP10=000270 selects an
 * 8-bit signed displacement; two original-free 8x8 RGBA8 GX textures make
 * +1, zero and -1 texel displacement observably different. */
static void smoke_indirect_pixels(void){
    if(g_mem)nx_fail(NULL,0,"GPU pixel fixture must run before guest allocation");
    ppc_mem_init();
    u8 *const displacement=ppc_ram_span(0x1000,256,1), *const swatches=ppc_ram_span(0x2000,256,1);
    const u8 col[4][3]={{255,0,0},{0,255,0},{0,0,255},{255,255,255}};
    for(unsigned tile=0;tile<4;++tile){
        u8 *d=displacement+64*tile,*s=swatches+64*tile;
        for(unsigned i=0;i<16;++i){
            d[2*i+1]=0;d[32+2*i]=d[33+2*i]=128;
            s[2*i]=255;s[2*i+1]=col[i&3][0];
            s[32+2*i]=col[i&3][1];s[33+2*i]=col[i&3][2];
        }
    }
    memset(&g_gx,0,sizeof g_gx);
    BP(0x06)=(1u<<22)|32u;BP(0x08)=1u<<22;
    BP(0x20)=(248u<<12)|232u;BP(0x21)=(263u<<12)|247u;
    BP(0x28)=0x3C9;BP(0x30)=BP(0x31)=BP(0x32)=BP(0x33)=7;
    BP(0x41)=0x18;BP(0x43)=1;
    BP(0x88)=BP(0x89)=(6u<<20)|(7u<<10)|7u;
    BP(0x94)=0x1000u>>5;BP(0x95)=0x2000u>>5;
    BP(0xC0)=0x08FFF8;BP(0xC1)=0x08FFC0;BP(0xF3)=0x3F0000;
    BP(0xF6)=4;BP(0xF7)=14;
    XF(0)=XF(5)=XF(10)=f2u(1);
    XF(0x101A)=XF(0x101D)=f2u(EW/2.0f);
    XF(0x101B)=XF(0x101E)=f2u(EH/2.0f);
    XF(0x101C)=XF(0x101F)=f2u(16777215.0f);
    XF(0x1020)=XF(0x1022)=f2u(1);
    XF(0x1025)=f2u(-0.5f);
    XF(0x1026)=1;XF(0x103F)=2;
    XF(0x1040)=5u<<7;XF(0x1041)=6u<<7;
    GXVertex v[4]={{0}};
    const u32 idx[]={0,1,2,2,1,3};
    for(unsigned i=0;i<4;i++){
        v[i].pos[0]=(i&1)?1:-1;v[i].pos[1]=(i&2)?1:-1;
        v[i].tex[0][0]=v[i].tex[0][1]=v[i].tex[1][1]=0.0625f;
    }
    static const struct {u32 gen,cmd; u8 a,expected; float s;} cases[]={
        {0x12,0,160,0,0.0625f},{0x10012,0x270,160,1,0.0625f},
        {0x10012,0x270,128,0,0.0625f},{0x10012,0x270,96,0,0.1875f},
        {0x12,0,96,1,0.1875f},
    };
    for(unsigned i=0;i<sizeof cases/sizeof cases[0];++i){
        BP(0)=cases[i].gen;BP(0x10)=cases[i].cmd;
        for(unsigned j=0;j<64;++j)displacement[((j/16)*64)+2*(j%16)]=cases[i].a;
        for(unsigned j=0;j<4;++j)v[j].tex[1][0]=cases[i].s;
        efb_clear(17.0f/255,34.0f/255,51.0f/255,1,1);
        const u8 *clear=read_efb()+4u*(240u*EW+256u);
        if(clear[0]!=17||clear[1]!=34||clear[2]!=51||clear[3]!=255)
            nx_fail(NULL,0,"TEV fixture color clear rgba=%02X%02X%02X%02X",clear[0],clear[1],clear[2],clear[3]);
        if(i==0){
            smoke_force_probe_shader=true;
            gxb_draw(PRIM_TRIS,v,4,idx,6);
            smoke_force_probe_shader=false;
            const u8 *row=read_efb()+4u*(240u*EW);
            static const u8 expected[][4]={{255,0,0,255},{255,0,0,255},{0,4,14,255},{16,16,255,255},
                {0xC9,0xF8,0xC0,255},{4,14,0,255},{255,0,0,255},{255,0,0,255}};
            static const char *names[]={"fixed fetch","literal UV sample","TEV static F5/F6/F7","literal UV",
                "dynamic BP order/ce/ae","dynamic BP swap A/B","dynamic raw sample","dynamic swizzle"};
            for(unsigned p=0;p<sizeof expected/sizeof expected[0];++p){
                const u8 *rgba=row+4u*(249u+2u*p);
                nx_log("GX input probe %s=%02X%02X%02X%02X",names[p],rgba[0],rgba[1],rgba[2],rgba[3]);
            }
            for(unsigned p=0;p<sizeof expected/sizeof expected[0];++p)
                if(memcmp(row+4u*(249u+2u*p),expected[p],4))
                    nx_fail(NULL,0,"GX input probe first bad cell: %s",names[p]);
            efb_clear(17.0f/255,34.0f/255,51.0f/255,1,1);
        }
        gxb_draw(PRIM_TRIS,v,4,idx,6);
        if(i==0){
            const u8 *dec=dkMemBlockGetCpuAddr(slots[0].textures[1].staging);
            const NXGXVertex *vv=dkMemBlockGetCpuAddr(slots[0].vertex.mem);
            nx_log("TEV fixture swatch data rgba1=%02X%02X%02X%02X rgba2=%02X%02X%02X%02X texgen1=%f/%f/%f",dec[0],dec[1],dec[2],dec[3],
                dec[4],dec[5],dec[6],dec[7],vv[0].tex[1][0],vv[0].tex[1][1],vv[0].tex[1][2]);
        }
        const u8 *pixel=read_efb()+4u*(240u*EW+256u);
        if(memcmp(pixel,col[cases[i].expected],3)||pixel[3]!=255)
            nx_fail(NULL,0,"TEV pixel fixture %u cmd=%06X alpha=%u actual=%02X%02X%02X%02X expected=%u",
                i,BP(0x10),cases[i].a,pixel[0],pixel[1],pixel[2],pixel[3],cases[i].expected);
    }
    nx_log("GX synthetic indirect TEV GPU pixels=5 exact; captured cmd=000270; +1, 0, -1 texel and direct controls");
}

/* Explicit emulator QA only. No original data and no gameplay claim.
 * Round-trip exact synthetic data at many changing dimensions/mip levels
 * through the same candidate image backing and deko3d upload path. */
void nx_gpu_texture_smoke(void){
    static const unsigned shapes[][3]={{8,8,1},{16,28,2},{32,16,3},{32,28,1},
        {64,32,4},{48,24,1},{64,96,3},{96,64,3},{128,64,3},{16,16,3},
        {72,20,1},{256,64,5},{28,32,2},{128,128,4},{20,12,1},{96,48,3}};
    const unsigned trials=64,max_bytes=256u*128u*4u;
    init();draw_init();
    smoke_indirect_pixels();
    GXTexture *texture=&slots[0].textures[0];
    DkMemBlock a=draw_memory(max_bytes,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached);
    DkMemBlock b=draw_memory(max_bytes,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached);
    u8 *src=dkMemBlockGetCpuAddr(a),*dst=dkMemBlockGetCpuAddr(b);
    const DkCopyBuf src_gpu={dkMemBlockGetGpuAddr(a),0,0},dst_gpu={dkMemBlockGetGpuAddr(b),0,0};
    if(!src||!dst||src_gpu.addr==DK_GPU_ADDR_INVALID||dst_gpu.addr==DK_GPU_ADDR_INVALID)
        nx_fail(NULL,0,"GPU smoke unmapped linear buffers");
    u32 count=0;
    for(unsigned n=0;n<trials;n++){
        const unsigned *shape=shapes[n%(sizeof shapes/sizeof shapes[0])];
        ensure_texture_image(texture,shape[0],shape[1],shape[2]);
        for(unsigned l=0;l<shape[2];l++){
            const unsigned w=mipdim(shape[0],l),h=mipdim(shape[1],l),size=w*h*4u;
            if(size>max_bytes)nx_fail(NULL,0,"GPU smoke span");
            for(unsigned k=0;k<size;k++)src[k]=(u8)((k*33u+(k>>9)*7u+n*11u+l*19u)^0x5A);
            memset(dst,0xA5,size);
            DkImageView view=texture->view; view.mipLevelOffset=l;view.mipLevelCount=1;
            const DkImageRect box={0,0,0,w,h,1};
            begin();
            dkCmdBufCopyBufferToImage(cmd,&src_gpu,&view,&box,0);
            dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_L2Cache);
            dkCmdBufCopyImageToBuffer(cmd,&view,&box,&dst_gpu,0);
            submit();
            if(memcmp(src,dst,size))
                nx_fail(NULL,0,"GPU smoke byte mismatch trial=%u level=%u %ux%u",n,l,w,h);
            ++count;
        }
    }
    draw_free(a);draw_free(b);
    xfb_display_smoke();
    nx_audio_sync_smoke();
    nx_stage("gpu-smoke-pass","Exact deko3d texture round trips=%u image_allocs=%llu layout_reuses=%llu",
             count,(unsigned long long)texture_image_allocs,(unsigned long long)texture_image_reuses);
}
