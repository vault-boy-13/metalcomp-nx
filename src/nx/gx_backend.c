/* Native deko3d EFB/XFB boundary. GX vertices must come from the game FIFO.
 * Copy and presentation are intentionally synchronous during bring-up. */
#include <switch.h>
#include <deko3d.h>
#include <inttypes.h>
#include <arm_neon.h>
#include "gx_draw.h"
#include "gx_copy.h"
#include "gx_indirect.h"
#include "gx/gx_shaders.inc"

enum { EW=640, EH=528, SW=1280, SH=720, CMD_BYTES=0x20000, CMD_SLOTS=12 };
static DkDevice dev;
static DkQueue queue;
static DkCmdBuf cmd,cmd_slots[CMD_SLOTS];
static unsigned pending_draws;
/* Only this native GX owner touches queue. Acquire, submit and present can
 * all enqueue work. A completed full fence is the sole clean transition. */
static bool queue_may_have_work;
static u64 queue_waits,vi_idle_elided,vi_busy_fenced;
static DkSwapchain swap;
static DkMemBlock efb_mem, depth_mem, fb_mem[2], cmd_mem, read_mem, present_mem;
static DkImage efb,depth,fb[2];
static DkImageView efb_view,depth_view,fb_view[2];
static u64 presents,game_draws,draws_at_present;
static bool ready;

