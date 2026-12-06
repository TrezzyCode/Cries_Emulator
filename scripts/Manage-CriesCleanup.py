"""Quarantine verified unused stock keymaps/build reports; preserve user data.

Uses a fixed cleanup scope. Plan is read-only apart from writing its manifest.
Apply/restore validate hashes and paths before moving files. No files are deleted.
"""
import argparse
import hashlib
import json
import re
import shutil
from datetime import datetime, timezone
from pathlib import Path

RUNTIME = Path("runtime/BlueStacks_bgp64")
MAPPER = RUNTIME / "Engine/UserData/InputMapper"
DIAGNOSTICS = {
    RUNTIME / "Client/Bluestacks.exe.CodeAnalysisLog.xml",
    RUNTIME / "Client/Bluestacks.exe.lastcodeanalysissucceeded",
}
PROTECTED = [
    Path("profiles/so2/user-keymap-v1.cfg"),
    MAPPER / "com.axlebolt.standoff2.cfg",
    MAPPER / "UserFiles/com.axlebolt.standoff2.cfg",
    RUNTIME / "Client/Bluestacks.exe",
    RUNTIME / "Client/HD-Common.dll",
]
PACKAGE = re.compile(r"[A-Za-z][A-Za-z0-9_]*(?:\.[A-Za-z][A-Za-z0-9_]*)+")


def now():
    return datetime.now(timezone.utc).isoformat()


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest().upper()


def inside(root, relative):
    relative = Path(relative)
    if relative.is_absolute() or ".." in relative.parts or not relative.parts:
        raise ValueError("Unsafe relative path")
    result = root / relative
    result.resolve().relative_to(root.resolve())
    return result


def write(path, data):
    # Atomic checkpoint inside the same already-validated project folder.
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    temporary.replace(path)


def installed(root):
    data = json.loads((root / "inspect/cleanup-installed-packages.json").read_text(encoding="utf-8-sig"))
    packages = set(data["packages"])
    if "com.axlebolt.standoff2" not in packages or len(packages) < 30:
        raise ValueError("Complete installed-package audit required")
    return data, packages


def allowed(relative, packages):
    if relative in DIAGNOSTICS:
        return "build-analysis-artifact"
    if (relative.parent == MAPPER and relative.suffix == ".cfg"
            and PACKAGE.fullmatch(relative.stem) and relative.stem not in packages):
        return "uninstalled-game-stock-keymap"
    raise ValueError("Entry is outside the fixed cleanup scope: " + str(relative))


def verify_protected(root, records):
    for item in records:
        path = inside(root, item["path"])
        if not path.is_file() or digest(path) != item["sha256"]:
            raise ValueError("Protected file changed: " + item["path"])


def plan(root, manifest):
    audit, packages = installed(root)
    candidates = [p for p in (root / MAPPER).glob("*.cfg")
                  if PACKAGE.fullmatch(p.stem) and p.stem not in packages]
    candidates += [root / p for p in DIAGNOSTICS if (root / p).is_file()]
    records = []
    for path in sorted(candidates):
        relative = path.relative_to(root)
        source = inside(root, relative)
        records.append({"path": relative.as_posix(), "bytes": source.stat().st_size,
                        "sha256": digest(source), "category": allowed(relative, packages),
                        "state": "planned"})
    protected = [{"path": p.as_posix(), "sha256": digest(inside(root, p))} for p in PROTECTED]
    data = {"schema": 1, "createdAt": now(), "root": str(root),
            "backup": "backups/cleanup/" + datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ"),
            "installedPackages": sorted(packages), "packageAuditAt": audit["capturedAt"],
            "protected": protected, "files": records, "status": "planned"}
    write(manifest, data)
    return data


def execute(root, manifest, restore):
    data = json.loads(manifest.read_text(encoding="utf-8"))
    if data["schema"] != 1 or Path(data["root"]).resolve() != root:
        raise ValueError("Manifest project mismatch")
    backup_rel = Path(data["backup"])
    if backup_rel.parent != Path("backups/cleanup"):
        raise ValueError("Backup location outside the cleanup area")
    backup = inside(root, backup_rel)
    if not restore and backup.exists():
        raise ValueError("Backup already exists; inspect the checkpoint rather than reapplying")
    _, current_packages = installed(root)
    verify_protected(root, data["protected"])
    paths = [item["path"] for item in data["files"]]
    if len(paths) != len(set(paths)):
        raise ValueError("Duplicate manifest entries")
    operations = []
    # Complete preflight: no moves until every entry is valid.
    for item in data["files"]:
        relative = Path(item["path"])
        allowed(relative, set(data["installedPackages"]))
        if not restore:
            allowed(relative, current_packages)
        active = inside(root, relative)
        archived = inside(backup, relative)
        source, target = (archived, active) if restore else (active, archived)
        if restore and not source.exists() and target.is_file() and digest(target) == item["sha256"]:
            continue  # Already restored or never moved in an interrupted apply.
        if not source.is_file() or source.stat().st_size != item["bytes"] or digest(source) != item["sha256"]:
            raise ValueError("Source is missing or changed: " + str(source))
        if target.exists():
            raise ValueError("Refusing to overwrite: " + str(target))
        operations.append((item, source, target))
    if not restore:
        backup.mkdir(parents=True, exist_ok=False)
    data["status"] = "restoring" if restore else "applying"
    write(manifest, data)
    for item, source, target in operations:
        target.parent.mkdir(parents=True, exist_ok=True)
        # Resolved source/destination were verified under the canonical root above.
        shutil.move(str(source), str(target))
        item["state"] = "restored" if restore else "quarantined"
        write(manifest, data)
        if digest(target) != item["sha256"] or source.exists():
            raise ValueError("Move verification failed: " + item["path"])
    verify_protected(root, data["protected"])
    data["status"] = "restored" if restore else "applied"
    data["completedAt"] = now()
    write(manifest, data)
    shutil.copy2(manifest, backup / "manifest.json")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["plan", "apply", "restore"])
    parser.add_argument("--root", required=True, type=Path)
    parser.add_argument("--manifest", required=True, type=Path)
    args = parser.parse_args()
    root = args.root.resolve(strict=True)
    manifest = inside(root, args.manifest)
    manifest.parent.mkdir(parents=True, exist_ok=True)
    if args.mode == "plan" and manifest.exists():
        raise ValueError("Refusing to overwrite an existing manifest")
    data = plan(root, manifest) if args.mode == "plan" else execute(root, manifest, args.mode == "restore")
    print(json.dumps({"status": data["status"], "files": len(data["files"]),
                      "bytes": sum(item["bytes"] for item in data["files"]),
                      "backup": data["backup"], "manifest": str(manifest)}, ensure_ascii=True))


if __name__ == "__main__":
    main()
