"""Aggregate PRIVATE foreground-batch captures into a per-weapon identity candidate report.

Phase 1 of the gun channel: identify only. The report never installs, replaces or filters
anything; every row needs human review before it can become an identity table entry.
"""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import re

MAX_COHORTS = 400
MAX_COHORT_BYTES = 1024 * 1024
MAX_DRAWS = 64
DIGEST = re.compile('[0-9a-f]{64}')
LABEL = re.compile('[A-Za-z0-9._-]{1,48}')
WEAPON_ROLE, ARM_ROLE = 1, 2


def _plain(path):
    if path.is_symlink():
        raise ValueError('Symbolic links are not accepted')
    return path


def read_capture(directory):
    """Return one list of cohorts; each cohort is a set of (vertex, fragment, count, role, indexed)."""
    directory = _plain(Path(directory))
    if not directory.is_dir():
        raise ValueError('Capture directory missing: ' + directory.name)
    files = sorted(directory.glob('cohort-*.json'))
    if not files or len(files) > MAX_COHORTS:
        raise ValueError('Capture has no cohorts or exceeds the cohort budget: ' + directory.name)
    cohorts = []
    for file in files:
        _plain(file)
        if file.stat().st_size > MAX_COHORT_BYTES:
            raise ValueError('Cohort file too large')
        data = json.loads(file.read_text(encoding='utf-8-sig'))
        draws = data.get('draws')
        if not isinstance(draws, list) or not 1 <= len(draws) <= MAX_DRAWS:
            raise ValueError('Cohort draw budget violated')
        keys = set()
        for draw in draws:
            vertex, fragment = draw.get('vertexSourceSha256'), draw.get('fragmentSourceSha256')
            count, role = draw.get('count'), draw.get('role')
            if not (isinstance(vertex, str) and DIGEST.fullmatch(vertex) and isinstance(fragment, str) and DIGEST.fullmatch(fragment)):
                raise ValueError('Invalid source digest')
            if type(count) is not int or count < 3 or count % 3 or role not in (WEAPON_ROLE, ARM_ROLE) or type(draw.get('indexed')) is not bool:
                raise ValueError('Invalid draw identity fields')
            keys.add((vertex, fragment, count, role, draw['indexed']))
        cohorts.append(keys)
    return cohorts


def analyze(manifest, base):
    if manifest.get('schema') != 1 or not isinstance(manifest.get('labels'), list) or not 1 <= len(manifest['labels']) <= 64:
        raise ValueError('Unsupported census manifest')
    per_label = {}
    for entry in manifest['labels']:
        label = entry.get('label')
        if not isinstance(label, str) or not LABEL.fullmatch(label) or label in per_label:
            raise ValueError('Invalid or duplicate label')
        captures = entry.get('captures')
        if not isinstance(captures, list) or not 1 <= len(captures) <= 8:
            raise ValueError('Each label needs one to eight captures')
        presence = defaultdict(lambda: {'cohorts': 0, 'captures': 0})
        total = 0
        for capture in captures:
            path = Path(capture)
            if not path.is_absolute():
                path = Path(base) / path
            cohorts = read_capture(path)
            total += len(cohorts)
            seen = set()
            for keys in cohorts:
                for key in keys:
                    presence[key]['cohorts'] += 1
                    seen.add(key)
            for key in seen:
                presence[key]['captures'] += 1
        per_label[label] = dict(cohorts=total, captures=len(captures), presence=presence, weaponClass=entry.get('class'))
    # A family is stable inside one label when it is present in most cohorts and, if there are
    # several captures, in at least two of them. Short-lived effects therefore stay transient.
    stable = {}
    for label, info in per_label.items():
        rows = {}
        for key, value in info['presence'].items():
            ratio = value['cohorts'] / info['cohorts']
            if ratio >= 0.5 and value['captures'] >= min(2, info['captures']):
                rows[key] = ratio
        stable[label] = rows
    owners = defaultdict(set)
    for label, rows in stable.items():
        for key in rows:
            owners[key].add(label)
    report_labels = []
    signatures = {}
    for label, info in per_label.items():
        weapon = sorted(k for k in stable[label] if k[3] == WEAPON_ROLE)
        exclusive = [k for k in weapon if owners[k] == {label}]
        shared = [k for k in weapon if owners[k] != {label}]
        transient = sorted(k for k in info['presence'] if k not in stable[label])
        signatures[label] = frozenset(weapon)
        report_labels.append(dict(
            label=label, weaponClass=info['weaponClass'], captures=info['captures'], cohorts=info['cohorts'],
            exclusiveWeaponFamilies=[_row(k, stable[label][k], sorted(owners[k])) for k in exclusive],
            sharedWeaponFamilies=[_row(k, stable[label][k], sorted(owners[k])) for k in shared],
            armFamilies=[_row(k, stable[label][k], sorted(owners[k])) for k in sorted(k for k in stable[label] if k[3] == ARM_ROLE)],
            transientFamilyCount=len(transient),
            identifiable=bool(exclusive),
            verdict='identifiable by an exclusive weapon-role family' if exclusive else
                    ('no stable weapon-role draw seen' if not weapon else 'weapon draws are shared with other labels; needs a finer feature')))
    by_signature = defaultdict(list)
    for label, signature in signatures.items():
        if signature:
            by_signature[signature].append(label)
    indistinguishable = sorted(sorted(group) for group in by_signature.values() if len(group) > 1)
    # Shader pairs that several labels share are the natural "class" key for per-class replacement.
    pair_labels = defaultdict(set)
    for label, rows in stable.items():
        for key in rows:
            if key[3] == WEAPON_ROLE:
                pair_labels[(key[0], key[1])].add(label)
    pairs = [dict(vertex=k[0], fragment=k[1], labels=sorted(v)) for k, v in sorted(pair_labels.items(), key=lambda x: (-len(x[1]), x[0]))]
    return dict(schema=1, labels=report_labels, indistinguishableLabelGroups=indistinguishable, weaponShaderPairs=pairs,
                reviewRequired=True, installable=False, filteringEnabled=False, replacementEnabled=False,
                scope='Observed qualified foreground draws only; identity candidates, not action, skin or gameplay evidence')


def _row(key, ratio, owners):
    return dict(vertex=key[0], fragment=key[1], indexCount=key[2], role=key[3], indexed=key[4], cohortRatio=round(ratio, 3), seenIn=owners)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('manifest', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--base', type=Path, default=Path('D:/Cries.prj/inspect/viewmodel-runtime'))
    args = parser.parse_args()
    if args.output.exists():
        parser.error('Preserve prior report; choose a fresh output')
    if args.manifest.stat().st_size > 64 * 1024:
        parser.error('Manifest too large')
    result = analyze(json.loads(args.manifest.read_text(encoding='utf-8-sig')), args.base)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open('x', encoding='utf-8') as stream:
        json.dump(result, stream, indent=2)
        stream.write('\n')
    print(json.dumps(dict(labels=len(result['labels']), identifiable=sum(1 for r in result['labels'] if r['identifiable']),
                          indistinguishable=len(result['indistinguishableLabelGroups']), installable=False)))