static unsigned align_up(unsigned n,unsigned a) { return (n+a-1)&~(a-1); }
static void gpu_debug(void *arg,const char *context,DkResult result,const char *message) {
    (void)arg;
    if(result) nx_fail(NULL,0,"deko3d %s result=%d: %s",context,result,message);
}
static DkMemBlock memory(unsigned bytes,unsigned flags) {
    DkMemBlockMaker m;
    dkMemBlockMakerDefaults(&m,dev,align_up(bytes,DK_MEMBLOCK_ALIGNMENT));
    m.flags=flags;
    DkMemBlock mem=dkMemBlockCreate(&m);
    if(!mem)nx_fail(NULL,0,"deko3d memory allocation %u",bytes);
    return mem;
}
static void image(DkImage *out,DkImageView *view,DkMemBlock *mem,
                  unsigned w,unsigned h,DkImageFormat format,unsigned flags) {
    DkImageLayoutMaker m;
    dkImageLayoutMakerDefaults(&m,dev);
    m.flags=flags; m.format=format;
    m.dimensions[0]=w;m.dimensions[1]=h;
    DkImageLayout layout;
    dkImageLayoutInitialize(&layout,&m);
    u64 size=dkImageLayoutGetSize(&layout);
    if(!size||size>UINT32_MAX-0x1000) nx_fail(NULL,0,"deko3d image extent");
    *mem=memory((unsigned)size,DkMemBlockFlags_GpuCached|DkMemBlockFlags_Image);
    dkImageInitialize(out,&layout,*mem,0);
    dkImageViewDefaults(view,out);
}
static void gpu_wait(void) {
    const u64 lp=nx_lp_begin();
    dkQueueWaitIdle(queue);
    nx_lp_end(NXLP_GX_WAIT,lp);
    if(dkQueueIsInErrorState(queue))nx_fail(NULL,0,"deko3d queue failed at required idle fence");
    ++queue_waits;pending_draws=0;queue_may_have_work=false;
}
void gxb_retrace_sync(void) {
    if(!queue)return;
    if(queue_may_have_work||pending_draws){
        gpu_wait();++vi_busy_fenced;
    }else{
        /* An idle Queue::waitIdle would emit a new fence, flush and wait
         * even though the previous real fence completed the same work. */
        if(dkQueueIsInErrorState(queue))nx_fail(NULL,0,"deko3d queue failed before VI");
        ++vi_idle_elided;
    }
}
void nx_gx_vi_fence_counts(u64 *idle,u64 *busy){*idle=vi_idle_elided;*busy=vi_busy_fenced;}
static void queue_submit(void){
    queue_may_have_work=true;
    dkQueueSubmitCommands(queue,dkCmdBufFinishList(cmd));
}
static void begin(void) {
    /* Each queued draw owns an independent command list and arena until fence. */
    if(pending_draws==CMD_SLOTS)gpu_wait();
    cmd=cmd_slots[pending_draws];
    dkCmdBufClear(cmd);
    dkCmdBufAddMemory(cmd,cmd_mem,pending_draws*CMD_BYTES,CMD_BYTES);
}
static void submit_draw(void) {
    queue_submit();
    ++pending_draws;
}
static void submit(void) {
    queue_submit();
    gpu_wait();  /* copies, clears, CPU-visible readback and ordering boundaries */
}
static void efb_clear(float r,float g,float b,float a,float z){
    begin();
    dkCmdBufBindRenderTarget(cmd,&efb_view,&depth_view);
    DkViewport vp={0,0,EW,EH,0,1}; DkScissor sc={0,0,EW,EH};
    dkCmdBufSetViewports(cmd,0,&vp,1);dkCmdBufSetScissors(cmd,0,&sc,1);
    dkCmdBufClearColorFloat(cmd,0,DkColorMask_RGBA,r,g,b,a);
    dkCmdBufClearDepthStencil(cmd,true,z,0,0);
    submit();
}
static void init(void) {
    if(ready)return;
    nx_stage("deko-init","First reached GX EFB operation: initialize native deko3d");
    nx_gpu_take_display();
    DkDeviceMaker dm;dkDeviceMakerDefaults(&dm);dm.cbDebug=gpu_debug;
    dev=dkDeviceCreate(&dm);
    if(!dev)nx_fail(NULL,0,"deko3d device creation failed");
    DkQueueMaker qm;dkQueueMakerDefaults(&qm,dev);qm.flags=DkQueueFlags_Graphics;
    queue=dkQueueCreate(&qm);
    if(!queue)nx_fail(NULL,0,"deko3d queue creation failed");
    queue_may_have_work=true; /* deko3d's own queue initialization */
    DkCmdBufMaker cm;dkCmdBufMakerDefaults(&cm,dev);
    for(unsigned i=0;i<CMD_SLOTS;i++){
        cmd_slots[i]=dkCmdBufCreate(&cm);
        if(!cmd_slots[i])nx_fail(NULL,0,"deko3d command buffer creation failed");
    }
    cmd_mem=memory(CMD_BYTES*CMD_SLOTS,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached);
    const unsigned render=DkImageFlags_UsageRender|DkImageFlags_Usage2DEngine;
    image(&efb,&efb_view,&efb_mem,EW,EH,DkImageFormat_RGBA8_Unorm,render);
    image(&depth,&depth_view,&depth_mem,EW,EH,DkImageFormat_Z24S8,DkImageFlags_UsageRender);
    for(unsigned i=0;i<2;++i)
        image(&fb[i],&fb_view[i],&fb_mem[i],SW,SH,DkImageFormat_RGBA8_Unorm,
              render|DkImageFlags_UsagePresent);
    DkImage const *p[2]={&fb[0],&fb[1]};
    DkSwapchainMaker sm;dkSwapchainMakerDefaults(&sm,dev,nwindowGetDefault(),p,2);
    swap=dkSwapchainCreate(&sm);
    if(!swap)nx_fail(NULL,0,"deko3d swapchain creation failed");
    read_mem=memory(EW*EH*4,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached);
    present_mem=memory(SW*SH*4,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached);
    ready=true;
    efb_clear(0,0,0,1,1);
    nx_stage("deko-ready","Native EFB %ux%u, swapchain %ux%u, initial clear fenced",EW,EH,SW,SH);
}
static const u8 *read_efb(void){
    begin();
    DkImageRect r={0,0,0,EW,EH,1};
    DkCopyBuf dst={dkMemBlockGetGpuAddr(read_mem),0,0};
    dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_L2Cache);
    dkCmdBufCopyImageToBuffer(cmd,&efb_view,&r,&dst,0);
    submit();
    return dkMemBlockGetCpuAddr(read_mem);
}
static u8 sat8(int x){return (u8)(x<0?0:x>255?255:x);}
static u8 rgb_y(const u8 *p){return sat8(((66*p[0]+129*p[1]+25*p[2]+128)>>8)+16);}
static u8 rgb_u(int r,int g,int b){return sat8(((-38*r-74*g+112*b+128)>>8)+128);}
static u8 rgb_v(int r,int g,int b){return sat8(((112*r-94*g-18*b+128)>>8)+128);}
static void yuv_rgb(u8 y,u8 u,u8 v,u8 *dst) {
    const int c=(int)y-16,d=(int)u-128,e=(int)v-128;
    dst[0]=sat8((298*c+409*e+128)>>8);
    dst[1]=sat8((298*c-100*d-208*e+128)>>8);
    dst[2]=sat8((298*c+516*d+128)>>8);
    dst[3]=255;
}
/* Exact fixed-point XFB conversion; vectorize pairs and reuse each expanded
 * source pixel/row rather than repeating the same algebra for scaling. */
