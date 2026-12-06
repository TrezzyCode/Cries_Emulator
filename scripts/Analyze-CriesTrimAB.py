"""Compare bounded readback-free OFF/ON/ON/OFF host-present windows, per stream."""
import argparse
import csv
import json
import math
import statistics
from collections import defaultdict
from pathlib import Path


def percentile(values, q):
    return sorted(values)[max(0, math.ceil(len(values) * q) - 1)]


def analyze(folder):
    phases = json.loads((folder / 'phases.json').read_text(encoding='utf-8-sig'))
    capture = json.loads((folder / 'capture.json').read_text(encoding='utf-8-sig'))
    if phases.get('status') != 'phases-completed' or capture.get('status') != 'captured':
        raise ValueError('Both phase orchestration and ETW capture must have completed')
    if not phases.get('protectedPreserved') or not capture.get('configStable'):
        raise ValueError('Settings/configuration changed')
    for key in ('build', 'nativePid', 'controllerPid', 'qpcFrequency'):
        if phases.get(key) != capture.get(key):
            raise ValueError('Capture/phase identity or clock mismatch: ' + key)
    frequency = phases['qpcFrequency']
    if not isinstance(frequency, int) or frequency <= 0:
        raise ValueError('Positive integral QPC frequency required')
    windows = phases['phases']
    if [p['name'] for p in windows] != ['OFF-1', 'ON-1', 'ON-2', 'OFF-2']:
        raise ValueError('Expected the counterbalanced OFF/ON/ON/OFF sequence')
    previous_end = 0
    for window, filtered in zip(windows, (False, True, True, False)):
        start, end = window['startQpc'], window['endQpc']
        if not isinstance(start, int) or not isinstance(end, int) or start < previous_end or (end-start)/frequency < 7.5:
            raise ValueError('Invalid/overlapping/short QPC window')
        previous_end = end
        if window['filtered'] is not filtered or window['captureLease'] != 0 or not window.get('foregroundVerified'):
            raise ValueError('Unexpected filter state or texture readback during measurement')
        if filtered:
            a, b = window['startTrim'], window['endTrim']
            if window['endTick'] >= window['trimDeadline'] or any(t['valid'] != 1 or t['unsafe'] != 0 for t in (a, b)):
                raise ValueError('Filter lost qualification or expired during measurement')
            if a['invalidations'] != b['invalidations'] or a['captured'] != b['captured'] or b['zeroed'] <= a['zeroed']:
                raise ValueError('No stable selected-draw interception across the on window')
        elif window['trimDeadline'] != 0:
            raise ValueError('Off window had a preview lease')
    groups = defaultdict(list)
    with (folder / 'frames.csv').open(encoding='utf-8-sig', newline='') as stream:
        reader = csv.DictReader(stream)
        fields = set(reader.fieldnames or [])
        required = {'Application', 'ProcessID', 'SwapChainAddress', 'PresentMode'}
        modern = {'PresentRuntime', 'TimeInQPC'}.issubset(fields)
        classic = {'Runtime', 'QPCTime'}.issubset(fields)
        if not required.issubset(fields) or modern == classic:
            raise ValueError('Expected pinned PresentMon v1 --qpc_time CSV schema')
        runtime_column, clock_column = ('PresentRuntime', 'TimeInQPC') if modern else ('Runtime', 'QPCTime')
        for row in reader:
            if row['Application'].lower() != 'hd-player.exe' or int(row['ProcessID']) != phases['nativePid']:
                raise ValueError('Unexpected application/process in capture')
            tick = int(row[clock_column])
            key = (row['ProcessID'], row['SwapChainAddress'], row[runtime_column])
            if groups[key] and tick < groups[key][-1]:
                raise ValueError('Non-monotonic present QPCs')
            groups[key].append(tick)
    streams = []
    for key, times in groups.items():
        result = []
        for window in windows:
            selected = [t for t in times if window['startQpc'] <= t < window['endQpc']]
            if len(selected) < 30 or (selected[-1]-selected[0])/frequency < 7:
                break
            # Retain every in-window interval, including stalls and duplicate-QPC
            # events. Only pairs crossing a phase boundary are excluded.
            values = [(b-a)*1000/frequency for a, b in zip(selected, selected[1:])]
            result.append(dict(name=window['name'], events=len(selected), zeroIntervals=sum(x == 0 for x in values),
                               coveredSeconds=(selected[-1]-selected[0])/frequency,
                               intervalMs=dict(mean=statistics.mean(values), median=statistics.median(values),
                                               p95=percentile(values, .95), p99=percentile(values, .99), max=max(values))))
        if len(result) != 4:
            continue
        comparisons = []
        for off, on in ((result[0], result[1]), (result[3], result[2])):
            comparisons.append(dict(off=off['name'], on=on['name'],
                                    meanReductionPct=(off['intervalMs']['mean']-on['intervalMs']['mean'])/off['intervalMs']['mean']*100,
                                    p95ReductionPct=(off['intervalMs']['p95']-on['intervalMs']['p95'])/off['intervalMs']['p95']*100 if off['intervalMs']['p95'] else None))
        streams.append(dict(processId=key[0], swapChain=key[1], runtime=key[2], windows=result, comparisons=comparisons))
    if not streams:
        raise ValueError('No single present stream covers all four windows sufficiently')
    return dict(schema=1, status='analyzed', build=phases['build'], streams=streams,
                scope='Host presentation intervals; streams are never summed; not verified unique game FPS',
                limitations=['Same scene, weapon and continuous input require user confirmation.',
                             'This short counterbalanced capture does not establish general/all-map improvement.',
                             'All stalls and duplicate-QPC events within each phase are retained.',
                             'No texture readback is allowed during measured windows; warmup is excluded.',
                             'Runtime Other/GDI timing does not establish game simulation or input latency.'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    args = parser.parse_args()
    result = analyze(args.folder)
    with (args.folder / 'comparison.json').open('x', encoding='utf-8') as stream:
        json.dump(result, stream, ensure_ascii=False, indent=2)
        stream.write('\n')
    print(json.dumps(result, ensure_ascii=False, indent=2))
