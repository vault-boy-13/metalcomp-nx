"""Checked local transformations of the selected GPLv3 Route D OS/runtime files."""
from __future__ import annotations

from pathlib import Path

from nx.adapt import SOURCE, bounded, replace, update
from nx.card_adapt import nx_card

RUNTIME_FILES = tuple(f"d/runtime/{name}" for name in ("rt.h", "sched.c", "hle_os.c", "hle_dvd.c", "hle_card.c"))


def nx_rt(raw: str) -> str:
    raw = replace(raw, 'void rt_fatal(const char *fmt, ...);',
                  '_Noreturn void rt_fatal(const char *fmt, ...) __attribute__((format(printf, 1, 2)));')
    raw = replace(raw, r"#define LOG(...) do { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } while (0)",
                  "void nx_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));\n"
                  "#define LOG(...) nx_log(__VA_ARGS__)")
    return raw


def nx_scheduler(raw: str) -> str:
    raw = bounded(raw, "#define WIN32_LEAN_AND_MEAN", "/* ---- threads",
        r"""#include "nx.h"
#include "fiber.h"
#include "nx_timebase.h"
#include <inttypes.h>

static u64 nx_tb_epoch, nx_tb_freq;
void nx_guest_clock_init(void) {
    nx_tb_freq = nx_ticks_hz();
    nx_tb_epoch = nx_monotonic_ticks();
    if (!nx_tb_freq) nx_fail(NULL, 0, "native timebase frequency is zero");
    nx_log("Native counter Hz=%llu guest TB Hz=%llu exact 135/64=%u",
        (unsigned long long)nx_tb_freq,(unsigned long long)TB_HZ,nx_tb_freq==19200000u && TB_HZ==40500000u);
}
u64 tb_now(void) {
    return nx_tb_freq ? nx_tb_exact_ticks(nx_monotonic_ticks() - nx_tb_epoch,nx_tb_freq,TB_HZ) : 0;
}
u64 ppc_timebase(void) { return tb_now(); }

static NxFiber *current_fiber(void) {
    NxFiber *result = calloc(1, sizeof *result);
    if (!result) rt_fatal("out of memory allocating native continuation state");
    return result;
}
static NxFiber *create_fiber(void (*fn)(void *), void *arg) {
    NxFiber *result = current_fiber();
    if (!nx_fiber_init(result, 1u << 20, fn, arg)) {
        free(result);
        rt_fatal("could not allocate native guest-thread stack");
    }
    return result;
}
static void release_fiber(NxFiber *f) {
    if (f) { nx_fiber_release(f); free(f); }
}

""")
    raw = replace(raw, "void *fiber;", "NxFiber *fiber;")
    raw = replace(raw, "static HThread *g_threads, *g_cur, *g_dead;",
                  "static HThread *g_threads, *g_cur, *g_dead;\nstatic PPCContext *g_callback_ctx;")
    raw = replace(raw, "return &g_cur->ctx;", "return g_cur ? &g_cur->ctx : NULL;")
    raw = replace(raw, "static VOID CALLBACK fiber_main(LPVOID p)",
                  "static void fiber_main(void *p)")
    raw = replace(raw, "    fn(&t->ctx);",
                  '    nx_checkpoint(&t->ctx, t->entry, "guest thread entry");\n    fn(&t->ctx);')
    raw = replace(raw, "    HThread *prev = g_cur;\n    g_cur = t;",
                  '    HThread *prev = g_cur;\n    if (t != prev && g_in_irq)\n'
                  '        nx_fail(nx_diagnostic_context(), 0, "guest thread switch attempted within IRQ");\n'
                  '    if (t != prev && (!prev || !prev->fiber)) rt_fatal("missing previous continuation");\n'
                  '    g_cur = t;')
    raw = bounded(raw, "    if (!t->fiber) {", "    /* voltamos a rodar", r"""
    if (!t->fiber) t->fiber = create_fiber(fiber_main, t);
    if (!nx_fiber_ok(t->fiber)) rt_fatal("invalid native continuation for guest thread %08X", t->guest);
    nx_checkpoint(&t->ctx, t->entry, "guest thread switch");
    nx_fiber_swap(&prev->fiber->frame, &t->fiber->frame);
    if (!nx_fiber_ok(prev->fiber)) rt_fatal("native stack guard failed after resume");

""")
    raw = replace(raw, "DeleteFiber(d->fiber);", "release_fiber(d->fiber);")
    raw = replace(raw, "        gx_kick();\n        gx_poll_async();\n        mmio_dsp_poll();",
                  "        mmio_dsp_poll();\n        nx_aux_check(&g_cur->ctx);")
    raw = replace(raw, "gx_idle_wait(1);", "nx_idle_wait(1);")
    raw = replace(raw, "    tb_init();\n    HThread *t = (HThread *)calloc(1, sizeof *t);\n"
                       "    t->fiber = ConvertThreadToFiber(NULL);",
                  "    HThread *t = (HThread *)calloc(1, sizeof *t);\n"
                  '    if (!t) rt_fatal("out of memory allocating main guest context");\n'
                  "    t->fiber = current_fiber();")
    raw = replace(raw, "        t = (HThread *)calloc(1, sizeof *t);\n        t->next",
                  "        t = (HThread *)calloc(1, sizeof *t);\n"
                  '        if (!t) rt_fatal("out of memory allocating guest context");\n'
                  "        t->next")
    raw = replace(raw, "DeleteFiber(t->fiber);", "release_fiber(t->fiber);")
    raw = replace(raw, "    gx_kick(); /* quem dorme pode estar esperando a GPU (GXDrawDone, tokens) */",
                  '    if (g_in_irq) nx_fail(c, 0, "OSSleepThread reached in IRQ/callback");')
    raw = replace(raw, "    while (*pp != t) pp = &(*pp)->next;",
                  '    while (*pp && *pp != t) pp = &(*pp)->next;\n'
                  '    if (!*pp) rt_fatal("active guest thread is not in scheduler list");')
    raw = bounded(raw, "    while (!best) {", "    rt_fatal(\"thread terminada", r"""
    while (!best) {
        nx_aux_check(c);
        deliver_events(c, 1);
        best = pick_ready();
        if (!best) nx_idle_wait(1);
    }
    switch_to(best);
""")
    raw = replace(raw, "    Event *e = (Event *)malloc(sizeof *e);\n    e->when",
                  "    Event *e = (Event *)malloc(sizeof *e);\n"
                  '    if (!e) rt_fatal("out of memory allocating guest event");\n    e->when')
    raw = replace(raw, "    if (!f) rt_fatal(\"callback para %08X sem função\", fn);",
                  '    if (!f) nx_fail(c, fn, "unresolved guest callback %08X", fn);')
    raw = replace(raw, "    f(&tmp);\n}",
                  """    PPCContext *previous = g_callback_ctx;
    g_callback_ctx = &tmp;
    nx_checkpoint(&tmp, fn, "guest callback");
    f(&tmp);
    g_callback_ctx = previous;
}""")
    raw = replace(raw, "static void deliver_events(PPCContext *c, int force);",
                  "static void deliver_events(PPCContext *c, int force, bool bink);")
    raw = replace(raw, "deliver_events(&g_cur->ctx, 1);", "deliver_events(&g_cur->ctx, 1, false);")
    raw = replace(raw, "deliver_events(c, 1);", "deliver_events(c, 1, false);")
    raw = replace(raw, "static void deliver_events(PPCContext *c, int force) {",
                  "static void deliver_events(PPCContext *c, int force, bool bink) {\n"
                  "    if(nx_lp_active){++nx_lp_deliver[0]; if(g_in_irq)++nx_lp_deliver[1];}")
    raw = replace(raw, "        e->fn(c, e->data);", r"""
        if(nx_lp_active){
            const u64 stamp=nx_lp_begin();
            nx_lp_event_active=bink?2:1;
            e->fn(c,e->data);
            nx_lp_event_active=0;
            nx_lp_event_note(e->fn,e->fn==irq_event?(u32)e->data+1u:0u,bink,stamp);
        }else e->fn(c,e->data);""")
    raw = replace(raw,"    guest_callback(c, handler, (u32)n, ld32(0x800000D4), 0);", r"""
    if(nx_lp_active&&(n==5u||n==7u)){
        static u32 prior[2];
        const unsigned k=n==7u;
        if(prior[k]!=handler){
            prior[k]=handler;
            nx_log("[mst-irq-handler] irq=%u guest=%08X",(u32)n,handler);
        }
    }
    guest_callback(c, handler, (u32)n, ld32(0x800000D4), 0);""")
    raw = replace(raw, 'void sched_poll(PPCContext *c) {\n    gx_poll_async();\n    mmio_dsp_poll();\n    deliver_events(c, 0);\n    if (g_need_resched && !g_in_irq && g_sched_disabled == 0) maybe_preempt();\n}',
                  'void sched_poll(PPCContext *c) {\n    const bool nx_lpb = nx_lp_active && c->lr == 0x8036DB78u && nx_lp_bink_owned(c);\n    const u64 nx_full = nx_lpb ? nx_lp_begin() : 0;\n    const u64 nx_lp = nx_lp_poll_begin();\n    mmio_dsp_poll();\n    nx_aux_check(c);\n    const u64 nx_events = nx_lpb ? nx_lp_begin() : 0;\n    deliver_events(c, 0, nx_lpb);\n    if(nx_events)nx_lp_end(NXLP_BINK_EVENT,nx_events);\n    if(nx_lp)nx_lp_end(NXLP_POLL,nx_lp);\n    if (g_need_resched && !g_in_irq && g_sched_disabled == 0) maybe_preempt();\n    if(nx_full)nx_lp_end(NXLP_BINK_POLL,nx_full);\n}')
    raw += r"""
PPCContext *nx_diagnostic_context(void) {
    return g_callback_ctx ? g_callback_ctx : sched_current_ctx();
}

void nx_sched_state(void) {
    unsigned threads = 0, events = 0;
    for (HThread *t = g_threads; t; t = t->next) ++threads;
    for (Event *e = g_events; e; e = e->next) ++events;
    nx_log("scheduler: thread=%08X state=%d prio=%d threads=%u events=%u irq=%d disabled=%d TB=%" PRIu64,
           g_cur ? g_cur->guest : 0, g_cur ? g_cur->state : 0,
           g_cur ? g_cur->prio : 0, threads, events, g_in_irq, g_sched_disabled, tb_now());
}

void nx_sched_check(void) {
    if (g_cur && g_cur->fiber && !nx_fiber_ok(g_cur->fiber))
        rt_fatal("native stack guard failed");
}

void nx_sched_cleanup(void) {
    /* Only the suspended guest stacks are freed, from the diagnostic supervisor. */
    while (g_events) {
        Event *e = g_events;
        g_events = e->next;
        free(e);
    }
    while (g_threads) {
        HThread *t = g_threads;
        g_threads = t->next;
        release_fiber(t->fiber);
        free(t);
    }
    while (g_dead) {
        HThread *t = g_dead;
        g_dead = t->next;
        release_fiber(t->fiber);
        free(t);
    }
    g_cur = NULL;
    g_callback_ctx = NULL;
}
"""
    raw = replace(raw, "como fibers do Windows", "como continuations AArch64 do Horizon")
    return raw