static void pack_xfb_scalar(const u8 *p,u8 *out,unsigned w) {
    for(unsigned x=0;x<w;x+=2){
        const u8 *a=p+x*4,*b=a+4;
        int r=(a[0]+b[0]+1)/2,g=(a[1]+b[1]+1)/2,bb=(a[2]+b[2]+1)/2;
        out[0]=rgb_y(a);out[1]=rgb_u(r,g,bb);out[2]=rgb_y(b);out[3]=rgb_v(r,g,bb);
        out+=4;
    }
}
static uint8x8_t luma8(uint8x8_t r,uint8x8_t g,uint8x8_t b) {
    uint16x8_t y=vmull_u8(r,vdup_n_u8(66));
    y=vmlal_u8(y,g,vdup_n_u8(129));y=vmlal_u8(y,b,vdup_n_u8(25));
    y=vaddq_u16(y,vdupq_n_u16(128));
    return vadd_u8(vshrn_n_u16(y,8),vdup_n_u8(16));
}
static int16x8_t avg_pairs(uint8x16_t v) {
    return vreinterpretq_s16_u16(vrshrq_n_u16(vpaddlq_u8(v),1));
}
static void pack_xfb(const u8 *p,u8 *out,unsigned w) {
    unsigned x=0;
    for(;x+16<=w;x+=16,p+=64,out+=32){
        uint8x16x4_t c=vld4q_u8(p);
        uint8x16_t y=vcombine_u8(luma8(vget_low_u8(c.val[0]),vget_low_u8(c.val[1]),vget_low_u8(c.val[2])),
                                 luma8(vget_high_u8(c.val[0]),vget_high_u8(c.val[1]),vget_high_u8(c.val[2])));
        int16x8_t r=avg_pairs(c.val[0]),g=avg_pairs(c.val[1]),b=avg_pairs(c.val[2]);
        int16x8_t u=vmulq_n_s16(r,-38);u=vmlaq_n_s16(u,g,-74);u=vmlaq_n_s16(u,b,112);
        int16x8_t v=vmulq_n_s16(r,112);v=vmlaq_n_s16(v,g,-94);v=vmlaq_n_s16(v,b,-18);
        u=vaddq_s16(vshrq_n_s16(vaddq_s16(u,vdupq_n_s16(128)),8),vdupq_n_s16(128));
        v=vaddq_s16(vshrq_n_s16(vaddq_s16(v,vdupq_n_s16(128)),8),vdupq_n_s16(128));
        uint8x8x4_t o={{vget_low_u8(vuzp1q_u8(y,y)),vqmovun_s16(u),
                         vget_low_u8(vuzp2q_u8(y,y)),vqmovun_s16(v)}};
        vst4_u8(out,o);
    }
    pack_xfb_scalar(p,out,w-x);
}
#include "gx_xfb_scanout.inc"
static void expand_xfb_row_scalar(const u8 *src,u32 *dst,unsigned w) {
    for(unsigned x=0;x<w;x+=2){
        yuv_rgb(src[0],src[1],src[3],(u8 *)&dst[x]);
        yuv_rgb(src[2],src[1],src[3],(u8 *)&dst[x+1]);
        src+=4;
    }
}
static void xfb_conversion_check(void) {
    u8 rgba[64*4],a[128],b[128];
    u32 expanded[64];
    u32 seed=1;
    for(unsigned test=0;test<64;test++){
        for(unsigned j=0;j<sizeof rgba;j++){seed=seed*1664525u+1013904223u;rgba[j]=seed>>24;}
        unsigned n=2*(1+test%32);
        pack_xfb_scalar(rgba,a,n);pack_xfb(rgba,b,n);
        if(memcmp(a,b,n*2))nx_fail(NULL,0,"XFB NEON/scalar mismatch, width=%u",n);
        expand_xfb_row(a,expanded,n);
        for(unsigned x=0;x<n;x++){
            u8 expected[4];const u8 *pair=a+(x&~1u)*2;
            yuv_rgb(pair[(x&1)*2],pair[1],pair[3],expected);
            if(memcmp(expected,&expanded[x],4))nx_fail(NULL,0,"XFB expanded pixel mismatch");
        }
    }

    /* Raw YUYV (not only legal RGB-derived ranges), every even row width;
     * edges/tails, +4 byte unalignment and exact projection guards. */
    u8 yuv[EW*2+8];
    u32 tmp[EW+2], scaled[962];
    for(unsigned n=2;n<=EW;n+=2){
        for(unsigned j=0;j<sizeof yuv;j++){
            seed=seed*1664525u+1013904223u;
            yuv[j]=n<=32?(j&4?255u:0u):seed>>24;
        }
        tmp[0]=tmp[n+1]=0x1234ABCDu;
        expand_xfb_row(yuv+4,tmp+1,n);
        if(tmp[0]!=0x1234ABCDu||tmp[n+1]!=0x1234ABCDu)nx_fail(NULL,0,"XFB NEON expanded row overwrote padding");
        for(unsigned x=0;x<n;x++){
            u8 expected[4];const u8 *p=yuv+4+(x&~1u)*2;
            yuv_rgb(p[(x&1u)*2],p[1],p[3],expected);
            if(memcmp(expected,&tmp[x+1],4))nx_fail(NULL,0,"XFB NEON raw YUYV mismatch n=%u x=%u",n,x);
        }
    }
    for(unsigned x=0;x<512;x++)tmp[x+1]=0xFF530B21u^(x*0x10361u);
    scaled[0]=scaled[961]=0x78F9A0EDu;
    xfb_scale_512_960(tmp+1,scaled+1);
    if(scaled[0]!=0x78F9A0EDu||scaled[961]!=0x78F9A0EDu)nx_fail(NULL,0,"XFB NEON scale overwrote padding");
    for(unsigned x=0;x<960;x++)
        if(scaled[x+1]!=tmp[1+x*512u/960u])nx_fail(NULL,0,"XFB NEON nearest x=%u",x);
    nx_log("XFB exact conversion: 64 native NEON/scalar/row vectors PASS; 320 raw rows and 960 nearest pixels exact");
}
static void store_frame(const u8 *data,unsigned stride,unsigned w,unsigned h) {
    static unsigned saved; static u64 last_saved; if(!game_draws||saved>=5||(saved>=2&&presents-last_saved<30))return;
    unsigned distinct=0; for(unsigned y=0;y<h&&!distinct;y++)for(unsigned x=0;x<w;x++)if(memcmp(data,data+(size_t)y*stride+x*4,3)){distinct=1;break;} if(saved&& !distinct)return; ++saved; last_saved=presents;
    nx_log("EFB pixel probe: first pixel RGBA=%02X%02X%02X%02X nonuniform=%u",data[0],data[1],data[2],data[3],distinct);
    char path[160];snprintf(path,sizeof path,NX_APP "/logs/efb-%u.rgba",(unsigned)presents);
    FILE *f=fopen(path,"wb");
    if(!f)nx_fail(NULL,0,"cannot save first actual EFB readback");
    for(unsigned y=0;y<h;y++)if(fwrite(data+(size_t)y*stride,1,w*4,f)!=w*4){
        fclose(f);nx_fail(NULL,0,"EFB readback write failed");
    }
    if(fclose(f))nx_fail(NULL,0,"EFB readback close failed");
    nx_log("EFB actual readback %u x %u -> %s",w,h,path);
}

