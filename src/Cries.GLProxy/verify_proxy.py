"""Read-only export ordinal/import validation of the built proxy and owned probe."""
from pathlib import Path
import json
import struct
import sys

def pe(path):
    data = path.read_bytes()
    start = struct.unpack_from("<I", data, 60)[0]
    assert data[:2] == b"MZ" and data[start:start+4] == b"PE\0\0"
    assert struct.unpack_from("<H", data, start+4)[0] == 0x8664
    optional = start+24
    assert struct.unpack_from("<H", data, optional)[0] == 0x20b
    sections = [struct.unpack_from("<8sIIIIIIHHI", data, optional + struct.unpack_from("<H", data, start+20)[0]+i*40)
                for i in range(struct.unpack_from("<H", data, start+6)[0])]
    def raw(rva):
        return next(s[4]+rva-s[2] for s in sections if s[2] <= rva < s[2]+s[3])
    def text(rva):
        pos = raw(rva)
        return data[pos:data.index(b"\0", pos)].decode("ascii")
    exports = {}
    er, _ = struct.unpack_from("<II", data, optional+112)
    if er:
        base, nf, nn, ft, nt, ot = struct.unpack_from("<IIHHIIIIIII", data, raw(er))[5:]
        for i in range(nn):
            name = text(struct.unpack_from("<I", data, raw(nt)+4*i)[0])
            ordinal = base+struct.unpack_from("<H", data, raw(ot)+2*i)[0]
            exports[name] = ordinal
    imports = []
    ir, size = struct.unpack_from("<II", data, optional+120)
    for i in range(size//20):
        entry = struct.unpack_from("<IIIII", data, raw(ir)+i*20)
        if not any(entry):
            break
        imports.append(text(entry[3]))
    return exports, imports

build = Path(sys.argv[1]).resolve(strict=True)
original = json.loads((build/"original-exports.json").read_text(encoding="utf-8"))
exports, proxy_imports = pe(build/"opengl32.dll")
for entry in original["entries"]:
    assert exports.get(entry["name"]) == entry["ordinal"], entry
assert "CvProxyReportGet" in exports and "CvProducerReportGet" in exports
assert not any(name.startswith(("CvProxyEntry", "CvProxyLazy")) for name in exports)
_, probe_imports = pe(build/"proxy-probe.exe")
assert not any(x.lower() == "opengl32.dll" for x in proxy_imports+probe_imports)
manifest=json.loads((build/"manifest.json").read_text(encoding="utf-8-sig"))
owned_exports={"CvProxyOwnedFixtureConfigure","CvProducerOwnedPresentation"}
if manifest.get("ownedApplicationFixture"):
    assert owned_exports.issubset(exports)
else:
    assert not owned_exports.intersection(exports), "Test-only admission/control leaked into ordinary proxy"
print(json.dumps({"originalExportsPreserved": len(original["entries"]), "originalOrdinalsPreserved": True,
    "proxyHasNoOriginalGlImport": True, "probeHasNoEagerGlImport": True, "ownedAdmissionExportsMatchBuildPolicy": True,"runtimeInstalled": False}))
