"""Apply/restore a fixed Android background-only profile; never uninstall or clear data."""
import argparse
import hashlib
import json
import re
import subprocess
import urllib.request
import winreg
from datetime import datetime, timezone
from pathlib import Path

REG = r"SOFTWARE\BlueStacks_bgp64"
TARGETS = {
    "com.android.printspooler": ("disable-user", 3),
    "com.android.printservice.recommendation": ("disable-user", 3),
    "com.google.android.syncadapters.calendar": ("disable-user", 3),
}
APK_HASHES = {
    "com.android.printspooler": "09f533379eb432bfe3cc1b2f74ddc4d061bdceaec1742f4054c95ec7e9947ea0",
    "com.android.printservice.recommendation": "35564745189cd758236659b4e6a98bb97c5da81a3a98b6c0544c36e25b3a6d86",
    "com.google.android.syncadapters.calendar": "ce3a2ab097db6ef4883eab4bd6f14c78902c3594f8858f121c6de1b82d02d56a",
}
PROTECTED = ["com.axlebolt.standoff2", "com.google.android.gms", "com.google.android.gsf",
             "com.google.android.gsf.login", "com.google.android.play.games", "com.android.vending",
             "com.android.chrome", "com.android.inputmethod.latin", "com.bluestacks.BstCommandProcessor",
             "com.bluestacks.appguidance", "com.bluestacks.appmart", "com.bluestacks.home",
             "com.android.providers.contacts", "com.android.providers.calendar",
             "com.google.android.syncadapters.contacts"]
COMMANDS = {0: "default-state", 1: "enable", 2: "disable", 3: "disable-user", 4: "disable-until-used"}


def now():
    return datetime.now(timezone.utc).isoformat()


def readreg(path, name):
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, path, 0, winreg.KEY_READ | winreg.KEY_WOW64_64KEY) as key:
        return winreg.QueryValueEx(key, name)[0]


def atomic_write(path, data):
    temp = path.with_suffix(".tmp")
    temp.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    temp.replace(path)


def parse_state(dump):
    match = re.search(r"^\s*User 0:.*?\benabled=(\d+)", dump, re.M)
    if not match:
        raise ValueError("Missing Android user 0 package state")
    result = {"enabled": int(match[1]), "enabledComponents": [], "disabledComponents": []}
    user_section = dump[match.end():].split("\n\n", 1)[0]
    current = None
    for line in user_section.splitlines():
        stripped = line.strip()
        if stripped in ("enabledComponents:", "disabledComponents:"):
            current = stripped[:-1]
        elif stripped.endswith(":"):
            current = None
        elif current and stripped and not re.search(r"[=\s]", stripped):
            result[current].append(stripped)
    for key in ("enabledComponents", "disabledComponents"):
        result[key].sort()
    return result