enum { XFB_GW=512, XFB_GH=464 };
static bool xfb_gpu_probe,xfb_real_replay,xfb_raw_edges;
/* Correct scalar parity, but fused and shader alternatives lost the real
 * queue benchmark. The game always keeps the previously proven CPU path. */
static bool xfb_fixture_fused,xfb_probe_legacy_cpu,xfb_bench;
typedef struct {u64 prepare,submit;unsigned frames;} XfbBench;
static XfbBench xfb_bench_time[2];
static void check_xfb_scanout(const u32 *screen,const u8 *xfb,unsigned stride,unsigned w,unsigned h) {
    const unsigned vieww=SH*4/3,left=(SW-vieww)/2;
    u32 hash=2166136261u;
    for(unsigned y=0;y<SH;y++){
        const u32 iy=(u64)y*h/SH;
        for(unsigned x=0;x<SW;x++){
            u32 expected=0;
            if(x>=left&&x<left+vieww){
                const unsigned ix=(u64)(x-left)*w/vieww;
                const u8 *p=xfb+iy*stride+(ix&~1u)*2u;
                yuv_rgb(p[(ix&1u)*2u],p[1],p[3],(u8*)&expected);
            }
            if(screen[(size_t)y*SW+x]!=expected)
                nx_fail(NULL,0,"XFB scalar scanout mismatch at %u,%u actual=%08X scalar=%08X",
                    x,y,screen[(size_t)y*SW+x],expected);
            hash=(hash^expected)*16777619u;
        }
    }
    nx_log("[xfb-scanout-pass] %s %ux%u stride=%u -> %ux%u scalar-exact hash=%08X",
        xfb_real_replay?"real-replay":xfb_raw_edges?"raw-edges":xfb_gpu_probe?"fixture":"actual",
        w,h,stride,SW,SH,hash);
}
static u32 *cpu_xfb_projection(const u8 *xfb,u32 w,u32 h,u32 stride,bool fused){
    u32 *screen=dkMemBlockGetCpuAddr(present_mem);
    static bool screen_init;
    static unsigned old_w;
    static u16 xmap[SH*4/3];
    if(!screen_init){memset(screen,0,SW*SH*4);screen_init=true;}
    const unsigned vieww=SH*4/3,left=(SW-vieww)/2;
    if(fused){xfb_project_fused_512(xfb,stride,screen+left,SW);return screen;}
    if(old_w!=w){for(unsigned x=0;x<vieww;x++)xmap[x]=(u64)x*w/vieww;old_w=w;}
    _Alignas(16) u32 expanded[EW], scaled[SH*4/3];
    unsigned last_y=UINT32_MAX;
    /* The isolated worker baseline is retained separately. Use the already
     * real-GPU parity-proven SIMD path only for the witnessed source shape. */
    if(w==512&&h==464&&vieww==960){
        for(unsigned y=0;y<SH;y++){
            const unsigned iy=(u64)y*h/SH;
            if(iy!=last_y){
                expand_xfb_row(xfb+iy*stride,expanded,w);
                xfb_scale_512_960(expanded,scaled);
                last_y=iy;
            }
            memcpy(screen+(size_t)y*SW+left,scaled,vieww*4u);
        }
    }else{
        for(unsigned y=0;y<SH;y++){
            unsigned iy=(u64)y*h/SH;
            u32 *out=screen+(size_t)y*SW+left;
            if(iy==last_y){memcpy(out,out-SW,vieww*4);continue;}
            expand_xfb_row_scalar(xfb+iy*stride,expanded,w);
            for(unsigned x=0;x<vieww;x++)out[x]=expanded[xmap[x]];
            last_y=iy;
        }
    }
    return screen;
}
static void present_packed_xfb(const u8 *xfb,u32 w,u32 h,u32 dest,u32 stride,u64 lp_cpu) {
    /* Both paths consume the same original guest bytes. A nonstandard
     * shape uses the existing checked CPU implementation. */
    const bool fused=xfb_fixture_fused&&w==XFB_GW&&h==XFB_GH&&!xfb_probe_legacy_cpu;
    const u64 t0=xfb_bench?nx_monotonic_ticks():0;
    const u32 *screen=cpu_xfb_projection(xfb,w,h,stride,fused);
    const u64 t1=xfb_bench?nx_monotonic_ticks():0;
    nx_lp_end(NXLP_XFB_CPU,lp_cpu);
    static bool logged_actual;
    /* Restore 3E2's exact passive CPU check during the natural MST
     * profile. Extra GPU readback/allocation stays in the synthetic gate. */
    if(nx_lp_active&&!logged_actual&&w==XFB_GW&&h==XFB_GH&&game_draws>=128){
        check_xfb_scanout(screen,xfb,stride,w,h);logged_actual=true;
    }
    const bool verify=xfb_gpu_probe;
    const u64 lp_acquire=nx_lp_begin();
    queue_may_have_work=true;
    int slot=dkQueueAcquireImage(queue,swap);
    nx_lp_end(NXLP_ACQUIRE,lp_acquire);
    if(slot<0||slot>=2)nx_fail(NULL,0,"deko3d swapchain acquire %d",slot);
    begin();
    DkImageRect r={0,0,0,SW,SH,1};
    const DkCopyBuf src={dkMemBlockGetGpuAddr(present_mem),0,0};
    dkCmdBufCopyBufferToImage(cmd,&src,&fb_view[slot],&r,0);
    DkMemBlock probe=NULL;
    if(verify){
        probe=memory(SW*SH*4u,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached);
        const DkCopyBuf readback={dkMemBlockGetGpuAddr(probe),0,0};
        dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_L2Cache);
        dkCmdBufCopyImageToBuffer(cmd,&fb_view[slot],&r,&readback,0);
    }
    queue_submit();
    if(probe){
        if(xfb_gpu_probe){
            /* Exact real pending probe still exercises the VI queue guard. */
            const u64 waits=queue_waits,busy=vi_busy_fenced;
            gxb_retrace_sync();
            if(queue_waits!=waits+1u||vi_busy_fenced!=busy+1u||queue_may_have_work||pending_draws)
                nx_fail(NULL,0,"VI fence did not retire an actual pending XFB copy");
        }else gpu_wait();
        const u32 *actual=dkMemBlockGetCpuAddr(probe);
        check_xfb_scanout(actual,xfb,stride,w,h);
        if(memcmp(screen,actual,SW*SH*4u))
            nx_fail(NULL,0,"XFB native swapchain copy readback mismatch");
        dkMemBlockDestroy(probe);
        nx_log("[xfb-gpu-pass] actual 1280x720 swapchain RGBA equals scalar projection path=%s source=%s",
            fused?"cpu-fused":"cpu-legacy",xfb_real_replay?"real-replay":xfb_raw_edges?"raw-edges":xfb_gpu_probe?"fixture":"actual");
    }
    const u64 lp_present=nx_lp_begin();
    queue_may_have_work=true;
    dkQueuePresentImage(queue,swap,slot);
    nx_lp_end(NXLP_PRESENT,lp_present);
    gpu_wait();
    if(xfb_bench){
        XfbBench *t=&xfb_bench_time[fused];
        t->prepare+=t1-t0;t->submit+=nx_monotonic_ticks()-t1;++t->frames;
    }
    ++presents;
    nx_gpu_progress();
    if(presents<=4||(!(presents%60)&&game_draws!=draws_at_present))
        nx_log("GX XFB present #%" PRIu64 " real draws=%" PRIu64 " (+%" PRIu64 ") %ux%u EA=%08X scanout=%s",
               presents,game_draws,game_draws-draws_at_present,w,h,dest,fused?"cpu-fused":"cpu-legacy");
    draws_at_present=game_draws;
}
static void present_xfb(const u8 *rgba,u32 sx,u32 sy,u32 w,u32 h,u32 dest,u32 stride) {
    if((w&1)||w*2u>stride||!stride||h>MEM_SIZE/stride)
        nx_fail(NULL,0,"GX XFB invalid extent %ux%u stride=%u",w,h,stride);
    const u64 lp_cpu=nx_lp_begin();
    static bool conversion_tested;
    if(!conversion_tested){xfb_conversion_check();conversion_tested=true;}
    u8 *xfb=ppc_ram_span(dest,stride*h,1);
    for(u32 y=0;y<h;y++)
        pack_xfb(rgba+((sy+y)*EW+sx)*4,xfb+y*stride,w);
    present_packed_xfb(xfb,w,h,dest,stride,lp_cpu);
    if(!xfb_real_replay&&!xfb_bench)store_frame(rgba+(sy*EW+sx)*4,EW*4,w,h);
}

