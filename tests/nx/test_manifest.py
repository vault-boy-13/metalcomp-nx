"""T01 offline positive and fail-closed synthetic fixtures. No game or SDK required."""
from __future__ import annotations

import hashlib
from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from test_host import fixture as input_fixture
from gc_input.identify import DOL_PATH, ROOT
from host_codegen import GEN_INPUTS, inventory
from nx import artifact as a
from nx import manifest as m
from nx.repro import first_diff


def elf_header(typ, *rest, machine=183):
    return a.ELF.pack(b"\x7fELF\x02\x01\x01".ljust(16, b"\0"), typ, machine, 1, *rest)


def linked_fixture():
    starts = [(0x200, 0, 0xa0), (0x300, 0x1000, 16), (0x400, 0x2000, 8)]
    raw = bytearray(0x900)
    notes = b"\x04\x00\x00\x00\x14\x00\x00\x00\x03\x00\x00\x00GNU\0" + b"\x21"*20
    fields = [("_start", 0), ("main", 0x80), ("dkShaderInitialize", 0x84), ("dkQueueSubmitCommands", 0x88)]
    strings, symbols = b"\0", a.SYM.pack(0, 0, 0, 0, 0, 0)
    for k, v in fields:
        symbols += a.SYM.pack(len(strings), 0x12, 0, 1, v, 4)
        strings += k.encode("ascii")+b"\0"
    raw[:64] = elf_header(3, 0, 64, 0x700, 0, 64, 56, 3, 64, 4, 0)
    for i, (off, va, size) in enumerate(starts):
        raw[64+56*i:64+56*(i+1)] = a.PH.pack(1, (5,4,6)[i], off, va, va, size, size,4096)
        raw[off:off+size] = bytes([i+1])*size
    raw[0x480:0x480+len(notes)] = notes
    raw[0x500:0x500+len(symbols)] = symbols
    raw[0x580:0x580+len(strings)] = strings
    sections = [(0,0,0,0,0,0,0,0,0,0),
                (0,7,0,0,0x480,len(notes),0,0,4,0),
                (0,2,0,0,0x500,len(symbols),3,0,8,24),
                (0,3,0,0,0x580,len(strings),0,0,1,0)]
    for i, sh in enumerate(sections):
        raw[0x700+64*i:0x700+64*(i+1)] = a.SH.pack(*sh)
    nro = bytearray(0x3000)
    for off, va, size in starts:
        nro[va:va+size] = raw[off:off+size]
    nro[0x10:0x80] = b"\0"*0x70
    struct.pack_into("<4s3I", nro, 0x10, b"NRO0",0,len(nro),0)
    for n,(_,va,_) in enumerate(starts):
        struct.pack_into("<2I", nro, 0x20+n*8, va, 4096)
    nro[0x40:0x54] = b"\x21"*20
    return bytes(raw), bytes(nro), fields


def shader_fixture(stage):
    data = bytearray(512)
    struct.pack_into("<4s5I",data,0,b"DKSH",24,256,256,24,1)
    struct.pack_into("<II",data,24,stage,0)
    return bytes(data)


class ManifestTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="br01-synthetic-")
        self.addCleanup(self.temp.cleanup)
        home = Path(self.temp.name).resolve()
        self.roots = {k:home/k for k in ("project","work","sdk","python")}
        for p in self.roots.values():
            p.mkdir()
        image,pin,dol = input_fixture()
        self.disc = home / "synthetic.iso"
        self.disc.write_bytes(image)
        full_dol = self.roots["project"] / DOL_PATH.relative_to(ROOT)
        full_dol.parent.mkdir(parents=True)
        full_dol.write_bytes(dol)
        self.lock = {"disc": pin, "files":[]}
        self.files = {}
        self.python = self.write("python:python.exe","tool",b"native python EXE fixture only")
        self.patch(m.sys, "executable", str(self.python))
        self.source = {"commit":"a"*40,"dirtyScope":"active-project-files","dirtySha256":"a"*64}
        self.patch(m, "git_identity", lambda *args: self.source)
        self.write("python:python313.dll","tool",b"native runtime fixture")
        gcc = f"sdk:devkitA64/bin/{m.TARGET}-gcc.exe"
        self.write(gcc,"tool",b"GCC fixture")
        names={"gcc":"devkita64-gcc","libnx":"libnx","deko3d":"deko3d","uam":"uam",
               "switchTools":"switch-tools","binutils":"devkita64-binutils","newlib":"devkita64-newlib"}
        version, packages = {"python": sys.version.split()[0]}, {}
        for k,name in names.items():
            key = f"sdk:pkg/{name}/desc"
            self.write(key,"package",f"%NAME%\n{name}\n\n%VERSION%\n1.2.3-1\n".encode("ascii"))
            version[k],packages[k] = "1.2.3-1",key
        self.toolchain = {"target":m.TARGET,"compiler":gcc,"python":"python:python.exe",
                          "pythonRuntime":"python:python313.dll","versions":version,"packages":packages}
        self.abi = "project:.deps/host-v1/d/runtime/ppc.h"
        self.write(self.abi,"abi",b"diagnostic shim boundary")
        keys = []
        for n in GEN_INPUTS:
            raw = f"synthetic allowlisted {n}".encode("ascii")
            key = f"project:.deps/host-v1/{n}"
            keys.append(key)
            self.write(key,"codegen",raw)
            self.lock["files"].append({"path":n,"bytes":len(raw),"sha256":hashlib.sha256(raw).hexdigest()})
        self.tree = self.roots["work"] / "generated"
        self.tree.mkdir()
        (self.tree/"ppc_table.c").write_bytes(
            b"const E entries[] = {{0x80004000u, f_80004000}};\nconst u32 g_ppc_func_count = 1;\n")
        for n in ("ppc_funcs.h","ppc_syms.h","ppc_funcs_000.c"):
            (self.tree/n).write_bytes(b"synthetic generated output\n")
        meta,cnt=inventory(self.tree,pin["entry"])
        self.generated={"tree":"work:generated","recipe":m.GEN_ARGS.copy(),"generatorInputs":keys,
                        "digest":m.digest(meta),"files":meta,"entries":cnt,
                        "tus":sorted(n for n in meta if n.endswith(".c"))}
        self.obj = "work:obj/fx.o"
        self.write(self.obj,"object",elf_header(1,0,0,0,0,64,0,0,0,0,0))
        self.rec={"schemaVersion":1,"stage":"partial_compile","backend":"deko3d-only","source":self.source.copy(),
                  "input":m.code_pin(pin),"toolchain":self.toolchain,"generated":self.generated,
                  "abi":{"kind":"compile-only-diagnostic","version":None,"contract":self.abi},
                  "files":self.files,"compile":[{"tu":"work:generated/ppc_funcs_000.c","object":self.obj,
                                                "headers":[self.abi],"flags":m.POLICY.copy()}],
                  "link":None,"shaders":[]}

    def patch(self, obj, attr, value):
        p = patch.object(obj, attr, value)
        p.start()
        self.addCleanup(p.stop)

    def write(self,key,role,data):
        r,p=key.split(":",1)
        loc=self.roots[r]/p
        loc.parent.mkdir(parents=True,exist_ok=True)
        loc.write_bytes(data)
        self.files[key]=m.file_stamp(loc,role)
        return loc

    def verify(self):
        self.rec["graphSha256"]=m.digest({k:v for k,v in self.rec.items() if k!="graphSha256"})
        return m.verify_receipt(self.rec,self.roots,self.lock,disc=self.disc)

    def reject(self, code):
        with self.assertRaises(a.Rejection) as err:
            self.verify()
        self.assertEqual(err.exception.code,code,str(err.exception))
        buf=io.StringIO()
        with redirect_stdout(buf):
            self.assertEqual(m.emit_error(err.exception),2)
        self.assertEqual(json.loads(buf.getvalue())["error"]["code"],code)

    def package(self):
        contract="project:src/contracts/guest.h"
        self.write(contract,"abi",b"synthetic ABI v1 no implementation")
        self.rec["abi"]={"kind":"nx-contract","version":1,"contract":contract}
        self.rec["stage"]="full_package"
        second="work:obj/entry.o"
        self.write(second,"object",elf_header(1,0,0,0,0,64,0,0,0,0,0))
        self.rec["compile"].append({"tu":"work:generated/ppc_table.c","object":second,
                                    "flags":m.POLICY.copy(),"headers":[contract]})
        archives=["sdk:libnx/lib/libdeko3d.a","sdk:libnx/lib/libnx.a"]
        for key in archives:
            self.write(key,"archive",b"!<arch>\n")
        for n in ("switch.specs","switch.ld"):
            self.write("sdk:libnx/"+n,"spec",b"synthetic spec")
        elf,nro,anchors=linked_fixture()
        self.write("work:demo.elf","elf",elf)
        self.write("work:demo.nro","nro",nro)
        paths=[f"../sdk/{k.split(':')[1]}" for k in archives]
        map_text=("Archive member included to satisfy reference by file (symbol)\n\n"
                  + "".join(f"{p}(fake.o)\n       obj/fx.o (entry)\n" for p in paths)
                  + "Discarded input sections\n"
                  + f"       0x01 0x02 {paths[0]}(fake.o)\n"
                  + "Linker script and memory map\n"
                  + "".join(f"LOAD {p}\n" for p in paths+["obj/fx.o","obj/entry.o"])
                  + "".join(f"      0x{v:x}   {s}\n" for s,v in anchors)
                  + "OUTPUT(demo.elf elf64-littleaarch64)\n")
        self.write("work:demo.map","map",map_text.encode("ascii"))
        self.rec["link"]={"elf":"work:demo.elf","map":"work:demo.map","nro":"work:demo.nro",
                          "inputs":sorted([*archives,self.obj,second]),"buildId":"21"*20,
                          "flags":["-specs=sdk:libnx/switch.specs","-Wl,-Map,$map","-ldeko3d","-lnx"]}
        self.write("sdk:tools/uam.exe","tool",b"synthetic UAM")
        for stage, name in enumerate(("vert","frag")):
            src,dk=f"project:src/{name}.glsl",f"work:{name}.dksh"
            self.write(src,"source",b"synthetic source")
            self.write(dk,"shader",shader_fixture(stage))
            self.rec["shaders"].append({"source":src,"artifact":dk,"tool":"sdk:tools/uam.exe","stage":stage,
                                        "flags":["-s",name,"-o","$dksh","$source"],"layout":"a"*64})
        return map_text

    def test_partial_valid(self):
        result=self.verify()
        self.assertEqual(result["stage"],"partial_compile")
        self.assertFalse(result["fullBuild"])
        self.assertFalse(result["executed"])
        self.assertEqual(result["generatedTUs"],2)

    def test_clean_copy_same_graph_and_first_real_delta(self):
        first=self.verify()
        # Separate root / same files, no previous output is consulted by verify.
        original=self.rec["generated"]["digest"]
        dest=self.roots["work"].with_name("work-second")
        import shutil
        shutil.copytree(self.roots["work"],dest)
        self.roots["work"]=dest
        self.assertEqual(self.verify()["graphSha256"],first["graphSha256"])
        self.assertIsNone(first_diff({"generated":original},{"generated":original}))
        self.assertEqual(first_diff({"generated":original},{"generated":"b"*64})["field"],"$.generated")

    def test_wrong_input_sha_even_if_self_sealed(self):
        self.rec["input"]["sha256"]="f"*64
        self.reject("INPUT_PIN_MISMATCH")

    def test_actual_iso_with_right_dol_wrong_disc(self):
        data=bytearray(self.disc.read_bytes())
        data[-1]=0xac
        self.disc.write_bytes(data)
        self.reject("DISC_VERIFY_FAILED")

    def test_wrong_derived_dol(self):
        (self.roots["project"]/DOL_PATH.relative_to(ROOT)).write_bytes(b"bad")
        self.reject("DOL_HASH_MISMATCH")

    def test_stale_generated(self):
        (self.tree/"ppc_funcs_000.c").write_bytes(b"tamper")
        self.reject("STALE_GENERATED")

    def test_stale_abi(self):
        (self.roots["project"]/self.abi.split(":")[1]).write_bytes(b"changed")
        self.reject("HASH_MISMATCH")

    def test_stale_header(self):
        key="sdk:libnx/include/switch.h"
        f=self.write(key,"header",b"header")
        self.rec["compile"][0]["headers"].append(key)
        f.write_bytes(b"edits!")
        self.reject("HASH_MISMATCH")

    def test_missing_dependency(self):
        self.python.unlink()
        self.reject("MISSING_DEPENDENCY")

    def test_archive_sha(self):
        self.package()
        p=self.roots["sdk"]/"libnx/lib/libdeko3d.a"
        p.write_bytes(b"!<junk>\n")
        self.reject("HASH_MISMATCH")

    def test_traversal_and_reference_rejected(self):
        stamp={"role":"header","sha256":"a"*64,"bytes":1}
        for path,code in (("work:../escape.h","PATH_OUTSIDE_ROOT"),("project:references/other.h","WORKSPACE_SEPARATION"),
                          ("work:/absolute.h","PATH_OUTSIDE_ROOT"),("work:x:stream.h","PATH_OUTSIDE_ROOT")):
            with self.subTest(path=path):
                self.files[path]=stamp
                self.reject(code)
                del self.files[path]

    def test_stock_flags_and_backend(self):
        self.rec["compile"][0]["flags"].append("-ffast-math")
        self.reject("FLAGS_INCOMPATIBLE")
        self.rec["compile"][0]["flags"].pop()
        self.rec["backend"]="opengl"
        self.reject("BACKEND_INCOMPATIBLE")

    def test_arch_even_with_rehashed_bad_object(self):
        self.write(self.obj,"object",elf_header(1,0,0,0,0,64,0,0,0,0,0,machine=62))
        self.reject("ELF_ARCH")

    def test_full_package_fixture_pass_only_for_envelope(self):
        self.package()
        result=self.verify()
        self.assertTrue(result["fullBuild"])
        self.assertFalse(result["executed"])

    def test_rehashed_map_extra_archive(self):
        text = self.package().replace("LOAD obj/fx.o","LOAD obj/fx.o\nLOAD ../../somewhere/libvulkan.a")
        self.write("work:demo.map","map",text.encode("ascii"))
        self.reject("MAP_UNDECLARED_INPUT")

    def test_rehashed_map_unc_is_not_opened(self):
        text = self.package().replace("LOAD obj/fx.o","LOAD obj/fx.o\nLOAD //untrusted.example/smb/foreign.a")
        self.write("work:demo.map","map",text.encode("ascii"))
        self.reject("MAP_FORMAT")

    def test_rehashed_map_wrong_elf_anchor(self):
        text=self.package().replace("0x84   dkShaderInitialize","0x88   dkShaderInitialize")
        self.write("work:demo.map","map",text.encode("ascii"))
        self.reject("MAP_ELF_MISMATCH")

    def test_wrong_nro_build_id_even_if_rehashed(self):
        self.package()
        _,nro,_=linked_fixture()
        raw = bytearray(nro)
        raw[0x40]^=1
        self.write("work:demo.nro","nro",raw)
        self.reject("NRO_ELF_MISMATCH")

    def test_wrong_nro_segment_same_build_id(self):
        self.package()
        _,nro,_=linked_fixture()
        raw = bytearray(nro)
        raw[0x2000]^=1
        self.write("work:demo.nro","nro",raw)
        self.reject("NRO_ELF_MISMATCH")

    def test_rehashed_wrong_shader_stage(self):
        self.package()
        self.write("work:frag.dksh","shader",shader_fixture(0))
        self.reject("DKSH_STAGE")

    def test_partial_cannot_hide_package(self):
        self.write("work:demo.nro","nro",b"synthetic")
        self.reject("STAGE_MISMATCH")

    def test_duplicate_json_key(self):
        p=self.roots["work"]/"manifest.json"
        p.write_bytes(b'{"schemaVersion":1,"schemaVersion":1}')
        with self.assertRaises(a.Rejection) as err:
            m.read_json(p)
        self.assertEqual(err.exception.code,"DUPLICATE_JSON_KEY")


if __name__ == "__main__":
    unittest.main()
