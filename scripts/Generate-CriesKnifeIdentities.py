"""Generate the reviewed knife/arms identity table from the project profile.

The table used to live as hardcoded constants in knife_rig_relation.c and in the
CS rig prepare path. Keeping the authority in a reviewed JSON file means adding
a weapon skin never touches the renderer again; this generator is the only
bridge between the two.

No game access, no network, no installation.
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_SOURCE = ROOT / 'profiles' / 'viewmodel' / 'knife-identity.json'
DEFAULT_OUTPUT = ROOT / 'src' / 'Cries.Viewmodel.Native' / 'knife_identities.h'
MAX_ENTRIES = 16
HEX64 = re.compile(r'^[a-f0-9]{64}$')


def fail(message):
    raise SystemExit('knife identity: ' + message)


def text64(entry, key):
    value = entry.get(key)
    if not isinstance(value, str) or not HEX64.match(value) or value == '0' * 64:
        fail('exact nonzero lowercase sha256 required for ' + key)
    return value


def count(entry, key, limit):
    value = entry.get(key)
    if not isinstance(value, int) or isinstance(value, bool) or not 1 <= value <= limit:
        fail('count out of range for ' + key)
    return value


def load(source):
    if not source.is_file() or source.stat().st_size > 65536:
        fail('profile missing or too large: ' + str(source))
    doc = json.loads(source.read_text(encoding='utf-8-sig'))
    if doc.get('Schema') != 1:
        fail('schema must be 1')
    if doc.get('Instance') != 'Android_1' or doc.get('Package') != 'com.axlebolt.standoff2':
        fail('instance/package must match the pinned target')
    entries = doc.get('Entries')
    if not isinstance(entries, list) or not 1 <= len(entries) <= MAX_ENTRIES:
        fail('1..%d entries required' % MAX_ENTRIES)
    seen_payload, seen_pair, names, out = {}, set(), set(), []
    for raw in entries:
        if not isinstance(raw, dict) or raw.get('Reviewed') is not True:
            fail('every entry must be Reviewed:true')
        name = raw.get('Name')
        if not isinstance(name, str) or not re.match(r'^[a-z0-9][a-z0-9-]{1,31}$', name):
            fail('lowercase dashed name required')
        if name in names:
            fail('duplicate name ' + name)
        names.add(name)
        payload = text64(raw, 'Payload')
        vertex = text64(raw, 'Vertex')
        fragment = text64(raw, 'Fragment')
        arm_vertex = text64(raw, 'ArmVertex')
        arm_fragment = text64(raw, 'ArmFragment')
        pair = vertex + fragment
        if pair in seen_pair:
            fail('duplicate shader pair')
        seen_pair.add(pair)
        counts = [count(raw, 'VertexCount', 1 << 20), count(raw, 'IndexCount', 1 << 21),
                  count(raw, 'VertexBytes', 1 << 24), count(raw, 'IndexBytes', 1 << 24)]
        # One mesh may have several reviewed shader variants (for example fog),
        # so a payload may repeat, but only with the exact same mesh shape.
        if seen_payload.setdefault(payload, counts) != counts:
            fail('duplicate payload with a different mesh shape ' + payload)
        evidence = raw.get('Evidence')
        if not isinstance(evidence, str) or not evidence.startswith('inspect/'):
            fail('evidence under inspect/ required')
        full = (ROOT / evidence).resolve()
        if not str(full).startswith(str((ROOT / 'inspect').resolve())) or not full.is_file():
            fail('evidence file missing: ' + evidence)
        out.append(dict(name=name, payload=payload, vertex=vertex, fragment=fragment,
                        arm_vertex=arm_vertex, arm_fragment=arm_fragment, counts=counts,
                        evidence=evidence))
    return out


def emit(entries, source, output):
    digest = hashlib.sha256(source.read_bytes()).hexdigest().upper()
    lines = [
        '/* GENERATED from profiles/viewmodel/knife-identity.json - do not edit.',
        '   Source sha256 %s' % digest,
        '   Regenerate with scripts/Generate-CriesKnifeIdentities.py; the source',
        '   profile is the authority, this header is only its compile-time form. */',
        '#ifndef CRIES_KNIFE_IDENTITIES_H',
        '#define CRIES_KNIFE_IDENTITIES_H',
        'typedef struct {const char *name,*payload,*vertex,*fragment,*arm_vertex,*arm_fragment;',
        ' unsigned vertex_count,index_count,vertex_bytes,index_bytes;} CriesKnifeIdentity;',
        'static const CriesKnifeIdentity cries_knife_identities[]={'
    ]
    for e in entries:
        lines.append(' {"%s","%s","%s","%s","%s","%s",%d,%d,%d,%d},'
                     % (e['name'], e['payload'], e['vertex'], e['fragment'],
                        e['arm_vertex'], e['arm_fragment'], *e['counts']))
    lines += [
        '};',
        '#define CRIES_KNIFE_IDENTITY_COUNT %du' % len(entries),
        '#endif'
    ]
    text = '\n'.join(lines) + '\n'
    if output.is_file() and output.read_text(encoding='ascii') == text:
        return False
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(text, encoding='ascii', newline='\n')
    return True


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--source', default=str(DEFAULT_SOURCE))
    parser.add_argument('--output', default=str(DEFAULT_OUTPUT))
    parser.add_argument('--check', action='store_true',
                        help='exit non-zero when the generated header is stale')
    args = parser.parse_args()
    source, output = Path(args.source), Path(args.output)
    entries = load(source)
    if args.check:
        expected = output.read_text(encoding='ascii') if output.is_file() else ''
        digest = hashlib.sha256(source.read_bytes()).hexdigest().upper()
        if digest not in expected:
            fail('generated header is stale; run the generator')
        print(json.dumps({'knifeIdentityEntries': len(entries), 'upToDate': True}))
        return
    changed = emit(entries, source, output)
    print(json.dumps({'knifeIdentityEntries': len(entries), 'rewritten': changed}))


if __name__ == '__main__':
    main()
