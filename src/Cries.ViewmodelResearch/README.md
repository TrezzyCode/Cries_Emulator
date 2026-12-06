# Cries viewmodel identity research

Offline Python audit tooling. It reads previously captured apitrace text; it never connects to HD-Player, loads a renderer wrapper, patches a trace, modifies game data or grants permission to transform a draw. Keep this directory outside runtime and release assets.

`identity.py` tracks context lifetime, conservative sharing groups, shader object generations, deferred shader deletion, program lifetime, separate stored-source, compiled-source and per-link frozen versions and observed link-success queries. A source edit cannot rewrite an already linked executable. Failed binding, missing identity, unknown sharing, binary replacement and unsafe object collisions suspend recognition.

`trace_model.py` parses hexadecimal apitrace thread tags and complete multiline shader strings. The phase auditor requires an observed depth-reset signature and state, contiguous known weapon/arm draws, depth/stencil clear and subsequent known HUD draw. Draw counts and program/shader/thread numbers are not matching rules. Fingerprints come from a separately reviewed reference profile; they are not proven exclusive to first-person geometry.

The auditor can return offline candidates only. Every result retains `liveTransformAllowed=false`. Projection, full depth/framebuffer state, enemy/world exclusion and an online decision available before the first transformed draw are NOT accepted. In particular, later HUD evidence is useful offline but must not be treated as knowledge available earlier in a real-time draw hook.

Run `test_identity.py` with Python 3.12 or newer. It requires only the standard library. Run `inspect_trace.py <capture-directory>` against prepared lifecycle/status/selected-frame dumps. `--build-reference-profile` is a capture09-only research helper whose numeric references locate previously reviewed evidence; the classifier consumes only frozen source fingerprints and lifecycle/phase evidence.

The existing host04/host06 audit directories use the SAME capture09 fingerprint profile. Do not rebuild a profile for each holdout just to obtain a match. Reports remain candidate annotations, not full animation or runtime acceptance.


Camera extension: camera.py reconstructs semantic MatrixVP vec4-array updates per link version and records explicit per-context state. inspect_camera.py accepts a prepared capture directory. streams.py sorts small completion-order fragments and streams large histories with ordering checks. 24 identity tests plus27 camera/state/stream tests pass. See docs/VIEWMODEL-CAMERA-PREFIX-20261203.md for212 reviewed draw checks; this is still offline evidence, never permission to transform.
