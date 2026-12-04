# Exporting a game to an APK

This walks through turning a Clickteam Fusion 2.5 game into an installable APK
with NuclearRT. It is written against Sonic Classic, which is a useful example
because it exercises most of the runtime, but the steps are the same for any
project.

If you only want to confirm the runtime still compiles, you do not need any of
this: push to the repository and look at the **Build** workflow, which produces a
`runtime-android` artifact containing `libmain.so`. That proves the C++ builds.
An APK additionally needs your game's data, which only the exporter can produce.

---

## 1. What you need

| Component | Version | Notes |
| --- | --- | --- |
| Clickteam Fusion 2.5 | 2.5+ | The developer/editor, not just the runtime |
| .NET SDK | 9.0 | To build the exporter |
| Java JDK | 17 | Gradle will not start on newer or older majors reliably |
| Android SDK | Platform 35, Build-Tools | `ANDROID_HOME` must point at it |
| Android NDK | **27.2.12479018** | Pinned by the generated project |
| Git | any | `configure_android.sh` clones SDL3 with it |

Two things worth calling out:

- **The NDK version matters.** The generated `app/build.gradle` sets
  `ndkVersion = "27.2.12479018"`. If you have a different one installed, either
  install that exact version through the SDK Manager or edit the generated
  `android/app/build.gradle`. A mismatch fails at configure time, not at runtime.
- **CMake 3.22.1** is requested by the generated project. Install the SDK's CMake
  package (SDK Manager → SDK Tools → CMake) so the requested version exists.

---

## 2. Build the exporter once

The exporter is what Fusion calls during a build.

```bash
cd exporter
dotnet build
```

This produces `exporter/bin/Debug/net9.0-windows/`.

Now wire it into Fusion. These are symlinks, so re-running `dotnet build` picks up
changes automatically:

```bat
mklink /D "C:\Program Files\Clickteam\Fusion 2.5\Data\Runtime\nuclearrt\exporter" ^
        "C:\path\to\nuclearrt\exporter\bin\Debug\net9.0-windows"

mklink /D "C:\Program Files\Clickteam\Fusion 2.5\Data\Runtime\nuclearrt\runtime" ^
        "C:\path\to\nuclearrt\runtime"
```

Then build the Fusion plugin — it is a Visual Studio solution, not a script:

```bat
msbuild plugin\MMF2BuilderDll.vcxproj /p:Configuration=Release
copy plugin\Release\nuclearrt.bld "C:\Program Files\Clickteam\Fusion 2.5\Data\Runtime\"
```

Or open `plugin\MMF2BuilderDll.sln` in Visual Studio and build Release. The
project's output file is already named `nuclearrt.bld`.

Restart Fusion. These build types now appear in the application properties:

- `NuclearRT (Source)` — sources only, no compile
- `NuclearRT (Source + Windows (Debug))` / `(Release)`
- `NuclearRT (Source + Web)`
- `NuclearRT (Source + Switch (WSL))`
- `NuclearRT (Source + Android (Debug))` / `(Release)`

---

## 3. Export your game

1. Open your `.mfa` in Fusion.
2. **Application Properties → Build** → set *Build Type* to
   `NuclearRT (Source + Android (Debug))`.
   Use `Release` later; Debug adds `.debug` to the package id so both can be
   installed side by side.
3. Set *Build & Run* to **Build Application** (not *Build & Run* — see step 4).
4. Click **Build**.

The exporter does three things, in this order:

1. Writes the C++ runtime and your game data to the output folder.
2. Writes a complete `android/` Gradle project next to them.
3. Runs `./gradlew assembleDebug` and copies the finished APK to the output
   folder.

**Step 4 is expected to fail the first time.** The Gradle build needs SDL3, which
is not vendored in the repository, and the exporter checks for it before invoking
Gradle:

> `SDL3 sources are missing from app/jni/SDL. Run android/configure_android.sh first.`

That is by design — it fails fast with an instruction rather than a wall of CMake
errors. Do step 4.1 and build again.

### 3.1 Fetch SDL and point at your SDK (once per output folder)

```bat
cd <output folder>\android
configure_android.bat
```

On Linux/macOS use `./configure_android.sh`. It clones the two pinned SDL
versions:

- SDL3 `release-3.4.8` → `android/app/jni/SDL`
- SDL3_ttf `release-3.2.2` → `android/app/jni/SDL_ttf`

Then tell Gradle where the SDK is, either:

```bat
set ANDROID_HOME=C:\Users\you\AppData\Local\Android\Sdk
```

