# Render observer diagnostic overhead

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
