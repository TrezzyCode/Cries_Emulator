"""Parity check: the generated knife identity table must match its profile.

Mirrors Test-CriesProducerGenerated.py: the profile under profiles/viewmodel is
the authority and the header in src/ is only its compile-time projection.
"""
import importlib.util
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GENERATOR = ROOT / 'scripts' / 'Generate-CriesKnifeIdentities.py'
HEADER = ROOT / 'src' / 'Cries.Viewmodel.Native' / 'knife_identities.h'
PROFILE = ROOT / 'profiles' / 'viewmodel' / 'knife-identity.json'


def load_generator():
    spec = importlib.util.spec_from_file_location('cries_knife_identities', GENERATOR)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    generator = load_generator()
    entries = generator.load(PROFILE)
    if not HEADER.is_file():
        print('generated header missing: ' + str(HEADER))
        return 1
    actual = HEADER.read_text(encoding='ascii')
    expected = render(generator, entries)
    if actual != expected:
        print('generated header is stale; run scripts/Generate-CriesKnifeIdentities.py')
        return 1
    for entry in entries:
        if entry['payload'] not in actual:
            print('entry missing from header: ' + entry['name'])
            return 1
    if '"%s"' % entries[0]['payload'] not in actual:
        print('payload literal missing')
        return 1
    if not payload_rules(generator):
        return 1
    import json
    print(json.dumps({'knifeIdentityEntries': len(entries), 'generatedMatches': True}))
    return 0


def payload_rules(generator):
    """A payload may repeat for shader variants of the SAME mesh, never for a different shape."""
    import json
    import tempfile
    base = json.loads(PROFILE.read_text(encoding='utf-8-sig'))
    first = next(e for e in base['Entries'] if e['Name'] == 'default-knife')
    for label, change, expect_ok in (
            ('same-shape variant', {}, True),
            ('different index count', {'IndexCount': first['IndexCount'] + 3}, False)):
        doc = json.loads(json.dumps(base))
        variant = dict(first, Name='probe-variant', Vertex='1' * 64, Fragment='2' * 64, **change)
        doc['Entries'] = [first, variant]
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'knife-identity.json'
            path.write_text(json.dumps(doc), encoding='utf-8')
            try:
                generator.load(path)
                ok = True
            except SystemExit:
                ok = False
        if ok != expect_ok:
            print('payload rule wrong for ' + label)
            return False
    return True


def render(generator, entries):
    """Render the header exactly as the generator does, without writing it."""
    import hashlib
    digest = hashlib.sha256(PROFILE.read_bytes()).hexdigest().upper()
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
    lines += ['};', '#define CRIES_KNIFE_IDENTITY_COUNT %du' % len(entries), '#endif']
    return '\n'.join(lines) + '\n'


if __name__ == '__main__':
    sys.exit(main())