or copy `local.properties.template` to `local.properties` and set `sdk.dir`.
The second is more reliable, because Fusion launches Gradle from its own working
directory and may not inherit what you set in a terminal.

### 3.2 Build again

Back in Fusion, click **Build** again. Gradle now compiles `libmain.so` for
`arm64-v8a`, `armeabi-v7a` and `x86_64`, packages the pak files into the APK
assets, and the exporter copies the APK out.

The log line to look for:

```
APK written to <output folder>\app-debug.apk
```

---

## 4. Install and run

```bat
adb install -r app-debug.apk
adb shell am start -n com.nuclearrt.<yourgame>/com.nuclearrt.<yourgame>.NuclearRTActivity
```

To watch the game's output:

```bat
adb logcat -s NuclearRT SDL
```

The runtime logs as `NuclearRT` and SDL logs as `SDL`.

### Why not "Build & Run"?

*Build & Run* tries to launch the game immediately as a desktop process. For an
Android build the artifact is an APK, not an executable, so this either fails or
launches nothing useful. Build the APK, then install it with `adb`.

---

## 5. How your game maps onto the phone

- **Rendering** is OpenGL ES 3.0 through SDL3. Only the SDL3 backend exists on
  Android; there is no SDL2 or GLEW path.
- **Touch input** is mapped onto the player-one controls: an on-screen D-pad
  drives the cursor keys, and A/B/X/Y map to space, control, shift and enter.
  Bluetooth and USB gamepads keep working alongside the touch pad.
- **Game data** lives in the APK assets. Because an APK's asset folder cannot be
  enumerated at runtime, the exporter writes an `assets.list` manifest listing
  every pak file, and the runtime opens them from that list.
- **Saves** go to the app's private directory via `SDL_GetPrefPath`. Paths your
  events build like `Appdrive$ + Appdir$ + "save.dat"` are absolute Windows paths;
  anything relative is redirected into the writable save directory.

---

## 6. Troubleshooting

| Symptom | Cause and fix |
| --- | --- |
| `SDL3 sources are missing from app/jni/SDL` | Run `configure_android.sh` / `.bat` in the output's `android` folder. |
| `SDK location not found` | Set `ANDROID_HOME`, or create `android/local.properties` with `sdk.dir=...`. Prefer the file. |
| `NDK ... not found` / version error | Install **27.2.12479018** exactly, or change `ndkVersion` in `android/app/build.gradle`. |
| `Unsupported object: 9` during export | A Sub-Application. Fixed on this branch: the export now skips an MFA frame it cannot decode instead of aborting. |
| `Could not find libGLESv2.so for ABI ...` | The NDK layout is unusual. Confirm the NDK version; the path is derived from it. |
| APK builds but the screen is black | Check `adb logcat -s NuclearRT SDL` for a failed pak load — usually a missing `assets.list` entry. |
| `INSTALL_FAILED_NO_MATCHING_ABIS` | The device's ABI is not in `abiFilters`. Add it in `android/app/build.gradle`. |
| Gradle hangs or OOMs | Close Fusion, build from the command line: `cd android && ./gradlew assembleDebug`. |

---

## 7. Building without Fusion

Everything Fusion does after the export is just Gradle, so once the project
exists you can work entirely from a terminal:

```bash
cd <output folder>/android
./configure_android.sh          # first time only
./gradlew assembleDebug         # debug APK
./gradlew assembleRelease       # unsigned release APK
./gradlew installDebug          # build and install on a connected device
```

`run.sh` does the clone, the build and the install in one go:

```bash
cd <output folder>/android && ./run.sh
```

For a **release** APK that is actually installable you must sign it; `assembleRelease`
produces an unsigned APK. Either configure a signing config in
`android/app/build.gradle`, or sign manually:

```bash
apksigner sign --ks my-release-key.jks --out app-release-signed.apk \
               app/build/outputs/apk/release/app-release-unsigned.apk
```

---

## 8. What is not done yet

Worth knowing before you spend time debugging something that is not your mistake:

- **Sub-Applications do not execute.** Objects of this type are modelled — they
  record the path, test whether the file exists, and report themselves as running
  only when it does. Sonic Classic guards its expansion frames with
  `File: ... exists`, so the fallback path works, but the expansions themselves
  would not run.
- **The sub-application geometry on the CCN side is unverified.** It comes from
  CTFAK's reading of that structure and is clamped to a sane range. Nothing draws
  in that rectangle, so it does not affect rendering.
- **AssArray's INI group name is an assumption.** Files it writes are internally
  consistent, but they are not guaranteed to match files written by the original
  extension.
- **Release builds are described as "not ready"** in the README. Treat debug as
  the supported path.
