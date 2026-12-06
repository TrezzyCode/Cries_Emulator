"""Summarize HD-Player PresentMon v1 timestamps per swap chain; never merge frame streams."""
import argparse
import csv
import json
import math
from collections import defaultdict
from pathlib import Path


def percentile(values, p):
    values = sorted(values)
    index = (len(values) - 1) * p
    low = int(index)
    high = min(low + 1, len(values) - 1)
    return values[low] + (values[high] - values[low]) * (index - low)


def summarize(rows):
    streams = defaultdict(list)
    metadata = defaultdict(list)
    for row in rows:
        fields = {key.casefold(): value for key, value in row.items() if key}
        if "timeinseconds" not in fields or "swapchainaddress" not in fields or "processid" not in fields:
            raise ValueError("Expected PresentMon v1 metrics (TimeInSeconds, SwapChainAddress, ProcessID)")
        timestamp = float(fields["timeinseconds"])
        if math.isfinite(timestamp) and timestamp >= 0:
            streams[(fields["processid"], fields["swapchainaddress"])].append(timestamp)
            metadata[(fields["processid"], fields["swapchainaddress"])].append(fields)
    results = []
    for (process, chain), times in streams.items():
        # Repeated timestamp rows do not establish distinct frames.
        times = sorted(set(times))
        if len(times) < 2:
            continue
        intervals = [(b - a) * 1000 for a, b in zip(times, times[1:])]
        duration = times[-1] - times[0]
        record = {
            "processId": process, "swapChain": chain,
            "distinctPresentTimestamps": len(times), "durationSeconds": duration,
            "enginePresentsPerSecond": (len(times) - 1) / duration,
            "intervalMedianMs": percentile(intervals, .5),
            "intervalP95Ms": percentile(intervals, .95),
            "intervalP99Ms": percentile(intervals, .99),
            "intervalsOver16_67Ms": sum(value > 16.67 for value in intervals),
            "intervalsOver33_33Ms": sum(value > 33.33 for value in intervals),
            "intervalMaxMs": max(intervals),
            "intervalsOver8_33Ms": sum(value > 8.33 for value in intervals),
        }
        source_rows = metadata[(process, chain)]
        flags = [row["dropped"] for row in source_rows if row.get("dropped") in ("0", "1")]
        if flags:
            record["presentRecordsMarkedDropped"] = flags.count("1")
            record["presentRecordsMarkedDroppedPercent"] = 100 * flags.count("1") / len(flags)
        record["presentModes"] = sorted({row["presentmode"] for row in source_rows if row.get("presentmode")})
        record["runtimes"] = sorted({row["runtime"] for row in source_rows if row.get("runtime")})
        results.append(record)
    return sorted(results, key=lambda item: item["distinctPresentTimestamps"], reverse=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path)
    parser.add_argument("report", type=Path)
    args = parser.parse_args()
    if args.csv.resolve() == args.report.resolve():
        parser.error("Report must not overwrite CSV input")
    with args.csv.open(newline="", encoding="utf-8-sig") as stream:
        results = summarize(csv.DictReader(stream))
    if not results:
        raise ValueError("No usable frame stream; no FPS result is established")
    report = {
        "source": str(args.csv.resolve()), "streams": results,
        "scope": "Engine presentation timestamps, separately by process/swap chain. Not certified as unique SO2 frames or input latency.",
        "fpsImprovementEstablished": False,
        "limitations": ["No controlled A/B/A comparison in a single capture.", "OpenGL instrumentation is limited; intervals are based on observed kernel present timestamps.", "Do not add swap-chain rates or equate the largest stream with game FPS without verifying attribution."],
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