static void report_state(const char *event) {
    nx_log("GX %s BF00=%06X VF50=%08X VF60=%08X XF3F=%08X",event,BP(0),g_gx.vcd_lo,g_gx.vcd_hi,XF(0x103F));
    nx_log("GX BP depth=%06X blend=%06X alpha=%06X src=%06X size=%06X dst=%06X stride=%06X yscale=%06X",BP(0x40),BP(0x41),BP(0xF3),BP(0x49),BP(0x4A),BP(0x4B),BP(0x4D),BP(0x4E));
    for(unsigned i=0;i<16;i++)nx_log("TEV %u order=%06X C=%06X A=%06X K=%06X",i,BP(0x28+i/2),BP(0xC0+i*2),BP(0xC1+i*2),BP(0xF6+i/2));
}

/* Fixture only: the exact old full-fence path and the new already-idle
 * VI path, after a real acquire/copy/present and final required fence. */
static void vi_idle_smoke(void){
    enum { N=96 };
    const u64 waits=queue_waits,idle=vi_idle_elided,busy=vi_busy_fenced;
    u64 us[4]={0};
    for(unsigned lane=0;lane<4;++lane){
        const u64 start=nx_monotonic_ticks();
        if(lane==0||lane==3){for(unsigned i=0;i<N;++i)gxb_sync();}
        else{for(unsigned i=0;i<N;++i)gxb_retrace_sync();}
        us[lane]=(nx_monotonic_ticks()-start)*1000000u/nx_ticks_hz();
    }
    if(queue_may_have_work||pending_draws||vi_busy_fenced!=busy||
       queue_waits!=waits+2u*N||vi_idle_elided!=idle+2u*N)
        nx_fail(NULL,0,"VI idle fence ownership/count regression");
    nx_log("[vi-idle-fence-pass] pending_xfb_fenced=1 idle_elided=%u old_us=%llu/%llu new_us=%llu/%llu N=%u",
        2u*N,(unsigned long long)us[0],(unsigned long long)us[3],
        (unsigned long long)us[1],(unsigned long long)us[2],N);
}

