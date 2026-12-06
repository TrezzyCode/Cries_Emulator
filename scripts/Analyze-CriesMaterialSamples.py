"""Analyze PRIVATE bounded sampler observations, never a texture filtering policy."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

HEX = re.compile(r'^[0-9a-f]{64}$')


def number(row, key, low=0, high=2**64-1):
    value = row.get(key)
    if type(value) is not int or not low <= value <= high:
        raise ValueError('Invalid material integer: ' + key)
    return value


def analyze(source):
    if source.is_symlink() or not source.is_file() or source.stat().st_size > 64*1024*1024:
        raise ValueError('Expected bounded ordinary diagnostic log')
    sessions = {}
    with source.open(encoding='utf-8-sig') as stream:
        for line_number, line in enumerate(stream, 1):
            if line_number > 200000 or len(line) > 1024*1024:
                raise ValueError('Diagnostic event budget exceeded')
            row = json.loads(line)
            if row.get('kind') != 12:
                continue
            sample = row.get('materialSample')
            if not isinstance(sample, dict) or sample.get('schema') != 1:
                raise ValueError('Invalid material schema')
            pid = number(row, 'pid', 1, 0xffffffff)
            deadline = number(sample, 'deadline', 1)
            typ = number(sample, 'type', 0, 1)
            eligible = number(sample, 'eligible')
            probes = number(sample, 'probes', 0, 512)
            hits = number(sample, 'randomHits')
            limited = number(sample, 'rateLimited')
            if probes > hits or hits > eligible or limited != hits-probes:
                raise ValueError('Material counter conservation')
            state = sessions.setdefault((pid, deadline), {'rows': [], 'last': None, 'final': None})
            if state['final'] is not None:
                raise ValueError('Material events after completion')
            if state['last'] and any(sample[k] < state['last'][k] for k in ('eligible', 'probes', 'randomHits', 'rateLimited')):
                raise ValueError('Material counter rollback')
            state['last'] = sample
            reason = number(sample, 'reason', 0, 7)
            program = number(sample, 'program', 0, 0xffffffff)
            texture = number(sample, 'texture', 0, 0xffffffff)
            unit = number(sample, 'unit', 0, 0xffffffff)
            group = number(sample, 'shareGroup')
            generation = number(sample, 'programGeneration')
            link = number(sample, 'linkGeneration')
            mode = number(sample, 'mode', 0, 0xffffffff)
            if type(sample.get('indexed')) is not bool:
                raise ValueError('Material indexed flag')
            if typ == 1:
                if reason not in (1, 2, 3, 4) or any((program, texture, group, generation, link, mode, sample['indexed'])) or unit != 0xffffffff:
                    raise ValueError('Material summary identity')
                if reason in (2, 3, 4):
                    state['final'] = sample
                continue
            if not program or not group or not generation or not link or probes != len(state['rows'])+1:
                raise ValueError('Material sample identity/gap')
            number(row, 'context', 1)
            if any(not isinstance(row.get(k), str) or not HEX.fullmatch(row[k]) for k in ('vertex', 'fragment')):
                raise ValueError('Material source digest')
            if reason == 0 and (not texture or unit >= 4096) or reason != 0 and (texture or unit != 0xffffffff):
                raise ValueError('Material binding validity')
            state['rows'].append(row)
    if not sessions:
        raise ValueError('No material observations')
    # Stream insertion order is chronological; deadlines are process uptime,
    # and are deliberately NOT ordered across different native processes.
    (pid, deadline), state = list(sessions.items())[-1]
    final = state['final']
    if not final or final['reason'] == 4 or len(state['rows']) != final['probes']:
        raise ValueError('Incomplete, lost or clock-faulted material session')
    groups, failures = Counter(), Counter()
    for row in state['rows']:
        s = row['materialSample']
        if s['reason']:
            failures[s['reason']] += 1
            continue
        groups[(row['context'], s['shareGroup'], s['programGeneration'], s['linkGeneration'],
                s['program'], s['texture'], s['unit'], s['mode'], s['indexed'], row['vertex'], row['fragment'])] += 1
    entries = [dict(zip(('contextGeneration', 'shareGroup', 'programGeneration', 'linkGeneration',
                          'program', 'textureName', 'unit', 'mode', 'indexed', 'vertex', 'fragment'), key),
                    observedSamples=count, resourceGenerationKnown=False, filterPermitted=False)
               for key, count in groups.most_common()]
    return {'schema': 1, 'pid': pid, 'deadline': deadline, 'eligiblePositiveFamilyDraws': final['eligible'],
            'probes': final['probes'], 'validBindingObservations': sum(groups.values()),
            'rateLimited': final['rateLimited'], 'failuresByReason': dict(failures), 'entries': entries,
            'defaultAction': 'render original', 'gameDrawsSkipped': 0,
            'limitations': ['Samples are pseudorandom and capped; cap/time bias forbids exact frequency extrapolation.',
                           'Texture names may be reused or aliased; groups do not prove storage/resource generations.',
                           'No pixel data or current texture digest was read; historical previews cannot be joined by object name.',
                           'Draw counts do not measure GPU time, screen coverage or FPS headroom.',
                           'No captured game shader/image content belongs in the public repository.']}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('event_log', type=Path)
    parser.add_argument('output_file', type=Path)
    args = parser.parse_args()
    result = analyze(args.event_log)
    with args.output_file.open('x', encoding='utf-8') as output:
        json.dump(result, output, indent=2)
        output.write('\n')
    print(json.dumps({k: result[k] for k in ('probes', 'validBindingObservations', 'rateLimited', 'failuresByReason', 'gameDrawsSkipped')}))
