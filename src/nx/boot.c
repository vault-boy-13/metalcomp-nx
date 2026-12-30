/* Raw-disc IPL handoff, following the active Route D runtime/main.c path. */
#include <stdio.h>
#include <inttypes.h>
#include <errno.h>
#include <limits.h>
#if defined(METALCOMP_HOST_TEST)
#include "host_sha.h"
#else
#include <switch/crypto/sha256.h>
#endif
#include "nx.h"
#include "boot_pin.h"

static FILE *image;
static u64 image_size;
static u32 loaded_dol, fst_offset, fst_size, fst_max;
static u8 boot[0x440];
static u8 chunk[0x40000];
static unsigned dvd_reads;

static u32 be32(const u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

static bool fits(u64 off, u64 len, u64 limit) {
    return off <= limit && len <= limit - off;
}

int disc_open(const char *path) {
    disc_close();
    image = fopen(path, "rb");
    if (!image) return 0;
    /* The only admitted raw GameCube image fits within even Win64's signed long. */
    long bytes;
    if (fseek(image, 0, SEEK_END) || (bytes = ftell(image)) < 0) {
        disc_close();
        return 0;
    }
    image_size = (u64)bytes;
    return 1;
}

void disc_close(void) {
    if (image) fclose(image);
    image = NULL;
    image_size = 0;
}

int disc_read(u64 offset, void *dst, u32 len) {
    if (!image || !fits(offset, len, image_size) || offset > LONG_MAX) return 0;
    const u64 seek_begin=nx_lp_begin();
    if(fseek(image,(long)offset,SEEK_SET)){
        if(seek_begin)nx_lp_io(offset,0,seek_begin,0);
        return 0;
    }
    const u64 read_begin=seek_begin?nx_monotonic_ticks():0;
    const size_t real=fread(dst,1,len,image);
    if(seek_begin)nx_lp_io(offset,(u32)real,seek_begin,read_begin);
    return real==len;
}

u32 disc_read32(u64 offset) {
    u8 b[4];
    if (!disc_read(offset, b, sizeof b))
        nx_fail(NULL, 0, "disc read failed at %08" PRIX64 " (%u bytes)", offset, (unsigned)sizeof b);
    return be32(b);
}

bool nx_hash_region(u64 begin, u64 length, u8 out[32], bool progress) {
    if (!image || !fits(begin, length, image_size) || begin > LONG_MAX || fseek(image, (long)begin, SEEK_SET))
        return false;
    Sha256Context sha;
    sha256ContextCreate(&sha);
    for (u64 offset = 0; offset < length;) {
        const size_t n = (length - offset < sizeof chunk) ? (size_t)(length - offset) : sizeof chunk;
        if (fread(chunk, 1, n, image) != n) return false;
        sha256ContextUpdate(&sha, chunk, n);
        offset += n;
        if (progress && (offset % (256u * 1024u * 1024u) == 0 || offset == length))
            nx_stage("iso-hash", "SD integrity: %" PRIu64 " / %" PRIu64 " MiB",
                     offset >> 20, length >> 20);
        if (progress && offset % (8u * 1024u * 1024u) == 0) nx_aux_check(NULL);
    }
    sha256ContextGetHash(&sha, out);
    return true;
}

static void require_hash(u64 offset, u64 len, const u8 expected[32], const char *part, bool progress) {
    u8 actual[32];
    if (!nx_hash_region(offset, len, actual, progress))
        nx_fail(NULL, 0, "read error during %s SHA-256 verification", part);
    if (memcmp(actual, expected, sizeof actual)) {
        char hex[65];
        for (unsigned i = 0; i < sizeof actual; ++i) snprintf(hex + i * 2, 3, "%02x", actual[i]);
        nx_fail(NULL, 0, "%s SHA-256 mismatch (found %s)", part, hex);
    }
}

void nx_load_disc(const char *path) {
    nx_stage("iso-open", "Open own raw GameCube image: %s", path);
    if (!disc_open(path))
        nx_fail(NULL, 0, "cannot open ISO at %s (errno %d); copy your GM5E7D rev 0 ISO", path, errno);
    if (image_size != NX_PIN_ISO_BYTES ||
            !disc_read(0, boot, sizeof boot) || be32(boot + 0x1C) != 0xC2339F3Du ||
            memcmp(boot, NX_PIN_GAME, 6) || boot[6] != NX_PIN_DISC || boot[7] != NX_PIN_REV)
        nx_fail(NULL, 0, "expected raw GM5E7D disc 0 rev 0, %" PRIu64 " bytes; found %" PRIu64,
                (u64)NX_PIN_ISO_BYTES, image_size);
    loaded_dol = be32(boot + 0x420);
    fst_offset = be32(boot + 0x424);
    fst_size = be32(boot + 0x428);
    fst_max = be32(boot + 0x42c);
    if (loaded_dol != NX_PIN_DOL_OFF || !fits(loaded_dol, NX_PIN_DOL_BYTES, image_size) ||
            fst_offset < 0x2440u || fst_size < 12 || fst_size > fst_max ||
            fst_max > MEM_SIZE - 0x3040u || !fits(fst_offset, fst_size, image_size) ||
            ((u64)fst_offset < (u64)loaded_dol + NX_PIN_DOL_BYTES &&
             (u64)loaded_dol < (u64)fst_offset + fst_size))
        nx_fail(NULL, 0, "invalid DOL / FST disc ranges");
    nx_stage("iso-revision", "GM5E7D disc %u rev %u, %" PRIu64 " bytes", boot[6], boot[7], image_size);
    require_hash(loaded_dol, NX_PIN_DOL_BYTES, nx_pin_dol_hash, "main.dol", false);
    nx_stage("iso-hash", "Verify full ISO and the pinned main.dol from SD");
    require_hash(0, image_size, nx_pin_iso_hash, "ISO", true);
    nx_stage("iso-verified", "ISO and main.dol SHA-256 match the build");
}

typedef struct {
    u32 off, ea, size;
} Section;

static bool cached_span(u32 ea, u32 size) {
    return ea >= 0x80000000u && ea < 0x80000000u + MEM_SIZE &&
           size <= (0x80000000u + MEM_SIZE) - ea;
}

static bool overlaps(u32 a, u32 an, u32 b, u32 bn) {
    return an && bn && (u64)a < (u64)b + bn && (u64)b < (u64)a + an;
}

u32 nx_load_guest_ram(void) {
    u8 header[0x100];
    if (!disc_read(loaded_dol, header, sizeof header)) nx_fail(NULL, 0, "DOL header read failed");
    u32 bss = be32(header + 0xD8), bss_n = be32(header + 0xDC), entry = be32(header + 0xE0);
    u32 fst_ea = (0x80000000u + MEM_SIZE - fst_max) & ~0x1Fu;
    u32 bi2_ea = (fst_ea - 0x2000u) & ~0x1Fu;
    Section sec[18];
    unsigned count = 0;
    bool entry_in_text = false;
    if (!cached_span(bi2_ea, 0x2000) || !cached_span(fst_ea, fst_max) ||
            (bss_n && (!cached_span(bss, bss_n) || overlaps(bss, bss_n, bi2_ea, fst_max + 0x2000u))) ||
            entry != NX_PIN_ENTRY || (entry & 3))
        nx_fail(NULL, entry, "invalid DOL entry, BSS or BootInfo ranges");
    for (unsigned i = 0; i < 18; ++i) {
        sec[i] = (Section){be32(header + i * 4), be32(header + 0x48 + i * 4), be32(header + 0x90 + i * 4)};
        const Section s = sec[i];
        if (!s.size) continue;
        if (s.off < sizeof header || s.ea < 0x80003100u || !fits(s.off, s.size, NX_PIN_DOL_BYTES) ||
                !cached_span(s.ea, s.size) || overlaps(s.ea, s.size, bi2_ea, fst_max + 0x2000u) ||
                (i < 7 && (((s.off | s.ea | s.size) & 3) || overlaps(s.ea, s.size, bss, bss_n))))
            nx_fail(NULL, entry, "invalid DOL segment %u at %08X +%X", i, s.ea, s.size);
        for (unsigned j = 0; j < i; ++j) {
            if (overlaps(s.off, s.size, sec[j].off, sec[j].size) ||
                    overlaps(s.ea, s.size, sec[j].ea, sec[j].size))
                nx_fail(NULL, entry, "DOL segments %u/%u overlap", i, j);
        }
        if (i < 7 && entry >= s.ea && entry - s.ea < s.size) entry_in_text = true;
        ++count;
    }
    if (!entry_in_text) nx_fail(NULL, entry, "entry not found in loaded executable text");
    /* The original DOL's broad BSS span includes later initialized data. Zero first. */
    if (bss_n) memset(ppc_ram_span(bss, bss_n, 1), 0, bss_n);
    for (unsigned i = 0; i < 18; ++i) {
        const Section s = sec[i];
        if (s.size && !disc_read((u64)loaded_dol + s.off, ppc_ram_span(s.ea, s.size, 1), s.size))
            nx_fail(NULL, entry, "short read of DOL section %u at %08X", i, s.ea);
    }
    nx_stage("dol-loaded", "%u DOL sections; BSS %08X+%X; entry %08X", count, bss, bss_n, entry);

    memcpy(ppc_ram_span(0x80000000u, 0x20, 1), boot, 0x20);
    if (!disc_read(fst_offset, ppc_ram_span(fst_ea, fst_size, 1), fst_size) ||
            !disc_read(0x440, ppc_ram_span(bi2_ea, 0x2000, 1), 0x2000))
        nx_fail(NULL, entry, "FST/bi2 read failed");
    u32 fst_entries = ld32(fst_ea + 8);
    if (ld32(fst_ea) != 0x01000000u || ld32(fst_ea + 4) != 0 ||
            !fst_entries || fst_entries > fst_size / 12)
        nx_fail(NULL, entry, "invalid GameCube FST root");
    static const struct { u32 off, val; } fields[] = {
        {0x20, 0x0D15EA5E}, {0x24, 1}, {0x28, MEM_SIZE}, {0x2C, 3},
        {0x30, 0}, {0xCC, 0}, {0xD0, 0x01000000}, {0xF0, MEM_SIZE},
        {0xF8, 162000000}, {0xFC, 486000000},
    };
    for (unsigned i = 0; i < sizeof fields / sizeof fields[0]; ++i)
        st32(0x80000000u + fields[i].off, fields[i].val);
    st32(0x80000034u, bi2_ea);
    st32(0x80000038u, fst_ea);
    st32(0x8000003Cu, fst_max);
    st32(0x800000F4u, bi2_ea);
    nx_stage("boot-info", "BootInfo 80000000 / FST %08X+%X (%u nodes) / bi2 %08X",
             fst_ea, fst_size, fst_entries, bi2_ea);
    return entry;
}

void nx_dvd_read_notice(u64 offset, u32 len, PPCContext *c) {
    if (overlaps((u32)offset, len, NX_PIN_REL_OFF, NX_PIN_REL_LEN))
        nx_fail(c, 0, "DVD reached Loader.rel (%08" PRIX64 "+%X); no verified AOT REL", offset, len);
    const unsigned n=++dvd_reads; if(n<=8||(n%64)==0)
        nx_log("DVD read #%u %08" PRIX64 "+%X", n, offset, len);
}
