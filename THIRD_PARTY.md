# Third-party dependencies

Dependencies are installed separately and retain their own license terms. This repository does not relicense them.

- Windows SDK / system multimedia APIs: provided by the user's Windows development environment; not bundled.
- libnx and devkitPro toolchain/portlibs: external Switch build dependencies; retain their upstream license notices and comply with applicable distribution requirements.
- SDL2 and SDL2_mixer: external dependencies under the zlib license; codec libraries may have separate requirements. Review the exact devkitPro portlibs versions before binary distribution.
- hacBrewPack and its bundled cryptographic dependencies: not bundled in this source repository. The historical local packager carries GPLv2 and separate dependency notices; independently review version compatibility and distribution terms before bundling it. It is a separate packaging tool, not linked into the game.
- The runtime assets in assets/ retain their respective rights holders. The code license does not grant rights to the artwork or audio.
- Nintendo 3DS builds embed [OpenDSP](https://github.com/Cellenseres/OpenDSP/tree/5629b9108aa479180bc54d9f4a42cfa1466b4b59) under BSD-2-Clause. The accompanying licenses and notices are in RomFS licenses.txt.
- Linux AppImages include the [AppImage type 2 runtime](https://github.com/AppImage/type2-runtime). The AppImage build script verifies each architecture's SHA-256 before packaging.

A source publication is not a completed license review for distributing every possible compiled dependency combination.

## Author-provided artwork

`docs/images/living-room.png` was created and supplied by lilmik for this project. It is not extracted original-game artwork. See `docs/images/NOTICE.md` for the separate artwork notice; the code license does not automatically apply to it.

## Historical edition reference images

`docs/images/editions/` contains packaging/disc reference photographs extracted from the owner-provided project document. These are distinct from the author-created living-room artwork. Existing watermarks are retained. They are not covered by the code license; see `docs/images/editions/NOTICE.md`.

## Bundled FLAC decoder

`src/third_party/dr_flac.h` contains dr_flac 0.13.5 from the dr_libs project. It is used under its MIT No Attribution (MIT-0) option; the complete upstream notices remain in the header. Upstream: https://github.com/mackron/dr_libs .

`resources/windows/living-room.ico` is an application-icon conversion of the author-provided living-room artwork. Its artwork notice is the same as `docs/images/living-room.png`.

## Mobile touch labels

The six fixed English labels in `src/platform/touch_labels.hpp` were rendered
with [Jersey 25 Regular](https://github.com/google/fonts/tree/main/ofl/jersey25),
Copyright 2023 The Soft Type Project Authors (https://github.com/scfried/soft-type-jersey),
licensed under the [SIL Open Font License 1.1](https://github.com/google/fonts/blob/main/ofl/jersey25/OFL.txt).
Only rendered words ship with the game. To regenerate them, save
[Jersey25-Regular.ttf](https://raw.githubusercontent.com/google/fonts/main/ofl/jersey25/Jersey25-Regular.ttf)
in `build/touch/` and follow the commands in `tools/touch_labels.mm`.
The source font SHA-256 is `4d4acdd89a748e9548041a3046d95536c500e1a7be9197c6aeef7d980f79d370`.

## Cheat menu labels

The fixed Chinese labels in `src/graphics/cheat_labels.hpp` were rendered
with [ZCOOL KuaiLe Regular](https://github.com/google/fonts/tree/main/ofl/zcoolkuaile),
Copyright 2018 The ZCOOL KuaiLe Project Authors (https://github.com/googlefonts/zcool-kuaile),
licensed under the [SIL Open Font License 1.1](https://github.com/google/fonts/blob/main/ofl/zcoolkuaile/OFL.txt).
Only the rendered labels ship with the game. To regenerate them, save
[ZCOOLKuaiLe-Regular.ttf](https://raw.githubusercontent.com/google/fonts/main/ofl/zcoolkuaile/ZCOOLKuaiLe-Regular.ttf)
in `build/cheats/` and follow the commands in `tools/cheat_labels.mm` on macOS.
The source font SHA-256 is `812a6fc1fe54b6d73a419245c32dfeba8aa33104d5be90d1cf6af082007cb71d`.
