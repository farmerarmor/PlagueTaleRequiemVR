# Third-party components

- MinHook: vendored source snapshot from https://github.com/TsudaKageyu/minhook, distributed under its original BSD-style license in `vendor/minhook/LICENSE.txt`.
- OpenXR loader: built from official Khronos OpenXR-SDK-Source revision `c07ad64839653712190e05dbd8cf460e1d239513`. `dependencies.json` records its archive SHA-256; the fetch script verifies it. Its upstream license is included in binary packages.
- Windows Direct3D and shader compiler components are provided by Windows and are not redistributed.
- Requiem's existing DLSS/Streamline runtime is used from the game installation. Game binaries, assets and proprietary middleware are not included.

The mod source is distributed under LGPL-2.1. Game and middleware rights remain with their respective owners.
