"""Analyze one PresentMon stream, preserving stutters and OpenGL metric limits."""
import argparse
import csv
import hashlib
import json
import math
import statistics
from collections import Counter
from pathlib import Path


def percentile(values, quantile):
    ordered = sorted(values)
    index = (len(ordered) - 1) * quantile
    low = int(index)
    return ordered[low] + (ordered[min(low + 1, len(ordered) - 1)] - ordered[low]) * (index - low)


def analyze(source):
    with source.open(encoding='utf-8-sig', newline='') as stream:
        reader = csv.DictReader(stream)
        required = {'Application', 'ProcessID', 'SwapChainAddress', 'PresentRuntime', 'PresentMode', 'TimeInMs', 'MsBetweenPresents'}
        if not required.issubset(reader.fieldnames or []):
            raise ValueError('Expected the reviewed PresentMon CSV column format')
        rows = list(reader)
    if len(rows) < 2:
        raise ValueError('At least two present events are required')
    streams = {(r['ProcessID'], r['SwapChainAddress'], r['PresentRuntime']) for r in rows}
    if len(streams) != 1:
        raise ValueError('Multiple present streams: analyze separately instead of summing FPS')
    if {r['Application'].lower() for r in rows} != {'hd-player.exe'}:
        raise ValueError('Expected the emulator engine, not a client or capture process')
    times = [float(r['TimeInMs']) for r in rows]
    if any(not math.isfinite(t) for t in times) or any(b < a for a, b in zip(times, times[1:])):
        raise ValueError('Present timestamps must be finite and monotonic')
    intervals = []
    unavailable = 0
    for r in rows:
        if r['MsBetweenPresents'] == 'NA':
            unavailable += 1
            continue
        value = float(r['MsBetweenPresents'])
        if not math.isfinite(value) or value < 0:
            raise ValueError('Invalid present interval; do not silently discard it')
        if value > 0:
            intervals.append(value)
    if not intervals or times[-1] == times[0]:
        raise ValueError('No positive interval or capture span')
    runtime = next(iter(streams))[2]
    def distribution(values):
        return {'mean': statistics.mean(values), 'median': statistics.median(values),
                'p95': percentile(values, .95), 'p99': percentile(values, .99), 'max': max(values)}
    metrics = {}
    # Runtime Other has no API start/end instrumentation. In particular, zero
    # CPUWait/MsInPresentAPI must not be interpreted as absence of CPU waiting.
    for name in ('MsBetweenDisplayChange', 'MsUntilDisplayed', 'MsGPUBusy'):
        values = [float(r[name]) for r in rows if r.get(name) not in (None, '', 'NA')]
        if values:
            if any(not math.isfinite(x) or x < 0 for x in values):
                raise ValueError('Invalid metric: ' + name)
            metrics[name] = dict(count=len(values), **distribution(values))
    buckets = []
    for second in range(math.ceil((times[-1] - times[0]) / 1000)):
        selected = [r for r, t in zip(rows, times) if second * 1000 <= t-times[0] < (second+1)*1000]
        values = [float(r['MsBetweenPresents']) for r in selected if r['MsBetweenPresents'] != 'NA' and float(r['MsBetweenPresents']) > 0]
        buckets.append(dict(second=second, eventCount=len(selected),
                            meanPresentFps=1000/statistics.mean(values) if values else None,
                            maxIntervalMs=max(values) if values else None))
    worst_count = max(1, math.ceil(len(intervals) * .01))
    return dict(schema=1, source=str(source.resolve()), sourceSha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                scope='Emulator host present events; unique game frames are not verified',
                events=len(rows), unavailableIntervals=unavailable,
                positiveIntervals=len(intervals), zeroIntervals=len(rows)-len(intervals)-unavailable,
                timeSpanSeconds=(times[-1]-times[0])/1000,
                processId=next(iter(streams))[0], presentRuntime=runtime,
                presentModes=dict(Counter(r['PresentMode'] for r in rows)),
                meanPresentFps=1000/statistics.mean(intervals),
                worstOnePercentMeanPresentFps=1000/statistics.mean(sorted(intervals,reverse=True)[:worst_count]),
                worstOnePercentDefinition='1000 / mean of the slowest ceil(N*0.01) positive present intervals; not a game simulation metric',
                presentIntervalMs=distribution(intervals),
                intervalsAboveMs={str(th):sum(x>th for x in intervals) for th in (8.333,16.667,33.333,50)},
                supplementaryMetrics=metrics, perSecond=buckets,
                limitations=['Capture scene and foreground activity require separate evidence.',
                             'Host present events can contain duplicate game content.',
                             'Runtime Other lacks full present API instrumentation; CPUWait=0 does not prove no CPU waiting.',
                             'GPU metrics are estimates; this alone does not establish a CPU/GPU bottleneck.',
                             'This is one baseline, not an optimization before/after comparison.'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv', type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    result = analyze(args.csv)
    with args.output.open('x', encoding='utf-8') as stream:
        json.dump(result, stream, ensure_ascii=False, indent=2)
        stream.write('\n')
    print(json.dumps({k:result[k] for k in ('events','timeSpanSeconds','meanPresentFps','presentIntervalMs')},indent=2))