/* Fixture only: same production scanout/present, padded XFB, nonzero crop.
 * Synthetic pixels; no proprietary game input or mode changes. */
static void xfb_display_smoke(void){
    if(!g_mem)ppc_mem_init();
    const unsigned sx=31,sy=17,w=512,h=464,stride=1088;
    const u32 dest=0x100000u;
    u8 *rgba=malloc(EW*EH*4u);
    if(!rgba)nx_fail(NULL,0,"could not allocate XFB fixture");
    for(unsigned y=0;y<EH;y++)for(unsigned x=0;x<EW;x++){
        u8 *p=rgba+((size_t)y*EW+x)*4u;
        p[0]=(u8)(x*3u+y*11u);p[1]=(u8)(x*5u-y*3u);p[2]=(u8)(x^y);p[3]=255;
    }
    u8 *xfb=ppc_ram_span(dest,stride*h,1);
    memset(xfb,0xC5,stride*h);
    xfb_fixture_fused=true;xfb_gpu_probe=true;
    present_xfb(rgba,sx,sy,w,h,dest,stride);
    xfb_gpu_probe=false;
    vi_idle_smoke();
    u8 legacy[EW*2];
    for(unsigned y=0;y<h;y++){
        pack_xfb_scalar(rgba+((sy+y)*EW+sx)*4u,legacy,w);
        if(memcmp(legacy,xfb+y*stride,w*2u))nx_fail(NULL,0,"XFB guest packed changed at row %u",y);
        for(unsigned x=w*2u;x<stride;x++)if(xfb[y*stride+x]!=0xC5u)
            nx_fail(NULL,0,"XFB padding overwritten y=%u x=%u",y,x);
    }
    nx_log("[xfb-guest-pass] exact %u YUYV bytes and %u padding bytes",w*2u*h,(stride-w*2u)*h);

    /* Beyond RGB-derived values: exercise every byte including signed
     * BT.601 edge cases, padded stride, first/last rows and alpha-zero bars. */
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w*2u;++x)
        xfb[y*stride+x]=(u8)((x*79u+y*101u)^((x+y)<<4));
    const u32 first=ld32(dest),last=ld32(dest+(h-1u)*stride+w*2u-4u);
    xfb_raw_edges=true;xfb_gpu_probe=true;
    present_packed_xfb(xfb,w,h,dest,stride,0);
    xfb_raw_edges=false;xfb_gpu_probe=false;
    if(ld32(dest)!=first||ld32(dest+(h-1u)*stride+w*2u-4u)!=last||
       xfb[(h-1u)*stride+w*2u]!=0xc5u)
        nx_fail(NULL,0,"GPU scanout modified guest XFB or padding");

    /* Optional local fixture points at a preexisting genuine game EFB. No
     * new game capture is exported and the original game is not booted. */
    FILE *f=fopen(NX_APP "/qa-xfb-real-efb.rgba","rb");
    u32 bench_stride=stride;
    if(f){
        for(unsigned y=0;y<h;++y)
            if(fread(rgba+((sy+y)*EW+sx)*4u,1,w*4u,f)!=w*4u)
                nx_fail(NULL,0,"real EFB replay has wrong length");
        const bool extra=fgetc(f)!=EOF;
        if(fclose(f)||extra)nx_fail(NULL,0,"real EFB replay contains extra bytes");
        xfb_real_replay=true;xfb_gpu_probe=true;bench_stride=w*2u;
        present_xfb(rgba,sx,sy,w,h,dest,bench_stride);
        xfb_gpu_probe=false;
    }
    /* Warm each branch outside the timer. Both then use the real, unchanged
     * CPU upload/copy/fence. ABBA, no readback in timed loops. */
    xfb_probe_legacy_cpu=true;
    present_packed_xfb(xfb,w,h,dest,bench_stride,0);
    xfb_probe_legacy_cpu=false;
    present_packed_xfb(xfb,w,h,dest,bench_stride,0);
    xfb_bench=true;
    for(unsigned lane=0;lane<4;++lane){
        xfb_probe_legacy_cpu=lane==0||lane==3;
        for(unsigned i=0;i<4;++i)present_packed_xfb(xfb,w,h,dest,bench_stride,0);
    }
    xfb_probe_legacy_cpu=false;xfb_bench=false;xfb_real_replay=false;xfb_fixture_fused=false;
    if(xfb_bench_time[0].frames!=8u||xfb_bench_time[1].frames!=8u)
        nx_fail(NULL,0,"XFB legacy/fused CPU comparative frame count mismatch");
    const u64 hz=nx_ticks_hz();
    nx_log("[xfb-fused-timing] frames_each=8 stride=%u old_prepare_us=%llu fused_prepare_us=%llu old_transport_us=%llu fused_transport_us=%llu",bench_stride,
        (unsigned long long)(xfb_bench_time[0].prepare*1000000u/hz),
        (unsigned long long)(xfb_bench_time[1].prepare*1000000u/hz),
        (unsigned long long)(xfb_bench_time[0].submit*1000000u/hz),
        (unsigned long long)(xfb_bench_time[1].submit*1000000u/hz));
    free(rgba);
}
u64 nx_gx_present_count(void) { return presents; }
void gxb_sync(void) { if(queue)gpu_wait(); }
void gxb_pump_messages(void) {}
#include "gx_draw.inc"

