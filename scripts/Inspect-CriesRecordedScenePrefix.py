"""Read existing host09 uniform evidence. No new capture, GL or game access."""
from pathlib import Path
import argparse
import json
import re
import struct

parser = argparse.ArgumentParser()
parser.add_argument("capture", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
before = 11320979
programs = {120, 129, 133, 138, 141}
location_pattern = re.compile(
    r'^(\d+) @18 glGetUniformLocation\(program = (\d+), '
    r'name = "hlslcc_mtx4x4unity_MatrixVP\[0\]"\) = (\d+)')
bases = {}
for line in (args.capture / "uniform-locations.txt").open(encoding="utf-8-sig"):
    match = location_pattern.match(line)
    if match and int(match[1]) < before:
        bases[int(match[2])] = int(match[3])

use_pattern = re.compile(r"^(\d+) @([\da-f]+) glUseProgram\(program = (\d+)\)")
uniform_pattern = re.compile(
    r"^(\d+) @([\da-f]+) glUniform4fv\(location = (\d+), "
    r"count = 4, value = \{(.*)\}\)")
current, matrices = {}, {}
for line in (args.capture / "uniform-events.txt").open(encoding="utf-8-sig"):
    head = re.match(r"^(\d+) ", line)
    if head and int(head[1]) >= before:
        break
    match = use_pattern.match(line)
    if match:
        current[match[2]] = int(match[3])
        continue
    match = uniform_pattern.match(line)
    if not match or match[2] != "18":
        continue
    program = current.get("18")
    if program not in programs or int(match[3]) != bases.get(program):
        continue
    values = [float(v) for v in match[4].split(",")]
    if len(values) != 16:
        raise ValueError("Expected recorded VP16")
    matrices[program] = dict(call=int(match[1]), location=int(match[3]), vp=values)

depth_changes = []
for line in (args.capture / "selected-frames.txt").open(encoding="utf-8-sig"):
    match = re.match(r"^(\d+) @18 glDepthMask\(flag = GL_(TRUE|FALSE)\)", line)
    if match and 11320534 <= int(match[1]) < before:
        depth_changes.append(dict(call=int(match[1]), enabled=match[2] == "TRUE"))

if set(matrices) != programs:
    raise ValueError("Incomplete existing matrix evidence")
encoded = [struct.pack("<16f", *(matrices[p]["vp"])) for p in sorted(programs)]
report = dict(
    scope="Existing host09 prefix only; no live/GPU/application acceptance",
    capture=str(args.capture.resolve()), beforeReset=before,
    threadIndex="18 (recorded hex index, not an OS thread id)",
    recordedVpLocations={p: bases[p] for p in sorted(programs)},
    lastVpBeforeReset=matrices, identicalFloat32Vp=all(v == encoded[0] for v in encoded),
    depthWriteChanges=depth_changes,
    correction="UI affine uploads at120/location8 and141/location26 are ObjectToWorld, not MatrixVP",
)
args.output.write_text(json.dumps(report, indent=2), encoding="utf-8")
print(json.dumps(dict(output=str(args.output.resolve()),
                      identicalFloat32Vp=report["identicalFloat32Vp"],
                      depthWriteChanges=depth_changes)))
