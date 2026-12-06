# Release validation

The initial public source export retains the current production implementations: normal Core214/launcher215, bootstrap88, preserved hunter158, tracked camera/facing197 and event-based OpenXR bridge200. Numbered filenames identify these implementation revisions.

Local validation before publication:

- Clean MSVC x64 build against pinned official OpenXR1.1.60 source.
- All8 CTests passed: first-person camera restoration/crouch/Hugo, body/head guard, marked grass, character facing, scene transitions, stereo synchronization, frame demand and marked mist/default restoration.
- All44 retained production/MinHook object files matched the installed build's code and initialized data/unwind sections. Debug metadata and local PDB paths were excluded from that comparison; release binaries use filename-only PDB references and source-path mapping.
- Clean launcher package validation passed against the supported GOG executable without launching the game.
- Explicit package allowlist, native PE exports, generic INI defaults, binary local-path scan, per-file checksums and ZIP-byte verification passed.

The rendering, camera, HUD/reticle and lighting behaviors were checked in the headset during development. The fog cutoff itself remains unresolved: the selected fallback disables the marked mist material by default. This validation does not establish a universal frame rate or support for untested game builds, effects or runtimes. The clean packaging build is not an additional headset test.