def nx_os(raw: str) -> str:
    raw = raw[:raw.index("/* ---- controle (PAD)")]
    raw = bounded(raw, "#define WIN32_LEAN_AND_MEAN", "/* ---- OSReport", '#include "nx.h"\n\n')
    raw = bounded(raw, "    size_t n = strlen(s);", "void hle_OSPanic", r"""
    size_t n = strnlen(s, 512);
    nx_log("[OSReport] %.*s", (int)(n && s[n - 1] == '\n' ? n - 1 : n), s);
}

""")
    raw = replace(raw, '    rt_fatal("OSPanic em %s:%u: %s", file, line, msg);',
                  '    nx_fail(c, 0, "OSPanic at %.160s:%u: %.384s", file, line, msg);')
    raw = bounded(raw, "void hle_OSResetSystem", "/* ---- alarmes", r"""
void hle_OSResetSystem(PPCContext *c) {
    char message[96];
    snprintf(message, sizeof message, "OSResetSystem(%u, %08X, %u)", ARG(0), ARG(1), ARG(2));
    nx_guest_exit(c, 0, message);
}

/* Explicit isolated QA equivalent of Route D MA_SKIP_MOVIES and MA_LEVEL.
 * Default path always executes original game logic; no profile state injection. */
static int qa_scenario_read,qa_short_movies,qa_level=-1;
static void qa_scenario(void) {
    if(qa_scenario_read)return;
    qa_scenario_read=1;
    char line[80]={0};
    FILE *f=fopen(NX_APP "/qa-pad.enabled","rb");
    if(!f)return;
    bool enabled=fgets(line,sizeof line,f)&&!strncmp(line,"Metalcomp-NX QA v1",18);
    fclose(f);
    if(!enabled)return;
    f=fopen(NX_APP "/qa-scenario.cfg","rb");
    if(!f)return;
    int movie,level;char extra;
    if(fgets(line,sizeof line,f)&&sscanf(line,"%d %d %c",&movie,&level,&extra)==2 &&
       (movie==0||movie==1||movie==2) && (level==-1||level==5||level==13||level==21)){
        qa_short_movies=movie;qa_level=level;
        nx_stage("qa-scenario","EXPLICIT diagnostic only: shorten movies=%d forced level=%d",movie,level);
    }else nx_fail(NULL,0,"invalid explicit QA scenario config");
    fclose(f);
}
static void qa_guest_string(u32 ea,char *output,unsigned size) {
    unsigned i=0;
    for(;i+1<size;i++){output[i]=(char)ld8(ea+i);if(!output[i])break;}
    output[i]=0;
}
void hle_Level_FindIndex(PPCContext *c) {
    qa_scenario();
    const u32 lr=c->lr,title=ARG(0);
    f_801B0A74_orig(c);
    if(lr!=0x801B0B48u)return;
    char name[160];qa_guest_string(title,name,sizeof name);
    nx_stage("level","Original level request: %s entry=%d",name,(s32)c->r[3]);
    if(qa_level>=0&&(s32)c->r[3]>=1){
        const u32 entry=ld32(0x803C93C0u+44u*(u32)qa_level);
        if(entry)qa_guest_string(entry,name,sizeof name);else strcpy(name,"?");
        nx_stage("qa-level","Explicit QA redirect: %s entry=%d",name,qa_level);
        c->r[3]=(u32)qa_level;qa_level=-1;
    }
}
void hle_OSGetSoundMode(PPCContext *c) { f_8033EB04_orig(c); }
void hle_BinkOpen(PPCContext *c) {
    qa_scenario();
    char path[160];qa_guest_string(ARG(0),path,sizeof path);
    if(!strcmp(path,"movies/gc_Loading2.bik")) nx_lp_open();
    else if(!strcmp(path,"movies/gc_License.bik")) nx_lp_close();
    nx_movie_pcm_open(c,path);
    nx_stage("bink-open","Original BinkOpen path=%s",path);
    f_80368A50_orig(c);
    nx_movie_pcm_opened(c);
    /* Gameplay QA skips only already-tested presentation films and the
     * known long campaign intro. Keep both loading animations and their
     * resource-pump timing intact. The original Open always runs first. */
    const bool qa_presentation=qa_short_movies==2&&(
        !strcmp(path,"movies/gc_License.bik")||!strcmp(path,"movies/GC_VUG_Logo.bik")||
        !strcmp(path,"movies/GC_SOL_logo.bik")||!strcmp(path,"movies/GC_SAS_Logo.bik")||
        !strcmp(path,"movies/gc_intro$.bik"));
    if((qa_short_movies==1||qa_presentation)&&c->r[3]){
        u32 count=ld32(c->r[3]+8);
        st32(c->r[3]+8,1);
        nx_stage("qa-movie","Explicit donor QA cap: %s after successful original open, frames=%u->1",
                 path,count);
    }
}

""")
    return raw


