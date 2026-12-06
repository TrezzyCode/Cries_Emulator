# Render observer diagnostic overhead

## Bounded regular-draw census candidate — 2026-12-07

Implemented the next Cries-only diagnostic as an optional **`-DrawCensus`** build capability. The installed candidate `viewmodel-runtime-v1-census-01` retains the existing player, renderer base, keymap, viewmodel/crosshair preferences and 23-entry reviewed source catalog. The normal Cries launcher remains unchanged. Component identity and ordinary-user startup were verified, with native flags 7 and a valid profile. Texture capture, trim and census leases were all read back as zero after startup. The user subsequently confirmed normal F1, viewmodel, stickers, controls and picture in training; the foreground-qualified census result follows below.

### Accounting and limits

- Explicit fresh request only, 12.5-second controller window and at most 15 seconds accepted by the native core; old request files are ignored at startup. Census requests do not enable a transform or filtering rule.
- Counts only the existing regular `glDrawArrays` / `glDrawElements` producer path. It does not claim indirect/instanced/unsupported-call coverage. Uses the already observed executable identity, context/share-group/program/link generations, role, primitive mode and indexed distinction. Source hashes accompany counters, not raw game texture/shader contents.
- Bounded 128-entry table with at most eight probes per observation. Unattributed calls, capacity/probe overflow, nonpositive counts and saturated counters are explicit. Program relinks, context/share-group generations and differing shader sources cannot inherit the same attribution. Submitted counts mean vertices or indices, never exact triangles, visible pixels, overdraw or GPU time.
- No added GL getter, readback, synchronization call, file write, allocation or new rendering lock in the census hot path. Existing producer metadata serialization owns the aggregator. Compile-disabled builds omit the join; the enabled candidate first checks an inactive local lease before looking up role metadata.
- Coarse cumulative summaries are published at most once per second, plus completion/cancellation. Metadata uses an additional bounded kind-11 payload in the existing private audit stream, with separate capability and expiry. The paired reader validates lengths, identities, duplicate keys, times and counter conservation. An incomplete/clock-faulted latest session is not treated as a completed distribution.
- Controller request handling keeps texture-capture/trim windows separate from census windows. No new UI or automatic shooting/keymap action is involved. Statistics are not official performance measurements and do not choose deletion targets automatically.

### Validation

The new core passed 29 checks; actual native MMF transport passed 11; the managed reader/audit path passed 19, including decoding the native-produced bytes. Existing texture readback/transport checks passed 20 + 26. Observer regression passed 149 checks, mirror transaction regression passed 18, and the diagnostic-stream fixture retained full hash `d8e1245709ca72a7` over 1,934 records / 1,046,208 fixture draws. The final candidate preserved all 368 original OpenGL exports/ordinals and exact default real-GPU pixels; baseline/proxy/reset fixture checks passed 9 + 15 + 9. These are owned-process validations, not SO2 acceptance.

The owned seven-run transport microbenchmark measured median **6.775 ns/call disabled** and **16.881 ns/call active** for the diagnostic entry/aggregator. This excludes the game's GL work and complete producer cost, and is not an FPS gain or universal machine budget. It exists to distinguish this bounded diagnostic from the earlier getter-heavy binding-cache experiment.

`Analyze-CriesDrawCensus.py` selects a completed/cancelled latest session and groups its counters by source family, role, primitive mode and indexed status. It retains overflow/unattributed coverage and emits no filtering permission. Native handles and captured sources/images remain private. High frequency alone will not establish that a pass is expensive or dispensable.

### Live foreground-qualified shooting trial

An initial request counted 173,591 draws in 12.5 seconds, but the expected particle source family was absent. Its first corresponding diagnostic draw occurred approximately 16.5 seconds after that census expired. The initial result is therefore a static/non-overlapping baseline, not accepted shooting-effect evidence, despite the user having performed the requested actions.

The capture trigger was changed to wait for two seconds of game foreground ownership before publishing a fresh census request, and to record foreground coverage throughout. A Windows PowerShell unsigned-literal compatibility failure initially prevented that watcher from starting; it was corrected and a running wait state was verified before the valid capture. No repeated failed capture was represented as data.

The subsequent **12.5-second** window had **100% observed foreground coverage**, **185,894 regular draw calls**, **15 grouped source/mode/role/indexed records**, and zero unattributed, overflow, saturation, audit loss or native error. The shared particle vertex/fragment source family accounted for **51,796 calls (27.86%; approximately 4,144/s)**. The previously reviewed HUD-like source family accounted for 36,357 calls (19.56%); that is a reason to preserve its role, not to delete the largest counter. The user confirmed normal operation, viewmodel, stickers and picture; current preference/keymap/catalog hashes were preserved, and texture/trim/census leases returned to zero.

This establishes real particle-family frequency during the observed shooting window. It does not identify which individual texture generated each draw, measure GPU cost, establish exact unique game frames, or imply 27.86% FPS headroom. The shared shader covers flame/cloud/debris/glow content with different purposes. The next development target is a bounded diagnostic distinction between texture/resource instances within that family, with explicit generation/alias/state uncertainty; unknown state must not become filtering permission. No additional particle was suppressed or made permanently invisible in this trial.

## Cries-only texture Hook research resumed — 2026-12-07

The user explicitly ended the MuMu route. Preserve its completed comparison as historical evidence, but do not install a MuMu observer, port the viewmodel or spend further development on that backend. The active research target is the existing Cries OpenGL path. The stable-03 renderer, FOV, decal catalog, input and profile values remain unchanged; filtering remains default-off.

### Offline material findings

Revisited an existing private capture with **44 texture observations**, zero reported audit loss and zero native error. These observations reduce to **13 distinct sampled texture digests**, **14 material-state records** and **three vertex/fragment source families**. The extra state record is intentional: the same sampled texture appearing with a different blend state must not be merged into one filtering decision. Repeated captured observations are not draw-frequency samples.

One source family covers **11 material-state records**, visually including small glows/specks, cloud-like sprites, a flame sprite, outline-like imagery and fragment-like imagery. Other records include atlas-like content and HUD-like shapes. Visual resemblance alone does not establish exact gameplay use. None was added to the draw-suppression policy. In particular, flame/cloud/HUD-like entries remain protected or unreviewed; a fragment-like sprite is a candidate for purpose/cost investigation, not permission to remove it.

The shared particle fragment source has one lexical texture-call site and no lexical loops/discard. This is only a source-review hint, not a compiled instruction count or GPU-time estimate. It suggests that fragment-program rewriting may have little work to eliminate; actual cost could instead be draw submission, vertex work or screen-space blending/overdraw. Texture dimensions and sampled alpha occupancy cannot establish screen coverage or that cost.

`Analyze-CriesMaterialInventory.py` now produces a private, bounded inventory by source pair, sampled digest, dimensions, sampler and blend state. It validates diagnostic filenames, actors, sizes and shader hashes, distinguishes full-mip hashes from downsampled previews and always emits `filterPermitted=false`. Ten owned checks exercise deduplication, differing blend states, conservative output, lexical comment handling and invalid path/size/hash/actor boundaries. No captured shaders/images are published; no game or installed renderer is modified.

### Implementation target before another filtering trial

The experimental trim path still does multiple current-state queries immediately before a selected dispatch, plus six active-query checks. Framebuffer/resource proofs also have maintenance cost. Those safeguards are meaningful: replacing them with assumptions can affect decals, FOV or unrelated draws. The prior tiny-glow trial did not demonstrate a net frame-time gain, so simply expanding the fingerprint list is not the next accepted change.

