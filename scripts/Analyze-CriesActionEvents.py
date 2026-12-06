"""Summarize bounded host-only FOV action diagnostics. No game/runtime writes."""
import argparse
import collections
import csv
import json
import math
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("csv", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
reasons = {0: "qualified", 1: "identity", 2: "prefix-state", 3: "source",
           4: "scene-camera", 5: "candidate-camera", 6: "center", 7: "focal", 8: "basis", 9: "missing-facts"}
by_reason, by_program, phase_ends = collections.Counter(), {}, collections.Counter()
rows, applied, restored = 0, 0, 0
previous_sequence, missing_records = 0, 0
minimum, maximum = None, None
failures = []
metrics = {}
effect_blockers=collections.Counter()
effect_metrics={}
for row in csv.DictReader(args.csv.open(encoding="utf-8-sig")):
    rows += 1
    sequence = int(row["sequence"])
    if sequence <= previous_sequence:
        raise ValueError("Nonmonotonic action events")
    missing_records += sequence - previous_sequence - 1
    previous_sequence = sequence
    tick, kind, program, reason = [int(row[k]) for k in ("tick", "kind", "program", "reason")]
    minimum = tick if minimum is None else min(minimum, tick)
    maximum = tick if maximum is None else max(maximum, tick)
    if kind == 2:
        phase_ends[program] += 1
        effect_blockers[row['flags']]+=1
        for key in ("ratioX", "ratioY", "centerDistanceSquared"):
            value=float(row[key])
            if math.isfinite(value):
                entry=effect_metrics.setdefault(str(program),{}).setdefault(key,[value,value])
                entry[0],entry[1]=min(entry[0],value),max(entry[1],value)
        continue
    name = reasons.get(reason, str(reason))
    by_reason[name] += 1
    by_program.setdefault(program, collections.Counter())[name] += 1
    applied += int(row["applied"])
    restored += int(row["restored"])
    for key in ("ratioX", "ratioY", "centerDistanceSquared", "basisDifference"):
        value = float(row[key])
        if math.isfinite(value):
            entry = metrics.setdefault(name, {}).setdefault(key, [value, value])
            entry[0], entry[1] = min(entry[0], value), max(entry[1], value)
    if (reason not in (0, 2) or int(row["applyReason"])) and len(failures) < 30:
        failures.append(row)

report = dict(scope="Bounded actual host action telemetry; requires user-confirmed action load",
              file=str(args.csv.resolve()), rows=rows,missingRecords=missing_records,
              durationMs=None if minimum is None else maximum-minimum,
              candidateReasons=dict(by_reason), byProgram=by_program,
              genericPostResetPhaseEndPrograms=phase_ends,
              effectBlockerMasks=effect_blockers,effectMetricRanges=effect_metrics,
              applied=applied, restored=restored,
              metricRanges=metrics, diagnosticFailureExamples=failures)
args.output.write_text(json.dumps(report, indent=2), encoding="utf-8")
print(json.dumps({k: report[k] for k in ("rows", "missingRecords", "durationMs", "candidateReasons", "genericPostResetPhaseEndPrograms", "effectBlockerMasks", "effectMetricRanges", "applied", "restored", "metricRanges")}))