def nx_dvd(raw: str) -> str:
    raw = replace(raw, '#include "rt.h"', '#include "nx.h"')
    raw = bounded(raw, "        if (!disc_read(off,", "    } else if (cmd == CMD_READ_ID)", r"""
        nx_dvd_read_notice(off, len, c);
        if (!disc_read(off, ppc_ram_span(addr, len, 1), len))
            nx_fail(c, 0, "DVD I/O failed at %08X len=%X to %08X", off, len, addr);
        g_dvd_bytes += len;
""")
    raw = replace(raw, "        disc_read(0, host_ptr(addr), 0x20);",
                  '        if (!disc_read(0, ppc_ram_span(addr, 0x20, 1), 0x20))\n'
                  '            nx_fail(c, 0, "DVDReadDiskID: image read failed");')
    raw = replace(raw, "memset(host_ptr(addr), 0, 0x20);", "memset(ppc_ram_span(addr, 0x20, 1), 0, 0x20);")
    raw = replace(raw, "    st32(block + CB_COMMAND, cmd);",
                  "    (void)ppc_ram_span(block, 0x2Cu, 1);\n    st32(block + CB_COMMAND, cmd);")
    raw = replace(raw, "void hle_DVDResume(PPCContext *c) { (void)c; }\nvoid hle_DVDReset(PPCContext *c) { (void)c; }\n", "")
    return raw