The next component should be an **explicitly armed, bounded draw census**, using existing observed program/context/link identities before introducing texture lookups:

- Aggregate typed observed draw calls and submitted counts by source family/context/program/link generation. Distinguish unknown/unsupported calls and overflow; do not describe vertices/indices as exact triangles or visible pixels.
- Add no GL getters, texture readback, synchronization calls, per-draw file writes or hot-path allocation. Cache keys and capacity must be bounded; mutable/link-reused identities must not inherit old attribution. Caller serialization is required, with no new global rendering lock.
- Default disabled; explicit diagnostic expiry must be short, and emitting a summary must never grant filtering/FOV admission. Benchmark the observer's own overhead with authored fixtures before adding it to an installed candidate.
- Use that distribution to choose a small number of expensive-pass candidates for isolated visual attribution. Any GPU timing must be deferred/nonblocking and separated from official performance windows; draw counts alone are not savings.
- Only a reviewed purely decorative candidate proceeds to a short reversible filter trial. Preserve visibility-bearing effects, HUD, weapon/hand/decal passes and current input behavior; unknown resources render normally. Compare readback-free frame times before default enablement.

This research step delivered the offline inventory and concrete next diagnostic contract. The draw census is **not yet integrated**, and no new texture/particle filtering or FPS improvement is claimed.

## Installed MuMu Android12 versus current Cries: first live pilot — 2026-12-07

This supersedes the earlier “MuMu not installed” observation below. The user installed MuMuPlayer **6.8.20.0**; its official manager reports a running **Android 12.0** instance. The active shell/renderer libraries originate under `nx_device/12.0`, even though the installation also contains Android15 components. Only Android12 was tested. The user reports that SO2 rejects their Android15 attempt; that observation is not generalized to every installation/version.

### Actual configuration and collection

| Field | Official installed MuMu Android12 | Current Cries / BS4 |
|---|---|---|
| Client / engine | MuMuPlayer 6.8.20.0, Android 12 | BS4 4.220.0.4001, Android 7.1.1; stable-03 |
| Configured renderer | Vulkan (`renderer_mode=vk`) | Existing OpenGL proxy path |
| Configured dimensions | 1280 × 1024 | 1280 × 1024 |
| vCPUs / memory | 7 / 4 GiB | 7 / 4 GiB |
| Frame-rate ceiling | 480 | 1000 |
| SO2 version / actual primary ABI | 1.1.0, versionCode 203982, ARM64 | 1.1.0, versionCode 103982, ARM32 |
| Cries extensions during capture | None installed | Viewmodel enabled, left hand enabled, custom crosshair enabled; trim disabled |

The ABI was read from the installed package's `dumpsys package` metadata, not inferred from the guest OS bitness. Consequently the blanket claim that SO2 can only run as a 32-bit application is contradicted by this actual Android12 ARM64 installation. This is a configured-experience comparison, not an isolated renderer or identical-ABI experiment. In-game graphics/weapon/camera equivalence was requested but not independently verified frame by frame.

Windows refused ordinary-user ETW collection. A separate elevated collector ran the pinned PresentMon 2.6.0; neither emulator was elevated. No keyboard/mouse input tracking, game-file edits, resolution adjustments, feature toggles or MuMu injection were performed. The user confirmed training firing, reload and A/D movement in both runs. MuMu was normally shut down through its manager before launching Cries, so the two VM renderer processes were not active together.

For MuMu, both shell `MuMuNxDevice.exe` and actual renderer `MuMuVMMHeadless.exe` were recorded; analysis selects only the latter. For Cries it selects `HD-Player.exe`, never client/UI streams. Both observed renderer streams are **Other / Composed: Copy with GPU GDI**. A configured Vulkan translation backend does not imply a Vulkan-present stream: internal rendering and final host composition are different stages.

MuMu's 90-second capture had approximately 34 seconds in foreground before the user returned to chat. Cries' 45-second capture had 95.6% foreground coverage. The comparison uses **the first qualifying continuous foreground block**, excludes one second at each block edge and selects a fixed **30-second** window in each. It never selects the fastest segment, combines swapchains or removes a stall. Foreground ownership was sampled every 250 ms, so very short focus changes can escape observation; all interval endpoints must lie within the selected window.

### Results: host presentation, not verified unique game FPS

| Fixed foreground window | MuMu Android12 | Cries / BS4 |
|---|---:|---:|
| Mean host presentation rate | 203.60/s | 199.61/s |
| Host 1% low | 70.96/s | 76.87/s |
| Host 0.1% low, exploratory | 49.11/s | 32.08/s |
| P95 interval | 8.48 ms | 7.24 ms |
| P99 interval | 11.92 ms | 9.06 ms |
| Maximum interval | 24.99 ms | 43.77 ms |
| Intervals above 16.667 ms | 5 | 10 |
| Intervals above 33.333 ms | 0 | 1 |

Low rates are `1000 / mean(slowest ceil(N × fraction) intervals)`, not the reciprocal percentile. P95/P99 use nearest rank. The 0.1% tails contain only **seven MuMu and six Cries intervals**, too few for a robust ranking. The single longer Cries spike and additional >16.667 ms intervals explain why its P99/1% can look better while its extreme tail looks worse; these are different statistics, not an inconsistency. Host presents are not verified independent game frames, and no input-to-photon latency was measured.

In this pilot Cries' host 1% low is 8.33% higher and P99 23.99% lower, while MuMu's mean is slightly higher and its worst observed stutter is shorter. This does **not** establish statistical superiority, engine causality, all-map coverage or a reason to migrate immediately. Differences include actual game ABI, caps, feature load, sequential manual actions and unverified game graphics. Repeated longer matched runs and a minimal-feature baseline are still needed before selecting a new primary engine.

Both CSVs completed normally with stable renderer identities and no reported ETW error/loss; their content hashes and fixed QPC windows are recorded privately. MuMu's first collector failed to retain a .NET process handle, leaving its ExitCode unavailable and conservatively marking wrapper status failed. Its PresentMon start/stop log, final CSV hash, monotonic QPC coverage and foreground samples were independently verified before analysis; the original status was retained. The subsequent collector retained the handle and Cries exited with code zero. No background MuMu portion was used to fill the foreground window.

### Hook and aggressive implementation difficulty: installed-binary evidence

Read-only module observation found MuMu's `libRenderer.dll`, `libGLESv2.dll`, `libEGL.dll` and system Vulkan library in `MuMuVMMHeadless.exe`. Offline PE parsing found **14**, **1,754** and **113** named exports respectively. The three vendor libraries have valid NetEase signatures. GLES exports include draw, shader, program and uniform functions; EGL exposes `eglGetProcAddress` and swap functions. This identifies a plausible **pre-translation GLES/EGL boundary**, so jumping directly into Vulkan command-buffer mutation is not the only possible route. Loaded modules/exports do not prove that all SO2 draw calls traverse these exported entry points; pointer resolution and live call coverage remain unverified. Nothing was injected or replaced in MuMu.