static void efb_texture_copy(u32 ctl,u32 dest,u32 x,u32 y,u32 w,u32 h,u32 pitch) {
    NxEfbCopy p;
    const u32 pe=BP(0x43)&7u, f0=BP(0x53), f1=BP(0x54);
    if(!nx_efb_copy_plan(&p,x,y,w,h,EW,EH,ctl,pe,pitch,f0,f1)){
        report_state("unsupported texture EFB copy");
        nx_fail(NULL,0,"GX EFB texture copy BP52=%06X PE=%u EA=%08X filter=%06X/%06X pitch=%u",
                ctl,pe,dest,f0,f1,pitch);
    }
    u8 *dst=ppc_ram_span(dest,(u32)p.span,1);
    nx_efb_copy_encode(&p,dst,read_efb());
    static unsigned count;
    if(++count<=8 || !(count%120)){
        /* Count nonzero output separately from contents; no guest bytes
         * are logged except an aggregate checksum of the written blocks. */
        u32 hash=2166136261u; unsigned nonzero=0;
        for(unsigned row=0;row<p.rows;row++)for(unsigned i=0;i<p.cols*p.tile;i++){
            u8 b=dst[row*pitch+i]; hash=(hash^b)*16777619u; nonzero+=b!=0;
        }
        nx_log("GX EFB texture #%u BP52=%06X PE=%u (%u,%u %ux%u)->%ux%u fmt=%u EA=%08X pitch=%u span=%u filter=%u/%u/%u nonzero=%u hash=%08X",
               count,ctl,pe,x,y,w,h,p.w,p.h,p.fmt,dest,pitch,(u32)p.span,
               p.weights[0],p.weights[1],p.weights[2],nonzero,hash);
    }
    if(ctl&(1u<<11)){
        const u32 ar=BP(0x4F),gb=BP(0x50),blend=BP(0x41);
        const u32 mask=(blend&8u?7u:0u)|(blend&16u&&pe==1?8u:0u);
        const bool z=(BP(0x40)&16u)!=0;
        if(!mask&&!z)return;
        begin();
        dkCmdBufBindRenderTarget(cmd,&efb_view,&depth_view);
        DkViewport vp={0,0,EW,EH,0,1}; DkScissor sc={x,y,w,h};
        dkCmdBufSetViewports(cmd,0,&vp,1);dkCmdBufSetScissors(cmd,0,&sc,1);
        if(mask)dkCmdBufClearColorFloat(cmd,0,mask,(ar&255)/255.0f,((gb>>8)&255)/255.0f,
                                      (gb&255)/255.0f,((ar>>8)&255)/255.0f);
        if(z)dkCmdBufClearDepthStencil(cmd,true,(BP(0x51)&0xFFFFFFu)/16777215.0f,0,0);
        submit();
    }
}

