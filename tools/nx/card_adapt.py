"""Checked local adaptation of the locked Route D GCI backend.
All records are scoped to this application's own slotA; no profile from Windows
or another game is used. Writes fail loudly and replace only after a checked close.
"""
from nx.adapt import replace, bounded

def nx_card(raw: str) -> str:
    raw=bounded(raw,"#define WIN32_LEAN_AND_MEAN","enum {",r"""
#include "nx.h"
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>

""")
    raw=replace(raw,'static const char *k_dir = "saves/slotA"; /* MA_SAVE_DIR troca (testes automáticos) */',
                'static const char *k_dir = NX_APP "/saves/slotA";')
    raw=bounded(raw,"static void save_file(CardFile *f)", "static int same_game",r"""
static void card_mkdir(void) {
    if(mkdir(k_dir,0777) && errno!=EEXIST) nx_fail(NULL,0,"CARD mkdir failed errno=%d",errno);
}
static void save_file(CardFile *f) {
    card_mkdir();
    char path[512], temp[540], backup[540];
    file_path(f,path,sizeof path);
    snprintf(temp,sizeof temp,"%s.tmp",path);
    snprintf(backup,sizeof backup,"%s.bak",path);
    struct stat saved;
    if(!stat(backup,&saved)) nx_fail(NULL,0,"CARD previous recovery backup exists");
    FILE *fp=fopen(temp,"wb");
    if(!fp) nx_fail(NULL,0,"CARD cannot create temporary GCI errno=%d",errno);
    int ok=(fwrite(f->dir,1,0x40,fp)==0x40 && fwrite(f->data,1,f->size,fp)==f->size &&
             fflush(fp)==0 && fsync(fileno(fp))==0);
    if(fclose(fp))ok=0;
    if(!ok) nx_fail(NULL,0,"CARD temporary GCI write/flush failed");
    bool had_old=stat(path,&saved)==0;
    if(had_old && rename(path,backup)) nx_fail(NULL,0,"CARD prior GCI backup failed");
    if(rename(temp,path)){
        if(had_old && rename(backup,path)) nx_fail(NULL,0,"CARD replacement and restore failed; preserved .bak");
        nx_fail(NULL,0,"CARD GCI replacement failed");
    }
    if(had_old && remove(backup)) nx_fail(NULL,0,"CARD backup cleanup failed; GCI preserved");
    snprintf(f->path,sizeof f->path,"%s",path);
}
static void load_all(void) {
    if(g_loaded) return;
    card_mkdir();
    DIR *dir=opendir(k_dir);
    if(!dir) nx_fail(NULL,0,"CARD open isolated slotA failed errno=%d",errno);
    struct dirent *entry;
    unsigned n=0, blocks=0;
    while((entry=readdir(dir))) {
        size_t len=strlen(entry->d_name);
        if(len<=4 || strcmp(entry->d_name+len-4,".gci")) continue;
        char path[512];
        if(snprintf(path,sizeof path,"%s/%s",k_dir,entry->d_name)>=(int)sizeof path)
            nx_fail(NULL,0,"CARD path too long");
        struct stat st;
        if(stat(path,&st) || !S_ISREG(st.st_mode)) nx_fail(NULL,0,"CARD invalid GCI file entry");
        FILE *fp=fopen(path,"rb");
        if(!fp) nx_fail(NULL,0,"CARD GCI open failed");
        CardFile f={0};
        if(fread(f.dir,1,0x40,fp)!=0x40) { fclose(fp); nx_fail(NULL,0,"CARD truncated GCI header"); }
        f.size=rd16be(f.dir+0x38)*SECTOR;
        bool duplicate=false;
        for(unsigned i=0;i<n;i++) if(!memcmp(g_files[i].dir,f.dir,6)&&!memcmp(g_files[i].dir+8,f.dir+8,32)) duplicate=true;
        if(!f.size || st.st_size!=(off_t)(0x40+f.size) || duplicate ||
            n>=MAX_FILES || blocks+f.size/SECTOR>USER_BLOCKS) {
            fclose(fp); nx_fail(NULL,0,"CARD invalid/duplicate/oversize GCI");
        }
        f.data=malloc(f.size);
        if(!f.data) { fclose(fp); nx_fail(NULL,0,"CARD alloc"); }
        size_t got=fread(f.data,1,f.size,fp);
        int closed=fclose(fp);
        if(got!=f.size || closed){free(f.data); nx_fail(NULL,0,"CARD GCI read failed");}
        snprintf(f.path,sizeof f.path,"%s",path);
        f.used=1;
        g_files[n++]=f;
        blocks+=f.size/SECTOR;
    }
    closedir(dir);
    g_loaded=1;
    nx_log("CARD slot A: %u GCI files / %u blocks, own SD save directory",n,blocks);
}
void nx_card_cleanup(void) {
    for(unsigned i=0;i<MAX_FILES;i++){free(g_files[i].data);g_files[i].data=NULL;g_files[i].used=0;}
}

static const char *card_name(u32 ea) {
    const char *name=(const char *)ppc_ram_span(ea,33,0);
    if(!memchr(name,0,33)) nx_fail(NULL,0,"CARD name not terminated");
    return name;
}

""")
    raw=replace(raw,"void hle_CARDInit(PPCContext *c) { (void)c; }","void hle_CARDInit(PPCContext *c) { (void)c; load_all(); }")
    raw=replace(raw,"    f->data = (u8 *)calloc(1, size);\n    save_file(f);",
                '    f->data = (u8 *)calloc(1, size);\n    if(!f->data) nx_fail(NULL,0,"CARD create out of memory");\n    save_file(f);')
    raw=raw.replace("(const char *)host_ptr(ARG(1))", "card_name(ARG(1))")
    raw=replace(raw,"memcpy(f->data + off, host_ptr(buf), len);","memcpy(f->data + off, ppc_ram_span(buf,len,0), len);")
    raw=replace(raw,"memcpy(host_ptr(buf), f->data + off, len);","memcpy(ppc_ram_span(buf,len,1), f->data + off, len);")
    raw=replace(raw,"    memcpy(host_ptr(st), f->dir + 8, 32);","    (void)ppc_ram_span(st,0x6C,1);\n    memcpy(host_ptr(st), f->dir + 8, 32);")
    raw=replace(raw,"    st32(fi + 0x00, (u32)chan);","    (void)ppc_ram_span(fi,0x12,1);\n    st32(fi + 0x00, (u32)chan);")
    raw=bounded(raw,"void hle_CARDFormat", "void hle_CARDOpen",r"""
void hle_CARDFormat(PPCContext *c) {
    if(ARG(0)!=0){RET(CARD_NOCARD);return;}
    load_all();
    /* A fresh virtual card already has a valid empty directory. Do not silently
     * erase a nonempty owner profile during a diagnostic boot. */
    if(used_blocks()) nx_fail(c,0,"CARDFormat refused on nonempty virtual slotA");
    RET(CARD_READY);
}

""")
    raw=replace(raw,"            remove(path);\n            free(g_files[no].data);",r"""
            char backup[540];
            snprintf(backup,sizeof backup,"%s.deleted",path);
            struct stat sb;
            if(!stat(backup,&sb) || rename(path,backup))
                nx_fail(c,0,"CARD delete backup failed; preserved GCI");
            free(g_files[no].data);""")
    raw=raw.replace("g_files[no].used = 0;\n            r", "g_files[no].used = 0;\n            g_files[no].data = NULL;\n            r")
    # Already served by original AOT code with virtual SRAM, not D's forced stereo result.
    raw=raw[:raw.index("/* SRAM:")]
    return raw
