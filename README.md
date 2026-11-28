# NuclearRT

NuclearRT is a fast, open-source, cross-platform C++ runtime for Clickteam Fusion 2.5.

![NuclearRT Banner](assets/banner.png)

<p align="center">
    <a href="https://discord.gg/dgEjYe7UQa">
        <img src="https://img.shields.io/badge/Discord-Join%20Server-5865F2?logo=discord&logoColor=white&style=for-the-badge" alt="Discord Server">
    </a>
</p>

> [!CAUTION]
> This project is still in development and is not ready for general use.

## Features
- Faster than the default runtime.
- Provides 64-bit support
- Native Linux & macOS support

## Limitations
- Any missing extension will need to be rewritten.
- Sub-Applications are not supported.

## Supported Platforms
- Windows
- Linux
- macOS (Intel & Apple Silicon)
- Web
- Switch (Homebrew)
- Android

## Supported Backends
- SDL3
- SDL2

## Requirements
- Clickteam Fusion 2.5 R295.10 or higher
- CMake 3.14 or higher
- A C++ compiler, such as MSVC or GCC
- Web:
  - Emscripten
- Switch:
  - DevkitPro, SDL2 Portlibs
- Android:
  - Android SDK 35 + NDK 28.2.13676358
  - CMake 3.22.1 or newer (through the SDK manager)
  - JDK 17

## Continuous integration

Every push runs [`.github/workflows/build.yml`](.github/workflows/build.yml),
which builds the three parts of the project in parallel and uploads what it
produced:

| Job | Produces |
| --- | --- |
| Exporter (C#) | `exporter` artifact (`exporter.dll`) |
| Runtime (Linux) | `runtime-linux` artifact (`nuclearrt-runtime`) |
| Runtime (Android) | `runtime-android` artifact (`libmain.so`, arm64-v8a) |

The runtime has no `ObjectFactory`/`FrameFactory` until the exporter writes them
from a game, so each runtime job first runs
[`.github/scripts/generate_placeholders.py`](.github/scripts/generate_placeholders.py)
to fill the `*.template.*` stencils with a trivial one frame project. That is the
same layout the exporter produces, so CI compiles exactly the code a real export
would.

## Usage

Release builds are still not ready. You can build the application manually by following the instructions in the [Development](#development) section.

## Development

Working on NuclearRT has a bit of a strange workflow. The easiest way to do it is:
1. Clone the repository.
2. Create a Symbolic Link for the [exporter](/exporter) from `nuclearrt\exporter\bin\Debug\net9.0-windows` to `Clickteam Fusion 2.5\Data\Runtime\nuclearrt\exporter`
3. Create a Symbolic Link for the base [runtime](/runtime) from `nuclearrt\runtime` to `Clickteam Fusion 2.5\Data\Runtime\nuclearrt\runtime`
4. Build the exporter [plugin](/plugin) and copy the `nuclearrt.bld` file to `Clickteam Fusion 2.5\Data\Runtime\`

If you make any changes to the exporter:
1. `dotnet build` in the `exporter` directory.
2. Build the application in Fusion.

If you make any changes to the base runtime:
1. Build the application in Fusion.

## Android

Building an Android APK works the same way as every other build type: pick
`NuclearRT (Source + Android (Debug))` or `NuclearRT (Source + Android (Release))`
in Fusion. Alongside the exported sources the exporter writes an `android/`
Gradle project in the output folder, then calls `gradlew assembleDebug` /
`assembleRelease` and copies the resulting APK next to it.

The generated project needs the third party sources and the Android toolchain,
so the first build has two extra steps:

1. Run `android/configure_android.sh` (or `configure_android.bat` on Windows) in the
   output folder. It clones SDL 3.4.8 into `android/app/jni`.
2. Make sure `ANDROID_HOME` points at your SDK, or copy
   `android/local.properties.template` to `android/local.properties` and set `sdk.dir`.

Then either build from Fusion or run `./gradlew assembleDebug` in the `android`
folder. `android/run.sh` clones SDL if needed, builds and installs the debug APK on
the first connected device (`adb devices` to check).

Notes:
- The game data (pak files) is copied into `app/src/main/assets`, next to an
  `assets.list` manifest, because the APK asset folder cannot be enumerated at
  runtime. The device log is tagged `NuclearRT` (`adb logcat -s NuclearRT SDL`).
- Only the SDL3 backend is available on Android; it renders through OpenGL ES 3.0.
- Touch input is mapped to the player one controls: an on-screen D-pad drives the
  cursor keys, and the A/B/X/Y buttons map to space, control, shift and enter.
  Bluetooth and USB controllers keep working alongside the touch pad.
- The activity inherits from `org.libsdl.app.SDLActivity`, so the usual hardware
  features (gamepads, USB devices, audio) behave exactly as they do in SDL's own
  Android projects.

## Contributing

Contributions are welcome! Please open an issue or pull request to contribute.

## License

This project is licensed under the AGPL-3.0 license. See the [LICENSE](LICENSE) file for details.

## Credits

- [Clickteam](https://www.clickteam.com/) for making Fusion.
- [MP2](https://www.mp2.dk/) for making Chowdren and inspiring me to make this runtime and making the Fusion plugin.
- [CTFAK](https://github.com/CTFAK) for making the decompiler used in this project.