void gxb_efb_copy(u32 bp52,u32 dest) {
    u32 tl=BP(0x49), sz=BP(0x4A);
    u32 sx=tl&0x3FF,sy=(tl>>10)&0x3FF,w=(sz&0x3FF)+1,h=((sz>>10)&0x3FF)+1;
    if(sx>=EW||sy>=EH||w>EW-sx||h>EH-sy)nx_fail(NULL,0,"GX EFB copy rectangle %u,%u %ux%u",sx,sy,w,h);
    if(!(bp52&(1u<<14))) {
        init();
        efb_texture_copy(bp52,dest,sx,sy,w,h,(BP(0x4D)&0x3FFu)*32u);
        return;
    }
    if((BP(0x4E)&0x1FF)!=0x100)nx_fail(NULL,0,"GX XFB nonunity yscale %06X",BP(0x4E));
    init();
    const u8 *rgba=read_efb();
    present_xfb(rgba,sx,sy,w,h,dest,(BP(0x4D)&0x3FFu)*32u);
    if(bp52&(1u<<11)){
        const u32 ar=BP(0x4F),gb=BP(0x50);
        efb_clear((ar&255)/255.0f,((gb>>8)&255)/255.0f,(gb&255)/255.0f,((ar>>8)&255)/255.0f,
                  (BP(0x51)&0xFFFFFFu)/16777215.0f);
    }
}
void gxb_cleanup(void) {
    if(queue)dkQueueWaitIdle(queue);
    if(swap)dkSwapchainDestroy(swap);
    for(unsigned i=0;i<CMD_SLOTS;i++)if(cmd_slots[i])dkCmdBufDestroy(cmd_slots[i]);
    if(queue)dkQueueDestroy(queue);
    draw_cleanup();
    const DkMemBlock blocks[]={efb_mem,depth_mem,fb_mem[0],fb_mem[1],cmd_mem,read_mem,present_mem,shader_mem,dummy_mem};
    for(unsigned i=0;i<sizeof blocks/sizeof blocks[0];i++)if(blocks[i])dkMemBlockDestroy(blocks[i]);
    if(dev)dkDeviceDestroy(dev);
    ready=false;
}
