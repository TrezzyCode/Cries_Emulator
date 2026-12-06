# Publishing and ongoing sync

Repository: https://github.com/TrezzyCode/Cries_Emulator (public).

## Completing future development work

1. Complete the authorized change and focused verification. New application UI still needs preview approval.
2. Run `scripts/Sync-Cries.ps1 -Message "Describe the completed change"` from ordinary PowerShell. It stages reviewed development paths, scans exact staged blobs, commits, fetches and checks ancestry, pushes main without force, then verifies the remote commit.
3. Mention the commit and any validation limits in the handoff. If network/authentication fails, retain the local commit and report it; do not claim the update is synced.
4. Publish a new immutable release asset only when a corresponding component package has been built and checked. Source pushes do not automatically update a user's installed simulator.

This workflow is used at the end of subsequent development updates. No unattended background watcher uploads arbitrary local file changes.

## Excluded content

Original vendor installers/engine libraries, personal Android images, APK/OBB/game resources, accounts/tokens, machine captures/logs, backups, tool caches and personal viewmodel preferences must remain outside Git and Releases. Binary updates belong in Releases, not source history. There is no third-party redistribution license implied by this repository.

`Test-CriesRepository.py --index` checks allowed paths, size and known credential signatures. It is an additional guard, not proof that arbitrary future files are safe; review new files before publishing.

## Component release

The initial RC11/C1 asset contains only Cries-authored runtime components, a 22-entry catalog, sanitized review evidence, guarded upgrade scripts and checksums. It requires an existing matching BlueStacks/Cries UI30 setup at `D:\Cries.prj`. Use the release README and installer for deployment; ordinary launches then use Cries.exe. A full clean installer is future work.

`Publish-CriesRelease.ps1` publishes a prepared ZIP and checksum to GitHub using the existing Git credential manager. Credentials remain in memory and are never saved in the repository. Use a new tag/version for changed assets; existing releases are not overwritten.