class Android:
    def __init__(self, root, instance):
        if not re.fullmatch(r"Android(?:_[0-9]+)?", instance):
            raise ValueError("Invalid instance")
        if readreg(REG, "Version") != "4.220.0.4001":
            raise ValueError("Unsupported base version")
        runtime = Path(readreg(REG, "UserDefinedDir")).resolve()
        if runtime != (root / "runtime/BlueStacks_bgp64").resolve():
            raise ValueError("Installed project location mismatch")
        guest = REG + "\\Guests\\" + instance
        if re.findall(r"(?:^|\s)abivalue=(\d+)(?=\s|$)", readreg(guest, "BootParameters")) != ["7"]:
            raise ValueError("Target must be N64 (32 bit apps)")
        self.adb = Path(readreg(REG, "InstallDir")) / "HD-Adb.exe"
        self.serial = "127.0.0.1:" + str(readreg(guest + "\\Config", "BstAdbPort"))
        port = readreg(guest + "\\Config", "BstAndroidPort")
        request = urllib.request.Request(f"http://127.0.0.1:{port}/connectHost",
                                         headers={"x_api_token": readreg(REG, "ApiToken")})
        opener = urllib.request.build_opener(urllib.request.ProxyHandler({}), NoRedirect())
        with opener.open(request, timeout=5) as response:
            if json.load(response).get("result") != "ok":
                raise ValueError("Original guest debug connection did not acknowledge")
        self.run("connect", self.serial, device=False)
        if self.run("shell", "getprop", "ro.build.version.sdk").strip() != "25":
            raise ValueError("Expected Android SDK 25")

    def run(self, *args, device=True):
        result = subprocess.run([str(self.adb)] + (["-s", self.serial] if device else []) + list(args),
                                capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=20)
        if result.returncode != 0 or "error: closed" in result.stderr:
            detail = (result.stderr or result.stdout).strip()[:800]
            raise RuntimeError("ADB command failed: " + " ".join(args[:3]) + ": " + detail)
        return result.stdout

    def state(self, package):
        return parse_state(self.run("shell", "dumpsys", "package", package))

    def target_state(self, target, package_states):
        package, _, component = target.partition("/")
        state = package_states[package]
        if not component:
            return state["enabled"]
        if component in state["enabledComponents"]:
            return 1
        if component in state["disabledComponents"]:
            return 2
        return 0


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args, **kwargs):
        return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("apply", "restore"))
    parser.add_argument("--root", required=True, type=Path)
    parser.add_argument("--instance", required=True)
    parser.add_argument("--manifest", required=True, type=Path)
    args = parser.parse_args()
    root = args.root.resolve(strict=True)
    manifest = (root / args.manifest).resolve()
    manifest.relative_to(root / "backups/android-lite")
    android = Android(root, args.instance)
    packages = sorted(set(PROTECTED) | {p.split("/")[0] for p in TARGETS})
    current = {package: android.state(package) for package in packages}
    if args.mode == "apply":
        if manifest.exists():
            raise ValueError("Refusing to overwrite an earlier snapshot")
        for package, expected in APK_HASHES.items():
            path_output = android.run("shell", "pm", "path", "--user", "0", package).strip()
            if not re.fullmatch(r"package:/(?:system/app|data/downloads)/[A-Za-z0-9_./-]+\.apk", path_output):
                raise ValueError("Unexpected reviewed-package APK location")
            local_apk = root / "inspect/android-lite" / (package + ".apk")
            android.run("pull", path_output[len("package:"):], str(local_apk))
            if hashlib.sha256(local_apk.read_bytes()).hexdigest() != expected:
                raise ValueError("Reviewed APK fingerprint mismatch: " + package)
        data = {"schema": 1, "createdAt": now(), "instance": args.instance, "status": "applying",
                "root": str(root), "before": current, "changes": [
                    {"target": target, "before": android.target_state(target, current),
                     "after": desired, "attempted": False, "verified": False}
                    for target, (_, desired) in TARGETS.items()]}
        manifest.parent.mkdir(parents=True, exist_ok=False)
        atomic_write(manifest, data)
        operations = data["changes"]
    else:
        data = json.loads(manifest.read_text(encoding="utf-8"))
        if data["schema"] != 1 or data["instance"] != args.instance or Path(data["root"]).resolve() != root:
            raise ValueError("Snapshot does not belong to this project/instance")
        if set(c["target"] for c in data["changes"]) != set(TARGETS):
            raise ValueError("Snapshot targets outside the fixed profile")
        operations = list(reversed(data["changes"]))
        # Never overwrite unexpected intervening enabled-state changes.
        for change in operations:
            if android.target_state(change["target"], current) not in (change["before"], change["after"]):
                raise ValueError("Target state changed outside this profile")
    for change in operations:
        desired = change["after"] if args.mode == "apply" else change["before"]
        if desired not in COMMANDS or change["target"] not in TARGETS:
            raise ValueError("Invalid fixed-profile operation")
        package = change["target"].split("/")[0]
        if android.target_state(change["target"], {package: android.state(package)}) == desired:
            change["verified"] = True
            atomic_write(manifest, data)
            continue
        change["attempted"] = True
        atomic_write(manifest, data)
        android.run("shell", "pm", COMMANDS[desired], "--user", "0", change["target"])
        state = android.state(package)
        if android.target_state(change["target"], {package: state}) != desired:
            raise ValueError("Enabled-state verification failed: " + change["target"])
        change["verified"] = True
        atomic_write(manifest, data)
        print(json.dumps({"target": change["target"], "state": desired, "verified": True}))
    after = {package: android.state(package) for package in packages}
    for package in PROTECTED:
        reference = current[package] if args.mode == "apply" else data["before"][package]
        if after[package] != reference:
            raise ValueError("Protected package enabled state changed: " + package)
    data.update(status="applied" if args.mode == "apply" else "restored", after=after, completedAt=now())
    atomic_write(manifest, data)
    print(json.dumps({"status": data["status"], "targets": len(TARGETS), "protectedPackageStatesUnchanged": True}))


if __name__ == "__main__":
    main()
