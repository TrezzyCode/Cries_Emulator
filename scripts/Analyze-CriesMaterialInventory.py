"""Inventory PRIVATE captured textures; never authorizes filtering or estimates FPS."""
import argparse
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import re

HEX = re.compile(r'^[0-9a-f]{64}$')

def bounded_file(root, name, limit):
    if not isinstance(name, str) or Path(name).name != name or '\\' in name or '/' in name:
        raise ValueError('Diagnostic filename must be a basename')
    candidate = root / name
    if candidate.is_symlink() or candidate.resolve().parent != root or candidate.stat().st_size > limit:
        raise ValueError('Escaping or excessive diagnostic file')
    return candidate.read_bytes()

def shader_summary(root, digest):
    name = digest + '.glsl'
    if not (root / name).exists():
        return {'available': False}
    data = bounded_file(root, name, 65536)
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError('Captured shader hash mismatch')
    # Lexical hints are not instruction counts, GPU times, or texture samples
    # after compiler optimization. Comments are removed to avoid false hints.
    text = data.decode('utf-8', errors='replace')
    text = re.sub(r'/\*.*?\*/|//[^\n]*', '', text, flags=re.S)
    return {'available': True, 'bytes': len(data),
            'lexicalTextureCalls': len(re.findall(r'\b(?:texture\w*|texelFetch\w*)\s*\(', text)),
            'lexicalDiscards': len(re.findall(r'\bdiscard\s*;', text)),
            'lexicalLoops': len(re.findall(r'\b(?:for|while)\s*\(', text))}

def analyze(directory):
    root = directory.resolve()
    if directory.is_symlink() or not root.is_dir():
        raise ValueError('Expected ordinary captured-audit directory')
    source = root / 'program-events.jsonl'
    if source.is_symlink() or source.stat().st_size > 64 * 1024 * 1024:
        raise ValueError('Excessive/redirected event stream')
    entries = {}
    observations = 0
    with source.open(encoding='utf-8-sig') as stream:
        for number, line in enumerate(stream, 1):
            if number > 200000 or len(line) > 1024 * 1024:
                raise ValueError('Event budget exceeded')
            row = json.loads(line)
            if row.get('kind') != 8:
                continue
            t = row.get('texture')
            if not isinstance(t, dict):
                raise ValueError('Texture record missing')
            vertex, fragment, digest = row.get('vertex'), row.get('fragment'), t.get('sampledMipSha256')
            if any(not isinstance(h, str) or not HEX.fullmatch(h) for h in (vertex, fragment, digest)):
                raise ValueError('Invalid source/sample digest')
            pw, ph = t.get('previewWidth'), t.get('previewHeight')
            bw, bh = t.get('baseWidth'), t.get('baseHeight')
            if any(type(n) is not int for n in (pw, ph, bw, bh)) or not (1 <= pw <= 120 and 1 <= ph <= 120 and 1 <= bw <= 16384 and 1 <= bh <= 16384):
                raise ValueError('Invalid texture dimensions')
            if t.get('bytes') != pw * ph * 4:
                raise ValueError('Invalid preview byte count')
            for field in ('program', 'texture'):
                if type(t.get(field)) is not int or not 1 <= t[field] <= 0xffffffff:
                    raise ValueError('Invalid program/texture identifier')
            for field in ('blendSource', 'blendDestination', 'level', 'unit'):
                if type(t.get(field)) is not int or not 0 <= t[field] <= 0xffffffff:
                    raise ValueError('Invalid capture state')
            if any(type(row.get(field)) is not int or row[field] <= 0 for field in ('pid', 'context')):
                raise ValueError('Invalid capture actor/context')
            expected_name = f'texture-{digest}-{pw}x{ph}.rgba'
            if t.get('preview') != expected_name:
                raise ValueError('Unexpected preview filename')
            pixels = bounded_file(root, expected_name, 120 * 120 * 4)
            if len(pixels) != pw * ph * 4:
                raise ValueError('Truncated captured preview')
            # The digest identifies the sampled full mip. A downsampled preview
            # cannot be hashed as if it were that full mip or a full texture.
            key = (vertex, fragment, digest, bw, bh, t.get('level'), t.get('unit'), t.get('blendSource'), t.get('blendDestination'))
            if key not in entries:
                alphas = pixels[3::4]
                entries[key] = {'index': len(entries) + 1, 'vertex': vertex, 'fragment': fragment,
                    'sampledMipSha256': digest, 'baseWidth': bw, 'baseHeight': bh,
                    'sampledLevel': t.get('level'), 'samplerUnit': t.get('unit'),
                    'blendSource': t.get('blendSource'), 'blendDestination': t.get('blendDestination'),
                    'preview': expected_name, 'previewNonzeroAlphaFraction': sum(a != 0 for a in alphas) / len(alphas),
                    'captureObservations': 0, 'observedObjects': set(), 'observedPrograms': set(),
                    'filterPermitted': False, 'review': 'unknown purpose; retain original draw'}
            e = entries[key]
            e['captureObservations'] += 1
            e['observedObjects'].add((row.get('pid'), row.get('context'), t.get('texture')))
            e['observedPrograms'].add((row.get('pid'), row.get('context'), t.get('program')))
            observations += 1
    families = defaultdict(list)
    for e in entries.values():
        families[(e['vertex'], e['fragment'])].append(e['index'])
        e['observedObjects'] = [list(v) for v in sorted(e['observedObjects'])]
        e['observedPrograms'] = [list(v) for v in sorted(e['observedPrograms'])]
    shared = []
    for (vertex, fragment), indices in families.items():
        shared.append({'vertex': vertex, 'fragment': fragment, 'entries': indices,
                       'sharedAcrossEntries': len(indices) > 1,
                       'vertexSource': shader_summary(root, vertex),
                       'fragmentSource': shader_summary(root, fragment)})
    return {'schema': 1, 'purpose': 'Private diagnostic inventory only; no filtering policy',
            'captureObservations': observations, 'uniqueMaterialRecords': len(entries),
            'uniqueSampledTextures': len({e['sampledMipSha256'] for e in entries.values()}),
            'sourceFamilies': shared, 'entries': list(entries.values()),
            'defaultAction': 'render original', 'gameDrawsSkipped': 0,
            'limitations': ['Capture observations are not draw frequency or GPU cost.',
                'Texture dimensions and alpha occupancy do not measure screen-space overdraw.',
                'Same-source textures can have unrelated gameplay purposes.',
                'Sampled mip digests/object names are not persistent storage identity.',
                'Lexical shader counts are review hints only, not compiled instruction counts.',
                'No raw game images or shader sources should be copied into public source.']}

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('audit_directory', type=Path)
    parser.add_argument('output_file', type=Path)
    args = parser.parse_args()
    if args.output_file.exists():
        parser.error('Output already exists; preserve prior diagnostic report')
    result = analyze(args.audit_directory)
    args.output_file.parent.mkdir(parents=True, exist_ok=True)
    with args.output_file.open('x', encoding='utf-8') as stream:
        json.dump(result, stream, indent=2)
        stream.write('\n')
    print(json.dumps({key: result[key] for key in ('captureObservations', 'uniqueMaterialRecords', 'sourceFamilies', 'gameDrawsSkipped')}))