def prepare_runtime(work: Path, pinned: dict[str, Path], hles: dict[str, int]) -> tuple[list[Path], dict]:
    source_specs = ((RUNTIME_FILES[0], nx_rt), (RUNTIME_FILES[1], nx_scheduler),
                    (RUNTIME_FILES[2], nx_os), (RUNTIME_FILES[3], nx_dvd), (RUNTIME_FILES[4], nx_card))
    runtime = work / "runtime"
    paths = []
    actual = set()
    import re
    for name, patch in source_specs:
        output = runtime / Path(name).name
        value = patch(pinned[name].read_text(encoding="utf-8"))
        actual.update(re.findall(r"^void (hle_[A-Za-z0-9_]+)\(", value, re.M))
        update(output, "/* Local NX adaptation of locked GPLv3 Route D " + name.removeprefix("d/") + ". */\n" + value)
        if output.suffix == ".c":
            paths.append(output)
    actual.update(re.findall(r'^void (hle_[A-Za-z0-9_]+)\(', (SOURCE/'pad.c').read_text(encoding='utf-8'), re.M))
    if actual - hles.keys():
        raise ValueError(f"Unpaired runtime HLE implementations: {actual - hles.keys()}")
    remaining = {n: ea for n, ea in hles.items() if n not in actual}
    diag = ['#include "nx.h"', "", "/* Terminal diagnostic boundaries: no return, no synthetic success. */"]
    for name, ea in sorted(remaining.items()):
        text = name[4:]
        diag += [f"void {name}(PPCContext *c) {{",
                 f'    nx_checkpoint(c, 0x{ea:08X}u, "{text}");',
                 f'    nx_fail(c, 0x{ea:08X}u, "unimplemented HLE: {text}");',
                 "}"]
    output = runtime / "hle_boundaries.c"
    update(output, "\n".join(diag) + "\n")
    return paths + [output], {"active": sorted(actual), "terminal": sorted(remaining)}
