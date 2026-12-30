"""PC pin: read-only witness at the original 8029 PAD batch consumer return."""
from hashlib import sha256
from pathlib import Path

TU="ppc_funcs_022.c"
TU_SHA="d5583cff126c1a8f4b8ca9c02d699be8735228ea3cf341c9496a581c5662fe71"
BODY_SHA="11b8eb9fcdae9651534fb745fc43792c0ba40d645e2e5a41cf5b623456b6a0fa"

def prepare_qa_pad(source: Path) -> bytes:
    raw=source.read_bytes()
    if source.name!=TU or sha256(raw).hexdigest()!=TU_SHA:
        raise ValueError("pinned game PAD consumer TU drift")
    anchor=b"L_8029BC60:;"
    if raw.count(anchor)!=1:
        raise ValueError("pinned PAD consumer return missing")
    at=raw.index(anchor)
    start=raw[:at].rfind(b"\nvoid f_")+1
    end=raw.index(b"\n}",at)+2
    if not start or sha256(raw[start:end]).hexdigest()!=BODY_SHA:
        raise ValueError("pinned game PAD consumer body drift")
    event=b"\n    extern unsigned nx_qa_pad_epoch;"
    event+=b"\n    extern void nx_qa_pad_consumed(PPCContext *,u32,u32);"
    event+=b"\n    if(nx_qa_pad_epoch) nx_qa_pad_consumed(c,ld32(c->r[1]+0x14u),ld32(c->r[1]+0x10u));"
    return raw.replace(anchor,anchor+event,1)
