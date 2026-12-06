"""Inspect the pinned renderer's OpenGL loader offline; never load/patch it."""
from pathlib import Path
import datetime
import json
import struct
import sys

root = Path(r"D:\Cries.prj")
sys.path.insert(0, str(root / "inspect/performance/combat-v28-20261202/deps"))
parser = root / "inspect/renderer-feasibility/native-render-audit-20261203/InspectCopyCallers.py"
ns = {"__file__": str(parser)}
exec(parser.read_text(encoding="utf-8").split("records=[]")[0], ns)
data, sections, raw, md, imports = (ns[k] for k in ("d", "sections", "raw", "md", "imports"))

def text_at(rva):
    try:
        p = raw(rva)
    except (ValueError, StopIteration):
        return None
    part = data[p:p + 512]
    end = part.find(b"\0")
    if end > 0 and all(32 <= x < 127 for x in part[:end]):
        return part[:end].decode("ascii")
    for n in range(0, len(part) - 1, 2):
        if part[n:n+2] == b"\0\0":
            try:
                value = part[:n].decode("utf-16-le")
            except UnicodeDecodeError:
                return None
            return value if value and all(32 <= ord(c) < 127 for c in value) else None
    return None

strings = []
for needle in (b"opengl32.dll\0", "opengl32.dll\0".encode("utf-16-le")):
    start = 0
    while (start := data.lower().find(needle, start)) >= 0:
        for va, _, filepos, length, _ in sections:
            if filepos <= start < filepos + length:
                strings.append({"rva": hex(va + start - filepos), "text": "opengl32.dll", "wide": b"\0" in needle[:-1]})
                break
        start += len(needle)
targets = {int(s["rva"], 16) for s in strings}
hits = []
for begin, end in ns["functions"]:
    instructions = list(md.disasm(data[raw(begin):raw(begin) + end - begin], begin))
    references = []
    lines = []
    for ins in instructions:
        line = {"rva": hex(ins.address), "instruction": ins.mnemonic + " " + ins.op_str}
        for operand in ins.operands:
            if operand.type == ns["X86_OP_MEM"] and operand.mem.base == ns["X86_REG_RIP"]:
                dest = ins.address + ins.size + operand.mem.disp
                if dest in imports:
                    line["import"] = imports[dest]
                value = text_at(dest)
                if value:
                    line["string"] = value
                if dest in targets:
                    references.append(line["rva"])
        lines.append(line)
    if references:
        hits.append({"range": [hex(begin), hex(end)], "references": references, "instructions": lines})

directory = root / "inspect/opengl-loader" / datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
directory.mkdir(parents=True, exist_ok=False)
result = {"readOnly": True, "rendererSha256": ns["sha"].upper(), "strings": strings, "functions": hits,
          "scope": "Pinned renderer static direct references only; not actual loader-choice or call-coverage proof"}
(directory / "loader-static.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
print(directory / "loader-static.json")
for row in hits:
    print(json.dumps(row))
