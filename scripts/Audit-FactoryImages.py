"""Compare installed BS4 factory disks to the original installer archive, without copying disks."""
import argparse
import hashlib
import json
import subprocess
from pathlib import Path


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(4 * 1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest().upper()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", required=True, type=Path)
    parser.add_argument("--engine", required=True, type=Path)
    parser.add_argument("--sevenzip", required=True, type=Path)
    parser.add_argument("--report", required=True, type=Path)
    args = parser.parse_args()
    names = ("Data.vdi", "Root.vdi", "fastboot.vdi")
    if args.report.resolve() in {args.archive.resolve(), *(args.engine / "Android" / n for n in names)}:
        parser.error("Report must not overwrite an input")
    records = []
    for name in names:
        entry = "Engine\\Android\\" + name
        installed = args.engine / "Android" / name
        process = subprocess.Popen(
            [str(args.sevenzip), "x", "-so", "-bd", "-y", str(args.archive), entry],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        original_hash = hashlib.sha256()
        installed_hash = hashlib.sha256()
        differences = []
        differing_bytes = 0
        original_size = 0
        with installed.open("rb") as stream:
            while True:
                a = process.stdout.read(4 * 1024 * 1024)
                if not a:
                    break
                b = stream.read(len(a))
                original_hash.update(a)
                installed_hash.update(b)
                if a != b:
                    for i, (left, right) in enumerate(zip(a, b)):
                        if left != right:
                            differing_bytes += 1
                            if len(differences) < 32:
                                differences.append(original_size + i)
                    differing_bytes += abs(len(a) - len(b))
                original_size += len(a)
            tail = stream.read()
            installed_hash.update(tail)
            differing_bytes += len(tail)
        error = process.stderr.read()
        if process.wait() != 0 or original_size == 0:
            raise RuntimeError("Could not read original archive entry: " + entry)
        record = {
            "file": name, "archiveEntry": entry, "originalBytes": original_size,
            "installedBytes": installed.stat().st_size,
            "originalSha256": original_hash.hexdigest().upper(),
            "installedSha256": installed_hash.hexdigest().upper(),
            "identical": differing_bytes == 0, "differingBytes": differing_bytes,
            "firstDifferenceOffsets": differences,
        }
        records.append(record)
        print(json.dumps(record), flush=True)
    report = {
        "sourceArchive": str(args.archive.resolve()), "sourceArchiveSha256": digest(args.archive),
        "files": records, "allFactoryDisksIdentical": all(r["identical"] for r in records),
        "scope": "Byte comparison of factory base disks only; does not inspect or certify user differencing disks or a release package.",
        "runtimeModified": False,
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
