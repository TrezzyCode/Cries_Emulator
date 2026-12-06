"""Read-only semantic comparison of a supplied BS4 profile and active runtime scheme."""
import argparse
import hashlib
import json
from pathlib import Path


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def differences(a, b, path="$", result=None):
    result = [] if result is None else result
    if type(a) is not type(b):
        # JSON numeric spelling 1 / 1.0 does not alter a control value.
        if isinstance(a, (int, float)) and not isinstance(a, bool) and isinstance(b, (int, float)) and not isinstance(b, bool) and a == b:
            return result
        result.append(path)
    elif isinstance(a, dict):
        for key in sorted(a.keys() | b.keys()):
            if key not in a or key not in b:
                result.append(f"{path}.{key}")
            else:
                differences(a[key], b[key], f"{path}.{key}", result)
    elif isinstance(a, list):
        if len(a) != len(b):
            result.append(f"{path}.length")
        for i, (x, y) in enumerate(zip(a, b)):
            differences(x, y, f"{path}[{i}]", result)
    elif a != b:
        result.append(path)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("runtime", type=Path)
    parser.add_argument("report", type=Path)
    args = parser.parse_args()
    if args.report.resolve() in (args.candidate.resolve(), args.runtime.resolve()):
        parser.error("Report must not overwrite either input")
    original = json.loads(args.candidate.read_text(encoding="utf-8-sig"))
    runtime = json.loads(args.runtime.read_text(encoding="utf-8-sig"))
    left = [s for s in original["ControlSchemes"] if s.get("Selected") is True]
    right = [s for s in runtime["ControlSchemes"] if s.get("Selected") is True]
    if len(left) != 1 or len(right) != 1:
        raise ValueError("Expected exactly one selected scheme in each input")
    changed = differences(left[0], right[0])
    controls_changed = differences(left[0]["GameControls"], right[0]["GameControls"])
    report = {
        "candidateSha256": sha256(args.candidate),
        "runtimeFileSha256": sha256(args.runtime),
        "candidateControlCount": len(left[0]["GameControls"]),
        "runtimeSelectedControlCount": len(right[0]["GameControls"]),
        "selectedSchemeEqual": not changed,
        "controlsEqual": not controls_changed,
        "schemeChangedPaths": changed,
        "controlChangedPaths": controls_changed,
        "inputsModified": False,
        "note": "Whole runtime file may include additional stock schemes. Comparison preserves control order and includes all selected scheme fields; it does not prove gameplay behavior.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, ensure_ascii=False))


if __name__ == "__main__":
    main()