| Work | Existing Cries / BS4 | Installed MuMu Android12 |
|---|---|---|
| Non-mutating host frame observation | Established per-PID present capture | Established actual-renderer present capture |
| First renderer Hook observer | Existing typed routes, catalog, lifetime checks | Medium/high: candidate GLES/EGL surface exists; confirm dispatch and context coverage first |
| FOV / hand / decals | Medium incremental work on established implementation | High: new shader/matrix conventions, app ABI variants and lifecycle; existing proxy is not drop-in |
| Selective decorative draw suppression | High; exact-resource experimental path exists, no proven speed gain | High: rebuild resource/share-group/alias/upload/framebuffer tracking and prove cosmetic purpose |
| State/query/diagnostic overhead reduction | Medium/high, owning source and tests available | High in vendor internals; feasible outer state tracking still requires complete write coverage |
| CPU/translator/VM scheduler changes | Very high in native engine; limited managed player changes are tractable | Very high: renderer/VM internals are native proprietary binaries; exposed settings are easier than rewriting internals |
| Lifecycle/settings adapter | Existing reflection/registry bridge | Official manager offers versioned instance/settings/app/ADB queries; promising automation boundary |

These are engineering estimates based on the inspected build, not measured implementation durations. A symbol count is not a compatibility contract. Export wrappers can miss function pointers returned by `eglGetProcAddress`, aliases, cross-context work and decoder-internal calls; guessing a uniform name or skipping unknown draws is not a complete adapter. Vulkan-level changes additionally require pipeline layouts, descriptors, render-pass compatibility, command-buffer ownership and synchronization reconstruction.

Recommended implementation sequence: **(1)** isolate Cries Hook overhead with a minimal-feature/pass-through comparison; **(2)** if pursuing MuMu, create a bounded observation-only GLES/EGL prototype and prove actual draw/state coverage; **(3)** qualify one viewmodel transaction on private training before porting hand/decals; **(4)** only then consider expensive cosmetic-pass simplification backed by net frame-time gains. Keep UI/crosshair/lifecycle abstractions separate from per-backend shader/resource identity. Do not remove safety checks or use shader-wide particle deletion to make a benchmark look faster.

## BS4 / official MuMu12 low-frame and extension audit — 2026-12-07

**Decision:** retain the working BS4-based release while qualifying official MuMu12 as a second backend candidate. No measured winner exists. This audit did not install MuMu, change resolution, edit game files, change Windows settings or enable an experimental filter. The user selected the official MuMu12 baseline rather than an unspecified community build.

### Evidence and version boundaries

