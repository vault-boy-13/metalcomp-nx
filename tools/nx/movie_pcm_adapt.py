"""Read-only witnesses in exact guest TU028 and TU029; compiler stdin only."""
from pathlib import Path
from hashlib import sha256

WITNESSES = {
    "ppc_funcs_028.c": (
        "583c23ec0b92ce873d83fd38773b3c9e03ba67a136c2e39ccd06eed6b3f66222",
        "80366DD0", "5a4fba32d1b722a8dce1c3bc8da45915440282246ee7d9fa58e120f4dcfff67e",
        b"\n    extern unsigned nx_movie_pcm_epoch;\n    extern void nx_movie_pcm_mix(u32);"
        b"\n    if(__atomic_load_n(&nx_movie_pcm_epoch,__ATOMIC_ACQUIRE)) nx_movie_pcm_mix(c->r[3]);"),
    "ppc_funcs_029.c": (
        "9ca391a320436e83abca7995bf6a800e005fd69be32a9f2d04fbf5b1c3da4e7b",
        "80367DE0", "bef6e4ad5d4db60a0567014712b31d23039002f1f93d39c58c9bf865b97169b7",
        b"\n    extern unsigned nx_movie_pcm_epoch;\n    extern void nx_movie_pcm_bink(u32,u32);"
        b"\n    if(__atomic_load_n(&nx_movie_pcm_epoch,__ATOMIC_ACQUIRE)) nx_movie_pcm_bink(c->r[3],c->r[4]);"),
}


VOICE_STOP_END = "06413ce6ea8c7cd9ee8a4445d7ff9272331e474c9d8d1de4d2eb83220edeac32"


def prepare_movie_pcm(source: Path, earlier: bytes | None = None) -> bytes:
    raw=source.read_bytes()
    tu,ea,fn,observe=WITNESSES[source.name]
    anchor=f"void f_{ea}(PPCContext *__restrict c) {{".encode("ascii")
    if sha256(raw).hexdigest()!=tu or raw.count(anchor)!=1:
        raise ValueError(f"movie PCM witness needs exact original {source.name}")
    derived=raw if earlier is None else earlier
    if derived.count(anchor)!=1:
        raise ValueError(f"movie PCM entry 0x{ea} unavailable in compiler overlay")
    start=derived.index(anchor)
    end=derived.index(b"\n}",start)+2
    if sha256(derived[start:end]).hexdigest()!=fn:
        raise ValueError(f"movie PCM entry 0x{ea} overlaps a previous overlay")
    derived=derived.replace(anchor,anchor+observe,1)
    if source.name=="ppc_funcs_028.c":
        stop=b"void f_8035F83C(PPCContext *__restrict c) {"
        if raw.count(stop)!=1 or derived.count(stop)!=1:
            raise ValueError("original MusyX voice-stop symbol missing or ambiguous")
        entry=derived.index(stop)
        end=derived.index(b"\n}",entry)+2
        if sha256(derived[entry:end]).hexdigest()!=VOICE_STOP_END:
            raise ValueError("original MusyX voice-stop body drift")
        derived=derived.replace(stop,stop+b"\n    extern unsigned nx_movie_pcm_epoch;"
            b"\n    extern void nx_movie_pcm_voice_stop(PPCContext *);"
            b"\n    if(__atomic_load_n(&nx_movie_pcm_epoch,__ATOMIC_ACQUIRE)) nx_movie_pcm_voice_stop(c);",1)
    return derived
