"""Turn a captured stage-21 signature record into a reviewed knife identity entry.

Workflow this closes:
  1. live run with a new weapon skin while the learn window is open
     -> inspect/viewmodel-runtime/cs-knife-signatures/<pid>-<ts>.jsonl
  2. this tool reads a stage-21 line (full 32-byte payload + exact counts)
     and appends a reviewed entry to profiles/viewmodel/knife-identity.json
  3. the generated C table is refreshed by the normal generator

No game access, no network, no installation. Refuses anything it cannot prove
from the record itself.
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PROFILE = ROOT / 'profiles' / 'viewmodel' / 'knife-identity.json'
GENERATOR = ROOT / 'scripts' / 'Generate-CriesKnifeIdentities.py'
HEX64 = re.compile(r'^[a-f0-9]{64}$')
PREFIX = re.compile(r'^[a-f0-9]{16}([a-f0-9]{48})?$')
NAME_OK = re.compile(r'^[a-z0-9][a-z0-9-]{1,31}$')


def fail(msg):
    print('add-knife-identity: ' + msg, file=sys.stderr)
    raise SystemExit(1)


def evidence_path(path):
    resolved = Path(path).resolve()
    try:
        return str(resolved.relative_to(ROOT)).replace('\\', '/')
    except ValueError:
        return 'inspect/' + resolved.name


def stage21_records(path):
    for line in Path(path).read_text(encoding='utf-8-sig').splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            rec = json.loads(line)
        except ValueError:
            continue
        if rec.get('stage') == 21:
            yield rec


def expand(prefix, entries):
    for e in entries:
        for field in ('Vertex', 'Fragment', 'ArmVertex', 'ArmFragment'):
            value = e.get(field)
            if isinstance(value, str) and len(value) == 64 and value.startswith(prefix):
                return value
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--signatures', required=True, help='captured *.jsonl')
    ap.add_argument('--name', required=True, help='identity entry name, e.g. skinned-knife-a')
    ap.add_argument('--vertex', required=True)
    ap.add_argument('--fragment', required=True)
    ap.add_argument('--arm-vertex', required=True)
    ap.add_argument('--arm-fragment', required=True)
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()

    if not NAME_OK.match(args.name):
        fail('name must be lowercase dashed, 2..32 chars')
    records = list(stage21_records(args.signatures))
    if not records:
        fail('no stage-21 record in ' + args.signatures)
    rec = records[-1]
    payload = rec.get('payloadPrefix', '')
    if not HEX64.match(payload):
        fail('stage-21 record has no full 32-byte payload')
    counts = [rec.get('vertexCount'), rec.get('indexCount'), rec.get('vertexBytes'), rec.get('indexBytes')]
    if not all(isinstance(c, int) and 1 <= c <= (1 << 23) for c in counts):
        fail('stage-21 record has unusable counts')
    for key, value in (('vertex', args.vertex), ('fragment', args.fragment),
                       ('arm-vertex', args.arm_vertex), ('arm-fragment', args.arm_fragment)):
        if not PREFIX.match(value):
            fail(key + ' must be a 16- or 64-character lowercase hex prefix')

    doc = json.loads(PROFILE.read_text(encoding='utf-8-sig'))
    entries = doc.get('Entries') or []
    if any(e.get('Name') == args.name for e in entries):
        fail('entry already exists: ' + args.name)
    if any(e.get('Payload') == payload for e in entries):
        fail('this payload is already reviewed')

    vertex = expand(args.vertex, entries)
    fragment = expand(args.fragment, entries)
    arm_vertex = expand(args.arm_vertex, entries)
    arm_fragment = expand(args.arm_fragment, entries)
    for name, value in (('vertex', vertex), ('fragment', fragment),
                        ('arm vertex', arm_vertex), ('arm fragment', arm_fragment)):
        if not value:
            fail(name + ' prefix matches no reviewed entry; pass the full 64 chars')

    entry = {
        'Reviewed': True,
        'Name': args.name,
        'Payload': payload,
        'Vertex': vertex,
        'Fragment': fragment,
        'ArmVertex': arm_vertex,
        'ArmFragment': arm_fragment,
        'VertexCount': counts[0],
        'IndexCount': counts[1],
        'VertexBytes': counts[2],
        'IndexBytes': counts[3],
        'Evidence': evidence_path(args.signatures),
    }
    entries.append(entry)
    doc['Entries'] = entries
    if args.dry_run:
        print(json.dumps({'wouldAdd': entry, 'entries': len(entries)}, indent=2))
        return
    PROFILE.write_text(json.dumps(doc, indent=2) + '\n', encoding='utf-8', newline='\n')
    subprocess.run([sys.executable, '-X', 'utf8', str(GENERATOR)], check=True)
    print(json.dumps({'added': args.name, 'entries': len(entries)}))


if __name__ == '__main__':
    main()
