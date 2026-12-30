"""Offline GLSL -> DKSH for real GX draws, not a PC graphics backend."""
from pathlib import Path
from gc_input.identify import ROOT, file_sha256
from nx.adapt import SOURCE, update
from nx.manifest import file_stamp
from nx.repro import key_for, run

SHADERS=(("vert","vert","gx.vert.glsl"),("frag","frag","gx.frag.glsl"),
         ("frag_ind","frag","gx.frag.glsl"),
         ("frag_probe","frag","gx.probe.frag.glsl"))

def prepare_shaders(work,roots,files,logs,env):
    uam=roots["sdk"]/"tools/bin/uam.exe"
    out=work/"runtime/gx"
    recorded={}
    parts=[]
    for variant,stage,name in SHADERS:
        src=SOURCE/"shaders"/name
        compile_src=src
        if variant=="frag_ind":
            compile_src=out/"gx.indirect.generated.glsl"
            data=src.read_text(encoding="utf-8")
            if not data.startswith("#version 460\n"):
                raise ValueError("Unexpected GX GLSL version declaration")
            update(compile_src,data.replace("#version 460\n","#version 460\n#define GX_TEV_INDIRECT 1\n",1))
        p=out/("gx."+variant+".dksh")
        key={"source":file_sha256(compile_src),"tool":file_sha256(uam),"stage":stage}
        receipt=out/("gx."+variant+".receipt")
        import json
        old=json.loads(receipt.read_bytes()) if receipt.is_file() else {}
        if not p.is_file() or old!={"spec":key,"sha256":file_sha256(p)}:
            run(roots,logs,[uam,"-s",stage,"-o",p,compile_src],env)
            update(receipt,json.dumps({"spec":key,"sha256":file_sha256(p)})+"\n")
        data=p.read_bytes()
        if len(data)<64 or data[:4]!=b"DKSH":raise ValueError("Invalid offline DKSH")
        parts.append(f"static const unsigned char gx_{variant}_dksh[{len(data)}]={{")
        parts += ["    "+",".join(f"0x{x:02x}" for x in data[i:i+24])+"," for i in range(0,len(data),24)]
        parts.append("};")
        files[key_for(roots,src)]=file_stamp(src,"source")
        files[key_for(roots,p)]=file_stamp(p,"shader")
        recorded[variant]={"path":key_for(roots,p),"sha256":file_sha256(p),"bytes":len(data)}
    update(out/"gx_shaders.inc","\n".join(parts)+"\n")
    return recorded
