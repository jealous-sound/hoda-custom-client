# Heroes of Dragon Age client

A fan-made native client for Heroes of Dragon Age, written in C on raylib 5.5. It reads the original 4.4.0 game data,
runs a deterministic battle simulation, and plays offline or online against the Go server in
[hoda-custom-backend](https://github.com/jealous-sound/hoda-custom-backend).

To play without building anything, download a release from [hodareborn.com](https://hodareborn.com).

## Requirements

- raylib 5.5 (`brew install raylib`; set `RAYLIB_DIR=` for another install)
- Python 3, and `uv` for the asset bakers
- Go, to run the local backend
- The original 4.4.0 game data in `client-additional-data/`. It is git-ignored and never committed. Without it the
  game downloads its data on first launch, and `make content-cache` rebuilds it from the published packs.

## Run

```sh
make run
```

This builds the game and a local backend from `../hoda-custom-backend` (`BACKEND_DIR=` for another path) and runs
both. Local Game plays offline from `player_save.dat`; Online Game plays on the local server. Without the backend
checkout it runs the game alone, and Online Game plays on the live server.

`make` alone builds `Heroes of Dragon Age.app`. `PLATFORM=linux` and `PLATFORM=windows` (MinGW-w64) build into
`build/`, and `make web-serve` serves the experimental browser build at http://127.0.0.1:8077/.

| Variable | |
| --- | --- |
| `HOD_BACKEND_URL` | plays online against this server |
| `HOD_LANGUAGE` | `en`, `fr`, `de`, `ja`, `zh-hant`, ... |
| `HOD_SKIP_TUTORIAL=1` | skips the tutorial |
| `HOD_SAVE_PATH`, `HOD_ACCOUNT_PATH` | the local save and the device's account file |

### Android

```sh
make android
adb install -r build/android/Heroes-of-Dragon-Age-android-arm64.apk
```

This builds an app for 64-bit phones and tablets with Android 8 or newer. It needs JDK 17 or newer and the Android SDK
in `ANDROID_HOME`; `make -s android-sdk-packages` names the packages to install with `sdkmanager`. The app is a few
megabytes and downloads the game data on first launch.

A local build is signed with a debug key made on the spot, and Android will not install it over an app signed with
another key. `make android ANDROID_RELEASE=1 ANDROID_RELEASE_KEY=<pem>` builds the app players get. It is signed with a
key that `tools/sign_android_release.py` derives from the Ed25519 release key, because Android does not take that key
itself. Players' apps update only under `packaging/android/release-certificate.pem`, so keep that file and the release
key. To release your own build, use your own package id and make a certificate with `--create-certificate`.

A debug build takes the variables above as launch extras, and `adb reverse` lets it reach a server on this computer:

```sh
adb reverse tcp:8787 tcp:8787
adb shell am start -n com.hodareborn.client/.GameActivity -e HOD_SERVER_URL http://127.0.0.1:8787
```

## Test

```sh
make test
```

`make test` runs every check and needs the local game data; `make ci-test` runs the ones that do not.
`make format-check` checks formatting.

## What's inside

- `source/`: the game, one module per screen or system. `main.c` is the entry point and `battle_sim.c` the battle
  simulation.
- `tests/`: C tests, the golden battle corpus and Python unit tests.
- `tools/`: builders and validators for the data tables.
- `data/`: rule tables, maps, rosters and translations.
- `client-additional-data/`: asset bakers, next to the ignored local game data.
- `packaging/`: app icons and platform packaging.

## License

The code in this repository is licensed under the GNU General Public License v3.0 (GPL-3.0-only); see `LICENSE`.

Heroes of Dragon Age is a trademark of Electronic Arts. The original game data, art, audio, fonts and APK that the
game reads or downloads are © Electronic Arts Inc. and are not covered by this license. This is a non-commercial fan
project and is not affiliated with or endorsed by Electronic Arts or BioWare.
