"""Generate x64 ABI-transparent lazy exports from this machine's original GL.

No prototypes are guessed for undocumented exports: stubs preserve incoming
argument registers/stack and tail-jump to the original or typed producer route.
The proxy is an isolated diagnostic candidate, not a game FOV implementation.
"""
from pathlib import Path
import hashlib
import json
import os
import struct

root = Path(__file__).parent
system = Path(os.environ["SystemRoot"]) / "System32/opengl32.dll"
data = system.read_bytes()
pe = struct.unpack_from("<I", data, 60)[0]
assert data[:2] == b"MZ" and data[pe:pe+4] == b"PE\0\0"
assert struct.unpack_from("<H", data, pe+4)[0] == 0x8664
opt = pe + 24
assert struct.unpack_from("<H", data, opt)[0] == 0x20b
sections = [struct.unpack_from("<8sIIIIIIHHI", data, opt + struct.unpack_from("<H", data, pe+20)[0] + i*40)
            for i in range(struct.unpack_from("<H", data, pe+6)[0])]
def raw(rva):
    return next(s[4] + rva - s[2] for s in sections if s[2] <= rva < s[2]+s[3])
def z(rva):
    p = raw(rva)
    return data[p:data.index(b"\0", p)].decode("ascii")
er, es = struct.unpack_from("<II", data, opt+112)
base, nf, nn, ft, nt, ot = struct.unpack_from("<IIHHIIIIIII", data, raw(er))[5:]
assert 0 < nn == nf < 1024
entries = []
for i in range(nn):
    name = z(struct.unpack_from("<I", data, raw(nt)+i*4)[0])
    ordinal = base + struct.unpack_from("<H", data, raw(ot)+i*2)[0]
    rva = struct.unpack_from("<I", data, raw(ft)+(ordinal-base)*4)[0]
    assert name.isascii() and name.isidentifier() and rva
    entries.append({"name": name, "ordinal": ordinal, "rva": hex(rva)})
assert len({e["ordinal"] for e in entries}) == len(entries)

asm = [".text", ".extern CvProxyResolveExport", ".extern CvProxyDispatch"]
for i in range(len(entries)):
    asm += [f".globl CvProxyEntry{i}", f".def CvProxyEntry{i}; .scl 2; .type 32; .endef",
            f"CvProxyEntry{i}:", f" jmp *CvProxyDispatch+{i*8}(%rip)",
            f".globl CvProxyLazy{i}", f".def CvProxyLazy{i}; .scl 2; .type 32; .endef",
            f".seh_proc CvProxyLazy{i}", f"CvProxyLazy{i}:", " subq $168, %rsp",
            " .seh_stackalloc 168", " .seh_endprologue",
            " movq %rcx, 32(%rsp)", " movq %rdx, 40(%rsp)",
            " movq %r8, 48(%rsp)", " movq %r9, 56(%rsp)"]
    asm += [f" movdqu %xmm{n}, {64+n*16}(%rsp)" for n in range(6)]
    asm += [f" movl ${i}, %ecx", " call CvProxyResolveExport"]
    asm += [f" movdqu {64+n*16}(%rsp), %xmm{n}" for n in range(6)]
    asm += [" movq 32(%rsp), %rcx", " movq 40(%rsp), %rdx",
            " movq 48(%rsp), %r8", " movq 56(%rsp), %r9",
            " addq $168, %rsp", " jmp *%rax", " .seh_endproc"]
(root/"proxy_exports.S").write_text("\n".join(asm)+"\n", encoding="utf-8")
(root/"proxy_exports.def").write_text("LIBRARY opengl32\nEXPORTS\n" + "".join(
    f" {e['name']}=CvProxyEntry{i} @{e['ordinal']}\n" for i, e in enumerate(entries)), encoding="utf-8")
(root/"proxy_exports.h").write_text(
    f"#define CV_PROXY_EXPORTS {len(entries)}\n" +
    "static const char *const export_names[CV_PROXY_EXPORTS]={" + ",".join(json.dumps(e["name"]) for e in entries) + "};\n" +
    "\n".join(f"extern void CvProxyLazy{i}(void);" for i in range(len(entries))) + "\n" +
    "PVOID volatile CvProxyDispatch[CV_PROXY_EXPORTS]={" + ",".join(f"(PVOID)CvProxyLazy{i}" for i in range(len(entries))) + "};\n",
    encoding="utf-8")
(root/"original-exports.json").write_text(json.dumps({"systemPath": str(system),
    "systemSha256": hashlib.sha256(data).hexdigest().upper(), "entries": entries}, indent=2)+"\n", encoding="utf-8")
print(f"Generated {len(entries)} original x64 exports with preserved ordinals")