- The installed local release is `viewmodel-runtime-v1-stable-03`, based on BS4 `4.220.0.4001`. Its actual desktop hash matched the current manifest. Serial submission/reset diagnostics are enabled; decorative trim is not enabled in the installed build. The scoped host sensor policy exists, but its FPS benefit remains unmeasured.
- No MuMu installation was found in the inspected install records, usual directories or running processes. Community movement and individual gameplay videos motivate testing; they do not establish same-hardware 1%/0.1% low results or population migration rates. The searched public material supplied no verified matched BS4 4.220 versus official MuMu12 SO2 frametime dataset.
- “MuMu12” identifies the Android 12 generation, not the current download button or an exact binary version. The official history documents Android 12, Vulkan and 240-frame support in the 3.x generation. Its 25% performance statement is a vendor claim without a matched SO2 low-frame dataset. The current history also includes later 480-frame and 6.x releases; those must not be substituted for MuMu12 benchmark results. [Official release history](https://www.mumuplayer.com/update/)
- Official MuMuPlayer 6.0 uses Android 15; its upgrade guidance explicitly lists ARM32 applications as unsupported. Retain an Android 12 instance when evaluating the current 32-bit game path, and record actual game ABI separately. This does not prove that SO2 universally requires a 32-bit app or BS4 N64. [Official Android upgrade guidance](https://www.mumuplayer.com/help/win/how-to-upgrade-mumuplayer.html)

### What the existing low-frame evidence actually measures

Raw historical CSVs were re-read per process/swapchain/runtime. Here, 1% low is **1000 / mean(slowest ceil(N × 0.01) frame intervals)**. P99 uses the nearest-rank frame-time percentile; its reciprocal is not the same metric. No outlier/stall removal was performed.

| Historical Cries workload | Mean host present rate | Host 1% low | P99 interval | Maximum interval |
|---|---:|---:|---:|---:|
| 2026-12-02 continuous shooting/movement, V3-28 | 163.44/s | 60.90/s | 12.84 ms | 35.80 ms |
| 2026-12-03 continuous shooting/movement, V3-29 | 158.21/s | 53.36/s | 14.70 ms | 33.97 ms |
| Current stable-03 / factory BS4 / official MuMu12 matched trial | Not captured | Not captured | Not captured | Not captured |

These are roughly twenty-second **Other/GDI host presentation** captures, not independently verified unique game frames, game simulation rates or input-to-photon latency. They used different maps and older component builds. They cannot establish a V29 regression, current stable performance, or a MuMu comparison. Each 0.1% tail contains only four intervals, too little for a trustworthy ranking. The earlier non-shooting V28 capture is excluded from the shooting workload table.

The validated eight-second OFF/ON/ON/OFF glow-filter phases had mean host intervals **6.150 / 6.995 / 6.243 / 5.955 ms**, and P99 **11.990 / 16.769 / 12.852 / 12.007 ms**. The ON windows do not demonstrate a gain. This short manual workload does not isolate causality, but it is sufficient to withhold default enablement. Successful interception and thousands of zero-count draws are not proof of faster frames.

Historical guest thread observations repeatedly place `UnityMain` near one guest CPU; reported values slightly over 100% reflect accounting/read skew. `UnityGfxDeviceW` and job workers were lower in those samples. This makes main-thread/translation work a candidate bottleneck, not a synchronized per-frame attribution. Total host CPU below 100% does not imply unused cores can accelerate a sequential game thread. The existing CPU records do not justify maximizing affinity/priority or blindly allocating every logical CPU.

### Architecture and portability

MuMu's developer-authored adaptation guide documents GLES-to-Vulkan and GLES-to-Direct3D translation, and explicitly distinguishes host Vulkan translation from a game using the Vulkan API. It also notes ARM-to-x86 translation costs, partial serialization of graphics work and loading-time shader compilation. These establish plausible optimization mechanisms, not proof that every MuMu12 build or SO2 workload will be faster. The guide describes current platform capabilities; confirm them on the exact Android 12 build before implementation. [MuMu technical guide hosted by TapTap](https://developer.taptap.cn/docs/pc-store/sim-intro/sim-tech-manual/)

| Layer | Existing BS4 route | Official MuMu12 candidate | Extension consequence |
|---|---|---|---|
| UI / instances / profiles | Current WPF + React host and guarded native adapters | Different lifecycle, instance controls and window tree | Reuse visual design/profile semantics; replace process/window/config adapters |
| Crosshair / calibration | Host vector overlay fitted to the game viewport | Conceptually independent of the graphics API | Requalify viewport, DPI, owner/foreground and input lifecycle |
| FOV / hand / decals | Pinned OpenGL programs and temporary VP/front-face transactions | Vulkan or D3D backend depending on mode | Existing `opengl32.dll` is not a drop-in port; shader/resource/command-buffer identification must be rebuilt |
| Cosmetic filtering | Default-off exact-resource experiment | New object lifetimes and render-pass model | Old shader/texture identifiers cannot be reused as permission to suppress draws |
| VM / ARM translator | Proprietary engine components | Proprietary engine components | No source-level guarantee of rewritable scheduling/JIT; changing app ABI requires an official compatible game package |

The official MuMu12 help page also documents Hyper-V/VBS conflicts. A fair comparison must record the same effective virtualization state; this audit changes none of those host settings. MuMu12 should not be assumed to eliminate the user's Android Studio virtualization switching requirement. [Official compatibility note](https://www.mumuplayer.com/help/win/disable-hyper-v-core-isolation.html)

### Concrete hot paths and proposed optimization flags

The names below are **proposed experiment identifiers**, not functioning launch arguments or newly installed controls. Their default is off until each meets its correctness and timing gate.

1. **`hook_minimal_observer` — highest-priority feasibility.** `producer-application.c.inc` invokes catalog/diagnostic observation before role selection, and `producer-prefix.c.inc` has a global submission scope plus metadata locks. Measure cost with a genuinely pass-through comparison build, then move diagnostic-only work behind explicit diagnostics and cache immutable link-generation data. Catalog hot updates, context histories, admission and restoration remain required. Do not simply remove the serialization lock: current transactions depend on it.
2. **`viewmodel_state_cache` — feasible research, substantial correctness work.** On a successful ordinary FOV draw, `draw_apply.c` reads four VP columns for backup, four after upload and four after restoration: **12 uniform reads plus eight column writes**, in addition to target/state checks. `application_state` also queries viewport, depth, framebuffer, color mask and optional scissor state. These are concrete overhead candidates, not proof of stalls. Any replacement must track every relevant write, relink, context/share-group generation, alias and callback path; unknown history falls back. Validate rifle/pistol/sniper/knife/decal/scope/animation coverage and mixed contexts before enabling. Deleting safety checks without equivalent proof is not an accepted optimization.
3. **`shader_cache_validated` — conditional.** First correlate cold-entry/new-effect stutters with compile/link or disk activity. Reuse existing vendor/driver caches where available. A new binary cache needs source + compile options + driver/device + binary-format keys, atomic writes, correct link handling and original compilation fallback. An outer OpenGL cache may not remove guest ARM translation or guest shader-translation cost. No generic registry “shader boost” is justified.
4. **`frame_pacing_profile` — feasible to test.** Compare supported target limits under a fixed workload, without changing resolution or feature settings. Choose sustained low-frame/latency behavior rather than the highest selectable number. The 1000 setting remains a requested ceiling, not a throughput guarantee. Synchronization semantics, queue backpressure and game work cannot be bypassed merely by raising it.
5. **`guest_cpu_memory_profile` — feasible, workload-dependent.** Compare supported 4/6-vCPU and memory profiles only after recording actual physical resources, paging and guest busy threads. Do not treat host utilization as a benchmark score or remove system initialization. The existing sensor-poller guard is a scoped reduction with no measured FPS claim.
6. **`cosmetic_trim_allowlist` — functional interception exists; performance gate failed.** Continue only after identifying a materially expensive decorative pass and measuring CPU/GPU costs without readback. Preserve HUD, visibility-bearing effects, decals and all resource-lifetime guards. The same shader was observed across multiple unrelated textures; blanket shader deletion is not selective optimization. Ordinary texture substitution can save little vertex/draw submission work compared with eliminating a genuinely unnecessary pass.
7. **`mumu_vulkan_backend` — promising comparative candidate, not a BS4 flag.** Qualify official MuMu12 Vulkan and its supported compatibility backend on the same machine. Lower host graphics overhead cannot repair a CPU-limited game thread by itself. A Vulkan adapter needs its own API objects, pipeline/shader and synchronization model; forcing a new DLL name does not convert the BS4 engine.

The existing independent COPY_WRITE binding-cache experiment must not be silently promoted into any of these flags. Its source README records that correctness fixtures passed but the performance gate failed and no fully covered host adapter was installed. Repeating state queries to validate every eliminated binding can consume more than the binding saved. [Existing cache experiment](../src/Cries.RenderCache/README.md)

No achievable flag can promise “all CPUs fully utilized”, perfect all-scene lows or 1000 unique SO2 frames/s. The practical goal is measured reduction in high-percentile frame time with preserved input/render correctness, supported by a backend adapter rather than engine-specific behavior leaking through every UI feature.

### Matched test and migration gates

1. Pin exact official engine/installer version and hashes, guest Android version, game version and actual ABI, GPU/driver, physical CPU/resources, virtualization state, dimensions/DPI/graphics and refresh/cap settings. Test original vendor configurations before attaching Cries experiments. The user-selected resolution is fixed throughout; it is not the optimization variable.
2. Capture **factory BS4**, **current Cries** and **official MuMu12** separately. For MuMu, use Vulkan and a documented supported compatibility backend as distinct arms. FOV, crosshair, overlays, recording, frame interpolation and diagnostic readback must either be disabled equally or reported as separate feature-parity runs. Do not assume a disabled settings toggle makes the current proxy identical to an absent proxy.
3. Use repeatable training workloads: idle, continuous firing/reload plus A/D movement, and a private repeatable multi-player/effect encounter. Public random maps are validation, not a matched causal benchmark. Keep weapon/skin/HUD and user camera/input sequence comparable. Warm each engine through the same content before at least five 90–120-second runs per workload, counterbalancing engine order. Record cold-start/first-use stutter separately rather than trimming stalls from a warm trial.
4. Report mean, defined 1%/0.1% low, P95/P99/max frame time, stutters above fixed thresholds, CPU hot threads, GPU/VRAM/page faults and errors. First identify the actual rendering PID and per-stream PresentMon coverage; a Vulkan and a GDI stream are not automatically comparable measures of unique game frames. Check loss, capture overhead and repeated content, and separate host presents from guest/game cadence. [Pinned PresentMon documentation](https://github.com/GameTechDev/PresentMon/blob/v2.6.0/README-ConsoleApplication.md)
5. Suggested **decision gate**, not a prediction: consider a new primary backend when its median run-level 1% low is at least 15% better and P99 at least 10% lower across two heavy workloads, with differences exceeding run variation, no material 0.1%/input/visual regression and a stable feature-parity soak. Publish per-run ranges; these five runs do not establish universal hardware coverage. If the backend wins performance but cannot yet support FOV/hand/decals reliably, retain BS4 as the feature-complete backend while offering a separate engine candidate.

Next implementation priority: instrument/measure the current Hook's own cost, then qualify official MuMu12 with matched data. Preserve the working BS4 release; do not spend another cycle enabling a known unproven tiny-glow filter or rebuilding the whole frontend before an engine decision.

## FixCrushes static review — 2026-12-06

The supplied executable was never run. Offline reconstruction of its NativeAOT data recovered the application main flow: seven modes select version strings, write BlueStacks `ClientVersion` and `Version`, and attempt a `VERSION=` regular-expression replacement in `SOFTWARE\BlueStacks_bgp64\Guests\Android` under the literal name **`BootParameders`**. The current Cries instance is `Android_1`, whose actual field is `BootParameters`; its true engine/client version remains `4.220.0.4001`.

This recovered flow changes version identifiers. It does not provide evidence of engine replacement, graphics tuning, memory repair or crash recovery. Version-dependent compatibility behavior is possible, but no stability or FPS benefit has been demonstrated for Cries. Its version writes would conflict with existing installation/diagnostic guards, so these changes were **not adopted**.

The offline decoder used the fixed .NET Runtime v8.0.12 [data instruction format](https://github.com/dotnet/runtime/blob/v8.0.12/src/coreclr/tools/Common/Internal/Runtime/DehydratedData.cs) and [rehydration semantics](https://github.com/dotnet/runtime/blob/v8.0.12/src/coreclr/nativeaot/Common/src/Internal/Runtime/CompilerHelpers/StartupCodeHelpers.cs). It reconstructed 374,408 bytes, exactly the virtual hydrated-section capacity, and recovered 1,289 complete string objects. Hex-pair/XOR-0x42 decoding and character reversal were verified in the application helpers before tracing the write arguments. Raw binaries, extracted data and disassembly remain private local research artifacts; they are not shipped with Cries.

## RC25 live acceptance and first readback-free timing comparison

RC25 is installed and its actual controller/native proxy identities matched the release. In the first firing/reload/movement trial, one `glTexSubImage2D` upload to a distinct same-group texture retained the token. The trial recorded 3,120 selected zero-count draws, 2,621 unrelated copies, 10,484 unrelated parameter updates and 167,578 independent framebuffer writes. No copy/parameter/upload/framebuffer write revoked during the active window.

The final `glInvalidateFramebuffer` record occurred exactly 12,500 ms after the first preview record, so it was not treated as evidence of another storage bug. A separate confirmation recorded the **actual published expiry**: capture and trim both ended at tick `39107359`. The token remained valid in every periodic sample after capture, with the last valid sample 500 ms before expiry and **no earlier invalidation**. Its final revocation was exactly at the recorded expiry and carried attachment reason 8 (`EXPIRED`). The user confirmed normal F1, viewmodel, stickers and picture in both rounds; both leases returned to zero. This verifies bounded continuity in these training windows, not a permanent all-scene filtering policy.

The subsequent diagnostic used OFF / ON / ON / OFF windows of eight seconds each, within the same native process. Texture capture was explicitly set to zero before each measured ON window with a one-second washout; OFF windows required both leases zero. Both states ran the same metadata observation loop. Current-process identity, foreground ownership, unchanged configuration/profile/keymap/catalog, native qualification and the active trim expiry were checked. ON windows retained a fresh token throughout and recorded 3,280 and 5,352 additional selected zero-count draws. The user confirmed the same training workload and normal controls/picture.

| Window | Mean host interval (ms) | P95 (ms) | Host present events |
|---|---:|---:|---:|
| OFF-1 | 6.150 | 9.366 | 1,303 |
| ON-1 | 6.995 | 10.637 | 1,147 |
| ON-2 | 6.243 | 9.282 | 1,296 |
| OFF-2 | 5.955 | 8.981 | 1,344 |

**This comparison did not establish an improvement.** Mean intervals were 13.73% and 4.83% longer in the corresponding ON windows; P95 was also longer. This is one short manual-workload comparison, not proof of the sole cause, a universal regression, or the equivalent change in unique game FPS. It does not justify enabling the filter by default. The selected glow's potential GPU saving and the host hook's verification cost need separate review; larger draw counts alone are not a performance result. Filtering is now off and the working FOV/input/decal runtime remains unchanged.

The source-available diagnostic entry now starts its hash-pinned phase controller itself after Windows ETW authorization. An earlier collector-only attempt captured frames but its separate phase watcher timed out before the user's click; that file was **not** used as an optimization comparison. The integrated entry completed all four phases. Neither entry installs a renderer, restarts/elevates the emulator, changes Windows policy, edits game files, adjusts resolution/resources or tracks keyboard/mouse input. Its output remains private under `inspect/performance/trim-ab-*`.

`Analyze-CriesTrimAB.py` uses absolute QPC timestamps, separates process/swap-chain/runtime streams, excludes intervals crossing a phase boundary, and retains all in-window stalls and duplicate timestamps. It accepts the pinned tool's actual classic `Runtime` / `QPCTime` schema as well as the reviewed `PresentRuntime` / `TimeInQPC` form; it refuses relative-clock schemas, mismatched actors/clocks, short coverage, readback, lost qualification, expired/overlapping windows and unstable settings. Eight owned tests cover known differences, stalls/duplicates, separate streams and invalid capture boundaries. The CSV names/timestamp choices follow the [PresentMon 2.6.0 CSV implementation](https://github.com/GameTechDev/PresentMon/blob/v2.6.0/PresentMon/CsvOutput.cpp). These GDI/Other host-present intervals are not independently verified unique SO2 frames.

The native audit reported no loss/error, PresentMon logged no dropped-event warning, apply/restore counts stayed balanced, user settings were preserved and both experimental leases were verified zero afterward. The next performance review should reduce avoidable hook queries and qualify more expensive decorative work, while keeping the current conservative storage/context safeguards and default-off experiment.

## RC25 candidate: destination-qualified 2D subimage uploads

The installed RC24 training trial retained its selected-image token for **4,687 ms** before `glTexSubImage2D` revoked it. It recorded **1,386 selected zero-count dispatches**, 932 unrelated copies, 3,728 unrelated parameter updates and 64,916 independent framebuffer-write checks. Attachment inspection used 2,799 queries and 62,117 cache hits, with no framebuffer-write revocations. This verifies continuing interception across the observed routing/offscreen/copy/parameter sequence, not completion of the 12.5-second window. The user confirmed normal F1, operation, viewmodel, stickers and picture; audit loss/native errors were zero, apply/restore counts remained balanced, both leases expired to zero and current profile/keymap/catalog files were preserved. Capture/readback overhead and this draw count are **not an FPS measurement**.

RC25 gives only the exact compiler-typed `glTexSubImage2D` wrapper a destination-aware path. The existing read-only getter inspects the actual active unit's nonzero 2D texture binding in a verified serialized GL4.5+ context. An upload to a distinct object in the selected token's share group can retain it; selected-object uploads, unknown/foreign context or destination, unsupported targets, missing typed target evidence, expired leases and unsafe storage aliases retain revocation. Compressed, direct-state-access and other unreviewed upload families remain conservative. This does not skip or rewrite any upload, read client pixels or map PBO memory; all nine original arguments, including a client pointer or PBO offset, are forwarded unchanged.

The new 264-byte trim payload appends separate upload check/unrelated/revocation/group/destination counters while preserving every older prefix. The paired reader accepts complete 64/104/144/176/224/264-byte forms and rejects partial records. No additional binding getter runs when the explicit capture/preview leases are inactive. The single reviewed experimental glow fingerprint, default-off policy, FOV admission, input recovery and 23-entry decal catalog are unchanged.

Validation passed **325 policy checks, 19 query-boundary cases, 6,036 owned real-GPU checks, 22 typed ABI checks and 26 managed transport cases**, together with the full source/input/settings/session suite, original 368 exports/ordinals and exact default-GPU pixels. The GPU fixture executes 1,000 unrelated client uploads while selected zero-count draws remain eligible, verifies actual uploaded bytes, unchanged selected-image/scene bytes and retained active/sampled bindings, then checks a real PBO-offset upload and selected-object revocation. Uploads through an existing texture-view alias still change the parent's storage while the alias guard has already revoked. Pending GL errors and Win32 last error are retained. The ABI callback uses a deliberately non-readable pointer to check it is forwarded without dereferencing.

The private commandless RC25 composite passed the 31-target Windows PowerShell preflight and was subsequently installed; its actual controller/native images were verified. The live confirmation and unsuccessful timing comparison are recorded above. No general particle-removal or FPS gain is claimed, and no permanently enabled filter was introduced.

## RC24 candidate: retain image identity across routing-only framebuffer binds

The installed RC23 trial verified its attachment distinction: **54 independent writes** were retained using two inspections and 52 cache hits, with no unknown/selected-attachment revocation. Four selected point draws were dispatched with count zero before the token was invalidated at `glBindFramebufferEXT`. One unrelated copy and four parameter updates also retained it. Audit loss/native errors were zero, FOV application/restoration remained balanced, both leases returned to zero, and the user confirmed normal F1, movement/firing, viewmodel, stickers and picture. Profile, keymap and the 23-entry reviewed catalog remained exact. This establishes that the observed offscreen target is independent in this window; it does not establish sustained game filtering or any FPS increase.

RC24 distinguishes the existing compiler-typed core/EXT framebuffer **binds** from image mutations. They change routing, not texture storage. A bind clears every cached attachment proof before the original call executes, including READ-only, invalid and redundant binds, while retaining the captured image identity. The next write must inspect the actual DRAW binding and attachments again, compare it with observed state, and pass the existing context/generation/token/alias guards. A failed bind cannot reuse a prior proof or turn an attempted binding into proof of the actual target. Unreviewed binding aliases, attachment changes, deletion/reuse and texture/storage mutation retain revocation; original bind arguments/calls and the FOV observer's existing events are unchanged.

Validation passed **307 policy/cache checks, 19 query-boundary cases and 5,020 real-GPU checks**, plus the full source/input/settings/session suite. The owned GPU scene switches 100 times between default and unrelated offscreen targets, reinspects each after the cache reset, retains 100 selected zero-count draws and executes the original offscreen draws. The selected image stays byte-exact. A subsequent bind to a pre-existing framebuffer containing the selected texture revokes. READ/DRAW separation and a failed target-enum bind preserve actual routing and the application's pending GL error. These fixtures do not constitute SO2 or frame-rate acceptance.

The private RC24 commandless composite passed the 31-target Windows PowerShell preflight and the original 368-export/ordinal/default-GPU transparency checks, then was installed with actual controller/native proxy identities verified. It includes the same current 23-entry catalog, rotated-log F1 fix, guarded sensor player and approved UI. Its live trial is recorded in the RC25 section above. The filtering experiment remains default-off, single-material and bounded; no broader particle-shader rule, resolution change or game-file modification was added.

## RC23 candidate: attachment-qualified offscreen writes

RC22's last firing/movement trial stopped at a known offscreen draw target in the captured texture's share group. RC23 inspects what that target actually attaches instead of treating its numeric framebuffer name as storage ownership. In a verified, serialized GL4.5+ context, read-only queries check framebuffer completeness and every color, depth and stencil attachment. A selected texture attachment revokes; unknown types/names, incomplete targets, debug output, missing capabilities/context and reentry also revoke. Only a confirmed independent target can retain the token. Original draw/clear/blit calls still execute unchanged.

The bounded cache is keyed by current context handle **and creation generation**, share group, token epoch/capture/subject and framebuffer name. Framebuffer containers are [context-local even when textures are shared](https://wikis.khronos.org/opengl/OpenGL_Object). Cache entries never carry across context reuse or a different captured token. Attachment changes, framebuffer deletion/reuse, texture mutations and binding changes continue revoking before reuse; storage aliases remain sticky unsafe. A full cache refuses instead of growing or repeatedly querying. `glBegin` and display-list compilation now disable this experiment before getters could run inside those unsupported modes. Program-zero offscreen contexts have a separate lifetime-bound metadata query; this does not grant a linked executable, FOV/reset state or shader acceptance.

The 224-byte trim diagnostic preserves all earlier prefixes and reports attachment inspections/cache hits, retained independent writes, selected/unknown revocations and the last attachment count/reason. Complete legacy 64/104/144/176-byte records remain readable; partial records are rejected. Outside fresh explicit capture/preview leases, no attachment inspection occurs. Filtering stays default-off and still selects only the previously qualified single small-glow fingerprint; this is not a general particle, smoke, flash or map-texture filter.

Validation passed 300 policy/cache/reuse checks, 19 raw-query boundary cases, **4,611 owned real-GPU checks**, 149 observer checks and 23 managed diagnostic cases, along with the existing source/input/settings/session suite. Real-GPU cases verified one inspection followed by 1,000 cached offscreen proofs; the original unrelated draws really changed their output while the selected texture remained byte-exact. Selected last-color/depth/stencil attachments refused, shared contexts did not inherit another context's FBO proof, and pre-existing GL errors, Win32 last error, program and bindings were retained. The original 368 exports/ordinals and default GPU pixels also remained exact. These owned cases do not establish sustained filtering or an FPS gain in SO2.

The private commandless composite passed Windows PowerShell's 31-target preflight and was subsequently installed with the controller/native image hashes verified. Its catalog is the current **23 reviewed entries**, including the repaired pistol decal, and its desktop includes the rotated-log F1 fix. The installer checks the exact current/package catalog hash, scope and supported capacity rather than an obsolete hardcoded 22-entry count. Existing profile/keymap/catalog files are protected and backed up during deployment. The live trial is reported in the RC24 section above. No FPS increase is claimed.

## RC22 follow-up: restore input and decal coverage before interpreting filtering

The first installed RC22 trial could not exercise filtering: the user reported unavailable F1 and detached pistol decals, and its trim record learned no token and skipped zero draws. Both experimental leases were explicitly cleared. No performance conclusion can be drawn from that window.

The actual native log showed the SO2 package loaded, followed roughly nineteen seconds later by the legacy home package. The desktop's bounded reader inspected only `Player.log`, while the conflicting event was in `Player.log.1`. A single native-only refresh restored F1 in the user's check without changing the keymap. The permanent desktop correction reads at most 64 KiB from each of the current and immediately rotated files, preserving logger order and current native PID/instance/process-birth checks. Missing or unreadable files cannot discard the other valid tail; a newer game event wins over older rotated home evidence. Existing shooting-active/editor/background guards and bounded observations remain, with no resident polling. Nineteen log cases and the full input/settings/session/source suite passed.

Pistol inspection found an additional exact lit decal source pair with the same qualified foreground camera relationship, depth test/LEQUAL and depth writes disabled. Catalog revision `pistol-lit-sticker-v23-01` appended one reviewed depth-masked pair while preserving the existing 22 entries and user settings. It hot-loaded without replacing a runtime binary. The user confirmed all four stickers followed the pistol, then confirmed F1 and decals again after an ordinary restart with the desktop repair. The native renderer/player and launcher bytes were retained; the public catalog includes the sanitized review, not captured shader/image bytes.

With that baseline restored, a subsequent user-confirmed rifle firing/reload/movement trial learned the point token and skipped two draws. One unrelated copy and four parameter updates retained it. The new framebuffer evidence recorded **55 write checks, then one revocation on a known nonzero draw framebuffer (1) in the same share group**. Thus this remaining stop is an observed offscreen-target write, not a missing initial-default binding. It does not establish whether the offscreen target actually attaches the selected texture. The next step is attachment/storage ownership validation with alias, context and object-reuse guards; suppressing that revocation indiscriminately would remove needed evidence.

Both experimental leases are zero. F1, viewmodel and picture remained normal in the final user check. Sustained game filtering and FPS gain remain unverified; counts from different trials are not a frame-rate comparison.

## Observed-default framebuffer candidate: RC22

The RC21 training trial did **not** meet the sustained-filtering target. The user confirmed normal firing/movement, F1, viewmodel and picture. One unrelated copy and four unrelated parameter updates retained the token, but it was revoked at `glDrawArrays` after two zero-count dispatches. The old event recorded only the function name, so it does not distinguish an unknown framebuffer from an actual offscreen target. Audit loss/native errors were zero; both explicit leases expired to zero and user values were preserved.

Source review found a separately reproducible error in `CvObserverFramebuffer`: it required an explicit framebuffer-state event even for an observed freshly created context. Such a context's draw binding starts at zero, as specified in [OpenGL's framebuffer binding state table](https://registry.khronos.org/OpenGL/specs/gl/glspec46.core.pdf#page=627). Creation already initializes the stored binding to zero. RC22 lets this diagnostic query report that initial value, while still rejecting missing/deleted/lost contexts. It does not set the general known-state bit or relax FOV/reset admission. Explicit bindings and offscreen/unknown-write revocation remain conservative.

The owned GPU fixture now joins that observer query to its continuing draw sequence without first issuing a redundant bind. With the old observer source, it fails at the initial-default comparison; with RC22, it agrees with the actual GL binding and retains 1,000 selected zero-count dispatches across 4,000 unrelated parameter updates with exact scene/selected-image pixels. Context reuse/sharing/deletion/loss and independent FOV-state flags are also checked. This proves the specific observer correction, **not** that it caused the live RC21 revocation.

Framebuffer-write diagnostics now preserve the last known/unknown draw target, share group and revocation counts. Their 176-byte form keeps all prior prefixes; the paired reader accepts complete 64/104/144/176-byte forms and refuses partial records. This adds no GL getter or readback. The candidate passed 148 observer, 214 trim policy, 3,583 owned GPU and 20 diagnostic transport checks, the full input/settings/session/source suite and 368-export/default-GPU/protected-file checks. Its private 31-target composite preflight passed; RC21 is still installed pending a separate update. Real sustained suppression and FPS improvement remain unverified.

## Sustained filtering across unrelated parameter updates: RC21 candidate

RC21 addresses the observed RC20 stop at `glTexParameteriv` as a family: `glTexParameterf`, `glTexParameterfv`, `glTexParameteri` and `glTexParameteriv`. Their compiler-typed wrappers preserve original scalars/pointers and forward the target to the same active-unit binding guard used for qualified copies. The binding follows the [OpenGL texture-object/current-unit rules](https://registry.khronos.org/OpenGL/specs/gl/glspec30.pdf#page=235). Confirmed updates to a distinct nonzero 2D texture in the verified share group preserve the selected token; changes to the selected texture, unknown/foreign context or destination, unsupported targets and storage-alias paths retain revocation. Other texture-state/API families are still conservative.

The filter still calls the original setters unchanged. It does not freeze texture parameters, remove game files or silently turn off depth, smoke, flash effects or whole shared particle shaders. Selected-object parameter changes revoke even when RGBA storage bytes stay equal: a swizzle or sampling-level change can alter what the same bytes display. Parameter diagnostics have a separate destination/group/counter block. The new 144-byte trim payload preserves the prior prefix, with the paired reader accepting complete 64/104/144-byte forms and rejecting partial records. The active leases, source/hash candidate, native input recovery, FOV settings and default-off behavior are retained.

Owned GPU validation exercised **1,000 consecutive qualifying zero-count draw dispatches across 4,000 intervening parameter updates** on another active unit. Original setters changed that other texture's real queried state; selected image bytes, complete scene pixels, active unit and sampled binding remained exact. A subsequent selected-object swizzle changed state without changing image bytes and correctly revoked the token. This continuous owned sequence is more relevant to stability than a one-draw fixture, but it does **not** establish continuous filtering inside SO2 or a frame-rate improvement.

The candidate passed 207 policy checks, 3,580 GPU checks, 21 ABI checks, 17 diagnostic transport checks, the existing full source/input/settings/session suite and 368-export/default-GPU/protected-file checks. Its private commandless composite passed the 31-target Windows PowerShell preflight. RC20 remains installed until that separate update completes. The real acceptance target is repeated firing/movement with continued suppression of the selected effect while gameplay picture, F1 and viewmodel remain normal; a sustained result must precede a same-scene frame-time comparison.

## Destination-aware 2D copy candidate, 2026-12-06

RC20 targets the actual RC19 revocation at `glCopyTexSubImage2D`. Its compiler-typed wrapper preserves all eight original arguments and forwards only the target enum to the resource guard. For a known healthy GL4.5+ context under the existing serialized submission scope, a getter reads the **current active unit's** `GL_TEXTURE_BINDING_2D`. It does not assume the copy uses the sampled material's unit zero and does not switch active units, bindings, errors or game state.

Only a nonzero, distinct destination in the captured token's verified share group can preserve the token. Writes to the selected object, missing/foreign group or context/program evidence, unsupported targets and expired diagnostic/preview leases revoke it. Deletion/reuse, other texture mutations, framebuffer bindings and offscreen writes retain their existing global revocation. Texture-view and pbuffer-image sharing paths are sticky unsafe even if encountered before capture; existing external-memory, image-write, compute, bindless and unknown-symbol guards remain. Different numeric texture names alone are not proof of independent storage.

Bounded diagnostic counters record checked copies, proven unrelated copies, revocations and the last observed destination/group. The native trim payload now has a 104-byte form, retaining its original 64-byte prefix. The paired controller validates the complete payload and still accepts the legacy 64-byte form. There is no extra per-copy file I/O or readback and no new GL getter after both explicit leases expire.

The candidate passed **165 policy checks, 3,575 owned GPU checks, 17 ABI checks and 14 managed diagnostic transport checks**, plus the full source/input/settings/session suite and the original 368-export/default-GPU transparency checks. The GPU fixture copies on active unit three while sampling unit zero, verifies the original copy updates its destination and leaves the selected image unchanged, verifies selected-image copies revoke, and demonstrates that copying through a separate texture-view name really changes the parent's storage while the unsafe guard has already revoked. Pre-existing GL errors and Win32 last error remain intact.

RC20 copy-01 was subsequently installed; its manifest, controller image and loaded proxy matched the candidate. In a user-confirmed training firing/reload/movement trial, one verified copy to a distinct texture in the same share group retained the token (`copyChecks=1`, `unrelatedCopies=1`, `copyRevocations=0`). Two target draws were dispatched with count zero before the next global revocation at `glTexParameteriv`. Audit loss/native errors were zero, FOV apply/restore counts remained balanced, both experimental deadlines returned to zero, and the user confirmed normal F1, viewmodel and picture. Current profile, keymap and reviewed catalog hashes were preserved.

This establishes the destination-aware copy path in the observed session, not sustained filtering, a comparison against RC19's twelve draws or any frame-rate improvement. The single exact small-glow candidate and short manual preview remain unchanged; no smoke, flame or shared particle-shader suppression was added. Next work should review the family of texture-state setters and distinguish selected-object changes from unrelated-object changes using the same lifetime/alias/context guards, instead of disabling invalidation wholesale.

## Target-aware framebuffer invalidation candidate, 2026-12-06

RC19 refines the actual RC18 fallback at `glInvalidateFramebuffer`. The compiler-typed wrappers for that function and `glInvalidateSubFramebuffer` now pass their target enum to the optional resource guard. Inside the existing serial submission scope, outside the metadata lock, a read-only getter checks the actual READ or DRAW framebuffer binding in an already validated GL4.5+ context. `GL_FRAMEBUFFER` selects DRAW, as specified by [Khronos](https://wikis.khronos.org/opengl/GLAPI/glInvalidateFramebuffer).

Only confirmed default-framebuffer invalidation preserves the captured token. Nonzero or unknown targets, missing context/program evidence, debug output, reentry and unhealthy observation revoke it. A READ target never inherits the DRAW binding. Unknown/named invalidation paths retain conservative revocation. The classifier also now catches named framebuffer clears before its generic `glClear*` branch, and catches subregion invalidation explicitly. The raw getter leaves bindings, GL errors and Win32 last error unchanged. Outside the two explicit diagnostic/preview leases, it performs no framebuffer getter and revokes any remaining token.

This is deliberately narrower than complete texture ownership tracking. Texture changes, framebuffer binds and offscreen writes still revoke globally; selected versus unrelated non-default attachments are not yet distinguished. There is no broadened source/hash admission, automatic particle removal or persistent enabled policy. Current F1 recovery, launcher handoff, FOV controls, user values, sensor policy and resolution are retained.

The candidate passed 120 policy/reuse/revocation checks, 3,558 owned real-GPU checks and 16 typed ABI checks. The GPU cases exercise distinct READ/DRAW bindings, default full/subregion invalidation, selected-texture FBO invalidation, preserved pre-existing errors and unchanged non-target pixels. The source suite retains the existing input and viewmodel checks. These tests do not establish sustained in-game interception or FPS gain; a fresh controlled training capture/preview is required after installation.

RC19 target-03 was subsequently installed and its loaded proxy hash matched the built candidate. The user confirmed F1 and viewmodel operation during two training firing/movement trials. The first window captured three textures and never learned the exact glow token, so it suppressed no draws. A second, delayed window facing the open training area captured the selected hash with the required additive blend and suppressed **12 draws**, then revoked on `glCopyTexSubImage2D`. Audit loss/native errors remained zero. Both capture and trim deadlines returned to zero, and current FOV/keymap values were retained.

This is evidence of a bounded host interception path, not an FPS comparison with RC18's six draws: scene, input timing and capture timing differed. The next resource-lifetime question is whether a copy actually writes the selected texture or an unrelated object. Object-number comparison alone is insufficient without accounting for storage aliases, context/share group and object reuse; unknown copies must continue revoking. No persistent filtering mode was enabled.

## Temporary single-material draw preview, 2026-12-06

The optional RC18 experiment uses the existing hook to dispatch an eligible decorative draw with count zero. It is enabled only in an explicit `-DecorativeTrimPreview` build, for a fresh local request lasting 12.5 seconds. Ordinary builds omit the interception and mutation-tracking path. This is a visual classification experiment, not a persistent particle-reduction preset or measured FPS optimization.

The first candidate is one exact 32×32 additive glow texture, qualified by compiled vertex/fragment hashes, full level-zero RGBA hash, dimensions/format, observed context/program/link identity and a currently captured texture object. It does not select a whole particle shader. The initial live capture found ten textures, including flame, cloud-like images, light points, a map atlas and HUD icons; seven of them shared one source pair. Shader-only removal would therefore be indiscriminate.

Any texture mutation, framebuffer binding change or offscreen framebuffer write revokes the token; a fresh explicit readback is required to learn again. Unsupported image/compute/feedback/conditional/bindless/external-sharing paths disable this preview state. This deliberately coarse resource epoch can revoke on unrelated updates and therefore cannot yet provide consistent across-scene filtering. It is independent of the FOV observer's acceptance state.

Immediately before zero-count dispatch, the original program/sampler/texture binding, default framebuffer, additive blending, depth test/no depth writes and RGB writes are checked. Active queries/feedback, stencil writes, debug callback/reentry, unhealthy history or expired controller/preview leases retain the original draw. The original dispatch function still runs; native GL bindings, uniforms and depth/stencil state are not rewritten. Request expiry restores normal counts. No game-file replacement or resolution change is involved.

Ninety-three owned policy/reuse/revocation checks and 3,540 real GPU checks passed. In the owned GPU scene, only the selected sprite changed; all other-texture/HUD/world pixels were exact, with active-query/stencil-write/depth/blend rejection verified. Source checks and 368-export/default-GPU transparency checks passed. These results do not establish real-game cosmetic purpose, sustained frame-time benefit or complete resource tracking. The source contains only fingerprints and authored fixtures, never raw game texture captures.

The live training preview recorded **six zero-count dispatches**, then revoked on `glInvalidateFramebuffer`. This verifies that the selected host draw path can be intercepted, while also demonstrating the coarse epoch's limitation. Both inspection/preview leases are now zero. The subsequent native-input and launcher-handoff fixes restored F1 and viewmodel operation in the user's follow-up test. Next work should distinguish writes to the selected texture from unrelated framebuffer invalidation before measuring sustained firing/movement frame times; do not enable blanket particle-shader suppression.

## Selective render trimming: material discovery, 2026-12-06

RC17 adds an explicitly requested, bounded **read-only** texture inspection path. It was installed and captured ten actual training-scene textures during the user's continuous firing/movement. Existing source/camera diagnostics contained 66 distinct source pairs in an earlier inspected session, mixing UI, world, weapon, shadow and transparent materials. Capture itself does not suppress draws or claim a frame-rate improvement; an alpha-texture shader alone is not evidence that a pass is redundant.

Only a fresh local capture request enables inspection for 12.5 seconds. Stale requests are ignored on startup; native expiry must be within 15 seconds. Default expiry zero performs no added texture getter/readback. Inspection selects unknown-role, depth-tested, non-depth-writing main-framebuffer draws with an actual scalar `sampler2D _MainTex`; current reviewed viewmodel materials and ordinary HUD depth modes are excluded from this sampling path.

The existing serialized submission scope and known GL4.5+ context are required. Queries use indexed texture bindings and direct texture access, preserving active texture/bindings. Pixel-pack buffers, nondefault packing, unsupported/integer/depth formats, excessive dimensions and unavailable mip levels refuse. Each read is at most 1 MiB, with at most 48 attempts per capture and a 50 ms interval between reads. GPU readback can stall during this explicit diagnostic window; it is not a performance benchmark. Native debug callbacks or reentry invalidate capture.

The diagnostic stores a sampled mip hash, dimensions, blend factors, source identities and a small RGBA preview in the private inspection directory. A sampled hash or numeric texture ID is **not** persistent resource identity or permission to skip a draw. Reviewed purpose, creation/upload/reuse tracking and evidence that the texture is not shared with gameplay information are still required before a filtering rule can be enabled. Unknown resources continue rendering normally.

Twenty owned readback-boundary checks, eight managed transport/expiry checks and seventeen real GPU checks passed. Existing source tests, native texture-lease/wire checks, original diagnostic stream and 368-export/GPU transparency checks passed. Candidate installation and real-game texture review are separate from these fixture results. `Inspect-CriesRenderTextures.py` creates a private review board; it never generates an enabled filter policy or copies raw game textures into public source.

The read-only query choices follow the [OpenGL specification's indexed binding queries](https://registry.khronos.org/OpenGL/specs/gl/glspec46.core.pdf#page=603) and [texture readback/pixel-pack rules](https://docs.gl/gl4/glGetTexImage).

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
