# A Plague Tale: Requiem VR

A Windows PC VR mod using the game's native same-frame stereo renderer, Direct3D 12 and OpenXR. Play in tracked third person or optional first person with the game's mouse/keyboard or gamepad controls.

[Download the Windows release](https://github.com/farmerarmor/PlagueTaleRequiemVR/releases)

## Features

- Two game-rendered eyes from the same frame, with headset rotation and translation.
- Optional first person for Amicia and Hugo, including crouching, a visible body and local head/hair/mouth hiding.
- Character facing and weapon aim remain independent of headset direction. The sling reticle follows weapon aim.
- Fitted stereo HUD, raised/aligned subtitles, and corrections for the investigated shadow and lighting passes.
- Native in-game DLSS with game-selected presets and separate eye histories. Render targets use the runtime's recommended headset resolution.
- Automatic VR startup, screen-mode menus, and continuity through loading, chapter changes and returns to the main menu.
- Configurable effect removal, including the marked grass and background-mist passes.

## Requirements

Windows x64, a Direct3D 12 GPU, a PC VR headset and an active OpenXR runtime. Development headset checks used Meta's OpenXR runtime. Motion-controller interaction is not included; use the game's normal controls.

This initial release supports the tested **GOG 1.6.0.0** executable only. Other store/build versions have not been verified. The launcher checks this executable SHA-256:

```text
B01CFED8348A46F83EE1B818D686014FD369A9635FD97691BA4545ED5D798B57
```

## Install and start

1. Download the `win64.zip` release asset, rather than GitHub's automatic source archive.
2. Close the game. Extract the mod next to `APlagueTaleRequiem_x64.exe`, including its licenses directory. When updating, preserve your existing `RequiemVR.ini` and `shader-hunter-held.txt` instead of replacing them.
3. Connect the headset to PC VR and select the intended active OpenXR runtime.
4. Run `RequiemVRLauncher.exe`. VR starts automatically when the renderer is ready. Load your save from the headset menu.

The original game executable and bundled DLSS libraries are not replaced. Set `[Startup] AutoStartVR=0` for manual F11 activation. **F10 stops VR until a fresh game launch.**

## Controls

| Key | Action |
| --- | --- |
| Insert | Switch first/third person and save the choice |
| Shift+Insert | Toggle the first-person body visibility override |
| Ctrl+Insert | Toggle local head hiding |
| F7 | Toggle the manual stereo screen override |
| F9 | Recenter |
| F10 | Stop VR; restart the game before starting VR again |
| F11 | Activate the selected mode when using manual startup |
| Ctrl+Home | Toggle character direction following the headset |
| F1 | Toggle HUD fitting |
| F12 | Toggle subtitle lift |
| F6 | Toggle the alignment cross |
| Ctrl+F8 | Toggle and save the frame-request wait method |
| F2 / F3 / F4 / F5 | Compare cluster-bounds, simple-lighting, tree/tower and mountain corrections |

Click the desktop game window when keyboard focus is needed.

## Settings

The release INI starts in third person. `FirstPerson=1` enables first person; `FirstPersonBody=1` retains the body near the camera, with `HideFirstPersonHead=1` hiding the captured local head/hair/mouth groups. Insert and its modifiers save these choices. Character offsets are in metres above/from the active character root. The supplied offsets are game defaults, not a saved headset calibration.

`BodyFollowsHead=0` keeps character facing based on the normal controls while the camera and visibility stay tracked. `HUDScale=0.9` and `SubtitleLift=0.15` control HUD fit and subtitle height. Menus switch to a screen automatically; F7 is the manual override.

Choose the DLSS preset in the game's graphics settings. The mod keeps that choice. `EnableDLSS`, `UseHeadsetResolution` and `ResolutionScale` control native DLSS integration and the eye render targets; the desktop window remains separate.

Effect options use `1` to disable and `0` to restore/follow the game:

```ini
[Effects]
DisableVolumetricLights=1
DisableVolumetricClouds=1
DisableReflectionProbes=1
DisableDepthOfField=1
DisableBloom=1
DisableChromaticAberration=1
DisableMotionBlur=1
DisableGrass=1
DisableMistParticles=1
```

`DisableMistParticles=1` removes the marked background-mist material whose cutoff follows the view. This is a removal fallback, rather than a correction of the cutoff. Other particles sharing that shader may also be removed; set it to `0` to restore them. `DisableGrass` removes the marked grass pass. These two options reload while running in normal VR.

`[Performance] EventFrameWake=1` uses the event-based frame-request handoff selected during headset comparisons; `0` restores the previous wait method. Expensive scenes can still drop frames. No guaranteed frame rate or universal performance gain is claimed.

## Shader hunter

Select the launcher's Shader hunter checkbox to use the preserved diagnostic renderer. It uses third person; return to normal mode for the current first-person/body controls.

- Page Up / Page Down preview shaders.
- Delete toggles a saved mark.
- End rescans the scene.
- Home restores hidden shaders and clears the held selections.

Marks/held selections are saved beside the launcher. A shader can cover multiple effects. The normal renderer excludes the fog-depth comparison, constant/GPU timing recorders, draw-cache comparison and quad-view experiments.

## Build from source

Install Visual Studio 2022 Desktop development with C++, a Windows SDK, CMake 3.24 or newer and Python 3. The included build script finds the MSVC x64 tools and fetches the official OpenXR source revision pinned in `dependencies.json`, verifying its archive SHA-256.

```bat
build.cmd
ctest --test-dir build --output-on-failure
python package/build_package.py --version 0.1.0
```

The package script uses an explicit payload allowlist, validates PE exports and defaults, rejects local workspace paths in binaries, and verifies all ZIP hashes. The game and NVIDIA SDK binaries are not build inputs or redistributable assets. Numbered component filenames retain the implementations used during development; the production targets are listed in `CMakeLists.txt`.

## License

Mod source: LGPL-2.1, see [LICENSE](LICENSE). Third-party licenses and dependency provenance are listed in [THIRD_PARTY.md](THIRD_PARTY.md). This is an unofficial mod; game and middleware rights remain with their respective owners.
