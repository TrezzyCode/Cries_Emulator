# Render observer diagnostic overhead

## Optional host accelerometer polling, 2026-12-06

The first subsystem optimization is installed in the development runtime. The stock player always starts an accelerometer worker, whose inactive branch sleeps for 200 ms before polling again. Instead of deleting sensor/boot initialization, the Cries-authored patch adds a single guarded return at the worker entry. Its original body remains available.

The guard requires both the explicit process environment flag and the actual Android_1 command-line argument. The release controller sets that flag only when the scoped SO2 policy is enabled and the current keymap contains only the reviewed Dpad/Pan/Swipe/Tap control types. Missing/invalid policy, tilt/script/unknown controls and other instances retain the original worker. Policy changes take effect on a normal restart; adding sensor-dependent controls to a running session requires restarting with the optimization disabled.

Only one method changes. The remaining **1,588 method bodies**, original worker body, assembly identity and embedded resources are checked against the pinned factory player. Camera, direction updates, input, rendering and deferred boot initialization are retained. Both the managed controller and native rendering trust gate pin the exact authored player hash; no identity check is removed. This does not run or install any community replacement binary, registry preset or global driver profile.

Seven owned execution cases verified the scoped early return and original fallback; nine policy cases verified conservative handling of unsupported keymaps. The existing native observer/catalog/snapshot and OpenGL export/transparency checks passed. Ordinary installed startup reached home with healthy native/control connection, and the actual player log recorded the unique disabled-worker branch. Current FOV, keymap and reviewed-catalog hashes were unchanged.

This removes a specific background poller; **no game FPS gain has been measured**. It does not parallelize the game's main thread, lower resolution, remove game assets or particles, or assert that the guest does not subscribe to sensors.

The public repository contains the patcher and owned tests. The private composite package includes a vendor-derived player and is not a redistributable public emulator release. The legacy public component packager refuses this tuned-player runtime until an appropriate distribution format exists.

## Audit-only optimization, 2026-12-06

`CvProgramAuditDraw` previously analysed the scene/candidate camera relationship before checking whether that diagnostic category had already been recorded. Stable draws therefore repeated decomposition/matrix math without producing additional diagnostic output.

The updated path checks the existing bounded per-program/link diagnostic categories first. It can skip redundant relation calculations when no new raw category or qualifying camera category is possible. Exact equal scene/candidate matrices cannot satisfy the required distinct foreground focal relationship. An unseen foreground-camera category still evaluates changed matrices, and relinking clears category history.

This changes diagnostic sampling cost only. It does not skip game draws, alter textures, particles, source admission, transforms, GL state validation, reset evidence, depth testing or the user's viewmodel parameters. Production builds contain no added test counter; the owned test macro instruments relation calls only in fixtures.

## Evidence

An owned shared-memory transport fixture compared the unmodified pre-change implementation against the candidate, three runs each. Every emitted record was hashed after normalizing wall-clock tick and PID; the comparison includes the full stream rather than only the surviving ring-buffer tail. It exercises late camera qualification, changing depth categories, source relink, missing flags, invalid matrices, signed zero, repeated draws and bounded identity-table overflow.

Both implementations processed **1,046,208 draws**, emitted **1,934 identical records**, and produced normalized stream digest `d8e1245709ca72a7`. During a separate stable-world section of 1,000,000 calls, relation computations changed from 1,000,000 to zero after initial category sampling. Total relation calls across the entire fixture changed from 1,011,894 to 986.

| Owned stable section | Three observed elapsed times |
|---|---|
| Before | 89.84 / 91.96 / 94.78 ms |
| Candidate | 19.32 / 18.57 / 22.23 ms |

This is a microbenchmark of the audit function including fixture overhead, **not a game frame-rate measurement**. The function is one part of total render cost; the timings must not be presented as an equivalent game FPS increase.

`program_audit_tests.c` preserves the old normalized stream as a regression expectation and is included in `scripts/Test-CriesSource.ps1`. The existing 146 observer, 40 catalog, 10,012 committed-snapshot checks and nine sanitized review-summary validations also pass with this change.

## Deployment status

The audit optimization was built into `viewmodel-runtime-v1-rc12-react-v5` and deployed with the approved V5 UI update. The canonical 22 reviewed source variants, existing viewmodel values and keymap were preserved. Original 368 OpenGL exports, owned GPU forwarding/pbuffer/reset checks and exact baseline GPU pixels passed for this native DLL. Ordinary startup connects the new controller/native renderer; no new game-frame gain or all-weapon acceptance is established by these checks.
