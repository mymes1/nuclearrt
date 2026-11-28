using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

/// <summary>
/// Generates the Android (Gradle) project that wraps the exported C++ runtime so
/// it can be built into an APK on any machine with the Android SDK + NDK.
///
/// The generated project uses the SDL3 Gradle template, a single shared library
/// ("libmain.so") built from the NuclearRT runtime through the NDK's CMake
/// toolchain, and the exported assets in assets/ (read back at runtime through
/// SDL's AAssetManager support).
/// </summary>
public class AndroidExporter : BaseExporter
{
	private const string SdlVersion = "3.4.8";
	private const string SdlTtfVersion = "3.2.2";

	// Files that live next to the CMakeLists.txt but must never end up in the APK assets.
	private static readonly string[] RuntimeOnlyFiles =
	[
		"CMakeLists.txt",
		"resources.rc",
		"web_shell.html",
		"Info.plist.in",
		"build.sh",
		"configure_ios.sh",
		"configure_android.sh"
	];

	private static readonly string[] RuntimeOnlyDirectories =
	[
		"cmake",
		"copy",
		"extensions",
		"icons",
		"licenses",
		"libs",
		"shaders",
		"android",
		"web"
	];

	public AndroidExporter(Exporter exporter) : base(exporter) { }

	string AndroidRoot => Path.Combine(OutputPath.FullName, "android");
	string AppRoot => Path.Combine(AndroidRoot, "app");
	string MainRoot => Path.Combine(AppRoot, "src", "main");
	string AssetsRoot => Path.Combine(MainRoot, "assets");
	string JavaRoot => Path.Combine(MainRoot, "java");
	string JniRoot => Path.Combine(AppRoot, "jni");

	/// <summary>Android application id, also used as the Java package of the activity.</summary>
	public string PackageName => "com.nuclearrt." + JavaPackageSegment(GameData.name);

	/// <summary>
	/// Turns the game name into a lower case Java keyword free package segment.
	/// "Mega Man!" becomes "megaman", "3D Demo" becomes "demo3d".
	/// </summary>
	static string JavaPackageSegment(string name)
	{
		var builder = new System.Text.StringBuilder();
		foreach (var c in name)
		{
			if (char.IsLetterOrDigit(c))
			{
				builder.Append(char.ToLowerInvariant(c));
			}
		}

		var result = builder.ToString();
		if (string.IsNullOrEmpty(result))
		{
			return "game";
		}

		if (char.IsDigit(result[0]))
		{
			result = "game" + result;
		}

		return result;
	}

	string SafeGameName => GameData.name.Replace("\"", "").Replace("<", "").Replace(">", "");

	public override void Export()
	{
		PrepareAssetDirectory();
		PrepareJniRuntime();
		WriteGradleProject();
		WriteManifest();
		WriteJavaSources();
		WriteResources();
		WriteLauncherIcons();
		WriteJniProject();
		WriteHelperScripts();
		WriteGitIgnore();
	}

	#region Assets

	/// <summary>
	/// Copies the files the runtime reads at runtime (pak files, anything an
	/// extension may read through SDL) into the APK asset folder. Sources and
	/// libraries the native build needs go to the JNI folder instead (see
	/// PrepareJniRuntime), so the APK only contains game data.
	/// </summary>
	void PrepareAssetDirectory()
	{
		if (Directory.Exists(AssetsRoot))
		{
			Directory.Delete(AssetsRoot, true);
		}
		Directory.CreateDirectory(AssetsRoot);

		foreach (var file in Directory.GetFiles(OutputPath.FullName))
		{
			var name = Path.GetFileName(file);
			if (RuntimeOnlyFiles.Contains(name, StringComparer.OrdinalIgnoreCase))
				continue;

			File.Copy(file, Path.Combine(AssetsRoot, name), true);
		}

		foreach (var dir in Directory.GetDirectories(OutputPath.FullName))
		{
			var name = Path.GetFileName(dir);
			if (RuntimeOnlyDirectories.Contains(name, StringComparer.OrdinalIgnoreCase))
				continue;

			CopyDirectory(dir, Path.Combine(AssetsRoot, name));
		}

		WriteAssetManifest();
	}

	/// <summary>
	/// The APK asset folder cannot be enumerated at runtime, so the pak files are
	/// listed in assets.list and opened one by one at startup.
	/// </summary>
	void WriteAssetManifest()
	{
		var pakFiles = Directory.GetFiles(AssetsRoot, "*.pak", SearchOption.AllDirectories)
			.Select(f => Path.GetRelativePath(AssetsRoot, f).Replace('\\', '/'))
			.OrderBy(f => f, StringComparer.Ordinal)
			.ToList();

		SaveFile(Path.Combine(AssetsRoot, "assets.list"), string.Join("\n", pakFiles) + "\n");
		CTFAK.Utils.Logger.Log($"Packaged {pakFiles.Count} asset bank(s) for Android.");
	}

	/// <summary>
	/// The native build needs the C++ sources; they are copied next to the Gradle
	/// project instead of the assets so the APK only contains game data.
	/// </summary>
	void PrepareJniRuntime()
	{
		var destination = Path.Combine(JniRoot, "runtime");
		if (Directory.Exists(destination))
		{
			Directory.Delete(destination, true);
		}
		Directory.CreateDirectory(destination);

		foreach (var name in new[] { "source", "include", "libs", "extensions", "cmake", "copy", "shaders" })
		{
			var source = Path.Combine(OutputPath.FullName, name);
			if (!Directory.Exists(source))
				continue;

			CopyDirectory(source, Path.Combine(destination, name));
		}

		File.Copy(Path.Combine(OutputPath.FullName, "CMakeLists.txt"), Path.Combine(destination, "CMakeLists.txt"), true);

		var resources = Path.Combine(OutputPath.FullName, "resources.rc");
		if (File.Exists(resources))
		{
			File.Copy(resources, Path.Combine(destination, "resources.rc"), true);
		}
	}

	static void CopyDirectory(string source, string destination)
	{
		Directory.CreateDirectory(destination);

		foreach (var dir in Directory.GetDirectories(source))
		{
			CopyDirectory(dir, Path.Combine(destination, Path.GetFileName(dir)));
		}

		foreach (var file in Directory.GetFiles(source))
		{
			File.Copy(file, Path.Combine(destination, Path.GetFileName(file)), true);
		}
	}

	static void MakeExecutable(string path)
	{
		if (OperatingSystem.IsWindows())
			return;

		File.SetUnixFileMode(path,
			UnixFileMode.UserRead | UnixFileMode.UserWrite | UnixFileMode.UserExecute |
			UnixFileMode.GroupRead | UnixFileMode.GroupExecute |
			UnixFileMode.OtherRead | UnixFileMode.OtherExecute);
	}

	#endregion

	#region Gradle

	void WriteGradleProject()
	{
		SaveFile(Path.Combine(AndroidRoot, "settings.gradle"), """
			rootProject.name = "NuclearRT"
			include ':app'
			""");

		SaveFile(Path.Combine(AndroidRoot, "build.gradle"), """
			// Top-level build file where you can add configuration options common to all sub-projects/modules.
			buildscript {
			    repositories {
			        mavenCentral()
			        google()
			    }
			    dependencies {
			        classpath 'com.android.tools.build:gradle:8.7.3'
			    }
			}

			allprojects {
			    repositories {
			        mavenCentral()
			        google()
			    }
			}

			tasks.register('clean', Delete) {
			    delete rootProject.layout.buildDirectory
			}
			""");

		SaveFile(Path.Combine(AndroidRoot, "gradle.properties"), """
			org.gradle.jvmargs=-Xmx2048m -Dfile.encoding=UTF-8
			android.useAndroidX=false
			""");

		Directory.CreateDirectory(Path.Combine(AndroidRoot, "gradle", "wrapper"));
		SaveFile(Path.Combine(AndroidRoot, "gradle", "wrapper", "gradle-wrapper.properties"), """
			distributionBase=GRADLE_USER_HOME
			distributionPath=wrapper/dists
			distributionUrl=https\://services.gradle.org/distributions/gradle-8.12-bin.zip
			networkTimeout=10000
			zipStoreBase=GRADLE_USER_HOME
			zipStorePath=wrapper/dists
			""");

		// A small launcher that uses an installed Gradle or the wrapper jar. The jar
		// itself cannot be generated here (it is a binary), so `gradle wrapper` in
		// the generated project produces it when it is missing.
		SaveFile(Path.Combine(AndroidRoot, "gradlew"), """
			#!/bin/sh
			# Gradle wrapper launcher for the generated NuclearRT project.
			APP_HOME=$(cd "$(dirname "$0")" && pwd)

			if [ -n "$GRADLE_HOME" ] && [ -x "$GRADLE_HOME/bin/gradle" ]; then
			    exec "$GRADLE_HOME/bin/gradle" "$@"
			fi

			if command -v gradle >/dev/null 2>&1; then
			    exec gradle "$@"
			fi

			CLASSPATH="$APP_HOME/gradle/wrapper/gradle-wrapper.jar"
			if [ ! -f "$CLASSPATH" ]; then
			    echo "gradle-wrapper.jar is missing. Run 'gradle wrapper' or install Gradle." >&2
			    exit 1
			fi

			JAVA_CMD=java
			if [ -n "$JAVA_HOME" ]; then
			    JAVA_CMD="$JAVA_HOME/bin/java"
			fi

			exec "$JAVA_CMD" -Dorg.gradle.appname=gradlew -classpath "$CLASSPATH" org.gradle.wrapper.GradleWrapperMain "$@"
			""");
		MakeExecutable(Path.Combine(AndroidRoot, "gradlew"));

		SaveFile(Path.Combine(AndroidRoot, "gradlew.bat"), """
			@rem Gradle wrapper launcher for the generated NuclearRT project.
			@echo off
			setlocal

			set APP_HOME=%~dp0

			if exist "%APP_HOME%\gradle\wrapper\gradle-wrapper.jar" goto jar

			where gradle >nul 2>nul
			if errorlevel 1 goto nojar
			gradle %*
			exit /b %errorlevel%

			:jar
			if defined JAVA_HOME (
			    set JAVA_EXE=%JAVA_HOME%\bin\java.exe
			) else (
			    set JAVA_EXE=java
			)
			"%JAVA_EXE%" -Dorg.gradle.appname=gradlew -classpath "%APP_HOME%\gradle\wrapper\gradle-wrapper.jar" org.gradle.wrapper.GradleWrapperMain %*
			exit /b %errorlevel%

			:nojar
			echo gradle-wrapper.jar is missing. Run 'gradle wrapper' or install Gradle.
			exit /b 1
			""");

		SaveFile(Path.Combine(AppRoot, "build.gradle"), $$"""
			plugins {
			    id 'com.android.application'
			}

			android {
			    namespace = "{{PackageName}}"
			    compileSdkVersion 35
			    ndkVersion = "27.2.12479018"

			    defaultConfig {
			        applicationId "{{PackageName}}"
			        minSdkVersion 21
			        targetSdkVersion 35
			        versionCode 1
			        versionName "{{SafeGameName}}"
			        externalNativeBuild {
			            cmake {
			                arguments "-DANDROID_PLATFORM=android-21", "-DANDROID_STL=c++_static"
			                abiFilters 'arm64-v8a', 'armeabi-v7a', 'x86_64'
			            }
			        }
			    }

			    buildTypes {
			        debug {
			            debuggable true
			            // Debug builds get their own application id so they can be
			            // installed next to a release build.
			            applicationIdSuffix ".debug"
			            versionNameSuffix "-debug"
			        }
			        release {
			            minifyEnabled false
			            proguardFiles getDefaultProguardFile('proguard-android.txt'), 'proguard-rules.pro'
			        }
			    }

			    sourceSets.main {
			        jniLibs.srcDir 'libs'
			        // exported game data (pak files, loose assets) end up in the APK assets
			        assets.srcDir 'src/main/assets'
			    }

			    if (project.hasProperty('EXCLUDE_NATIVE_LIBS') == false) {
			        // org.libsdl.app (SDLActivity and friends) ships with SDL itself, so the
			        // Java sources are compiled straight out of the vendored SDL tree.
			        sourceSets.main.java.srcDirs += '../jni/SDL/android-project/app/src/main/java'
			    }

			    externalNativeBuild {
			        cmake {
			            path 'jni/CMakeLists.txt'
			            version "3.22.1"
			        }
			    }

			    lint {
			        abortOnError = false
			    }
			}

			dependencies {
			    implementation fileTree(include: ['*.jar'], dir: 'libs')
			}
			""");

		SaveFile(Path.Combine(AppRoot, "proguard-rules.pro"), """
			# The SDL activity is loaded from the manifest and through JNI, keep it intact.
			-keep class org.libsdl.app.** { *; }
			""");
	}

	#endregion

	#region Manifest

	void WriteManifest()
	{
		SaveFile(Path.Combine(MainRoot, "AndroidManifest.xml"), $$"""
			<?xml version="1.0" encoding="utf-8"?>
			<manifest xmlns:android="http://schemas.android.com/apk/res/android"
			    android:versionCode="1"
			    android:versionName="{{SafeGameName}}"
			    android:installLocation="auto">

			    <!-- OpenGL ES 3.0 is required by the NuclearRT renderer -->
			    <uses-feature android:glEsVersion="0x00030000" android:required="true" />

			    <uses-feature
			        android:name="android.hardware.touchscreen"
			        android:required="false" />

			    <uses-feature
			        android:name="android.hardware.gamepad"
			        android:required="false" />
			    <uses-feature
			        android:name="android.hardware.bluetooth"
			        android:required="false" />
			    <uses-feature
			        android:name="android.hardware.usb.host"
			        android:required="false" />

			    <uses-permission android:name="android.permission.VIBRATE" />

			    <application android:label="@string/app_name"
			        android:icon="@mipmap/ic_launcher"
			        android:allowBackup="true"
			        android:theme="@style/AppTheme"
			        android:enableOnBackInvokedCallback="false"
			        android:hardwareAccelerated="true">

			        <activity android:name="{{PackageName}}.NuclearRTActivity"
			            android:label="@string/app_name"
			            android:alwaysRetainTaskState="true"
			            android:launchMode="singleInstance"
			            android:screenOrientation="{{GetScreenOrientation()}}"
			            android:configChanges="layoutDirection|locale|grammaticalGender|fontScale|fontWeightAdjustment|orientation|uiMode|screenLayout|screenSize|smallestScreenSize|keyboard|keyboardHidden|navigation"
			            android:preferMinimalPostProcessing="true"
			            android:exported="true">
			            <intent-filter>
			                <action android:name="android.intent.action.MAIN" />
			                <category android:name="android.intent.category.LAUNCHER" />
			            </intent-filter>
			            <intent-filter>
			                <action android:name="android.hardware.usb.action.USB_DEVICE_ATTACHED" />
			            </intent-filter>
			        </activity>
			    </application>

			</manifest>
			""");
	}

	/// <summary>Locks the orientation to the shape of the game's window.</summary>
	string GetScreenOrientation()
	{
		if (GameData.header.WindowWidth > GameData.header.WindowHeight)
			return "sensorLandscape";

		if (GameData.header.WindowHeight > GameData.header.WindowWidth)
			return "sensorPortrait";

		return "unspecified";
	}

	#endregion

	#region Java

	void WriteJavaSources()
	{
		var packagePath = Path.Combine(JavaRoot, PackageName.Replace('.', Path.DirectorySeparatorChar));

		SaveFile(Path.Combine(packagePath, "NuclearRTActivity.java"), $$"""
			package {{PackageName}};

			import org.libsdl.app.SDLActivity;

			/**
			 * Entry point for {{SafeGameName}} on Android.
			 *
			 * This is a thin wrapper around SDLActivity. All of the native lifecycle
			 * (loading libSDL3.so and libmain.so, pumping events, audio, gamepads and
			 * Android intent handling) is inherited, so the game behaves the same as
			 * it does on the desktop runtime.
			 */
			public class NuclearRTActivity extends SDLActivity {
			    @Override
			    protected String[] getLibraries() {
			        return new String[] {
			            "SDL3",
			            "main"
			        };
			    }

			    @Override
			    protected String getMainFunction() {
			        return "SDL_main";
			    }

			    @Override
			    protected String[] getArguments() {
			        return new String[0];
			    }
			}
			""");

		SaveFile(Path.Combine(packagePath, "README.txt"), """
			org.libsdl.app comes from SDL3: the SDL Gradle project compiles SDL's Java
			sources into SDL3.jar, which Gradle puts on the classpath automatically.

			NuclearRTActivity.java is the game's activity. It subclasses SDLActivity and
			tells it to load libSDL3.so + libmain.so and call SDL_main, which the
			exported runtime provides (see source/main.cpp).
			""");
	}

	#endregion

	#region Resources

	void WriteResources()
	{
		var valuesRoot = Path.Combine(MainRoot, "res", "values");
		Directory.CreateDirectory(valuesRoot);

		SaveFile(Path.Combine(valuesRoot, "strings.xml"), $$"""
			<?xml version="1.0" encoding="utf-8"?>
			<resources>
			    <string name="app_name">{{System.Security.SecurityElement.Escape(GameData.name)}}</string>
			</resources>
			""");

		SaveFile(Path.Combine(valuesRoot, "colors.xml"), """
			<?xml version="1.0" encoding="utf-8"?>
			<resources>
			    <color name="ic_launcher_background">#1B1B1F</color>
			</resources>
			""");

		SaveFile(Path.Combine(valuesRoot, "styles.xml"), """
			<?xml version="1.0" encoding="utf-8"?>
			<resources>
			    <style name="AppTheme" parent="@android:style/Theme.NoTitleBar.Fullscreen">
			        <item name="android:windowBackground">@android:color/black</item>
			    </style>
			</resources>
			""");
	}

	/// <summary>
	/// Reuses the icons Fusion already exported for the game and scales them into
	/// the density buckets Android expects.
	/// </summary>
	void WriteLauncherIcons()
	{
		var densities = new Dictionary<string, int>
		{
			["mdpi"] = 48,
			["hdpi"] = 72,
			["xhdpi"] = 96,
			["xxhdpi"] = 144,
			["xxxhdpi"] = 192
		};

		System.Drawing.Bitmap? source = null;
		var rawIconsFolder = Path.Combine(OutputPath.FullName, "icons", "raw");
		if (Directory.Exists(rawIconsFolder))
		{
			var icon = Directory.GetFiles(rawIconsFolder, "*.png")
				.OrderByDescending(f => int.TryParse(Path.GetFileNameWithoutExtension(f), out var size) ? size : 0)
				.FirstOrDefault();

			if (icon != null)
			{
				source = new System.Drawing.Bitmap(icon);
			}
		}

		foreach (var density in densities)
		{
			var folder = Path.Combine(MainRoot, "res", "mipmap-" + density.Key);
			Directory.CreateDirectory(folder);

			using var bitmap = new System.Drawing.Bitmap(density.Value, density.Value, System.Drawing.Imaging.PixelFormat.Format32bppArgb);
			using (var graphics = System.Drawing.Graphics.FromImage(bitmap))
			{
				graphics.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;
				graphics.SmoothingMode = System.Drawing.Drawing2D.SmoothingMode.HighQuality;
				graphics.PixelOffsetMode = System.Drawing.Drawing2D.PixelOffsetMode.HighQuality;

				if (source != null)
				{
					graphics.DrawImage(source, 0, 0, density.Value, density.Value);
				}
				else
				{
					using var brush = new System.Drawing.SolidBrush(System.Drawing.Color.FromArgb(255, 27, 27, 31));
					graphics.FillRectangle(brush, 0, 0, density.Value, density.Value);
				}
			}

			bitmap.Save(Path.Combine(folder, "ic_launcher.png"));
		}

		source?.Dispose();
	}

	#endregion

	#region Native project

	void WriteJniProject()
	{
		SaveFile(Path.Combine(JniRoot, "CMakeLists.txt"), """
			# Built by the Android Gradle plugin through the NDK toolchain. The runtime
			# CMakeLists builds SDL3 (as libSDL3.so) and the exported runtime (as
			# libmain.so), the two libraries the SDL Java activity loads.
			cmake_minimum_required(VERSION 3.22)

			project(NuclearRTAndroid C CXX)

			set(CMAKE_CXX_STANDARD 17)
			set(CMAKE_CXX_STANDARD_REQUIRED ON)

			# SDL is vendored under jni/SDL (run ../configure_android.sh). The runtime
			# CMakeLists adds it as a subdirectory itself (see
			# cmake/backend_sdl3_setup.cmake), so it must not be added here as well -
			# CMake refuses duplicate targets.
			if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/SDL/CMakeLists.txt")
			    message(FATAL_ERROR
			        "SDL3 sources were not found in ${CMAKE_CURRENT_SOURCE_DIR}/SDL. "
			        "Run configure_android.sh (or clone SDL 3.x there) and try again.")
			endif()

			# The runtime CMakeLists is the same file used on every other platform. On
			# Android it is included as a subdirectory and builds libmain.so.
			add_subdirectory(runtime EXCLUDE_FROM_ALL)
			""");

		SaveFile(Path.Combine(JniRoot, "README.txt"), """
			Native build
			============

			The runtime CMakeLists builds the exported runtime (runtime/) into
			libmain.so, plus SDL3 (SDL/) as libSDL3.so and SDL_ttf (SDL_ttf/) as a
			static library linked into libmain.so. Gradle passes
			-DANDROID_PLATFORM=android-21 and -DANDROID_STL=c++_static.

			SDL/ and SDL_ttf/ are cloned by ../configure_android.sh and ignored by
			git.
			""");
	}

	#endregion

	#region Scripts and documentation

	void WriteHelperScripts()
	{
		SaveFile(Path.Combine(AndroidRoot, "configure_android.sh"), $$"""
			#!/bin/sh
			# Fetches the third party sources the Android build needs and checks that the
			# Android SDK can be found. Run this once before ./gradlew assembleDebug.
			set -e

			APP_HOME=$(cd "$(dirname "$0")" && pwd)
			JNI="$APP_HOME/app/jni"
			SDL_TAG="release-{{SdlVersion}}"
			SDL_TTF_TAG="release-{{SdlTtfVersion}}"

			if [ ! -d "$JNI/SDL" ]; then
			    echo "SDL3 not found, cloning $SDL_TAG..."
			    git clone --depth 1 --branch "$SDL_TAG" https://github.com/libsdl-org/SDL.git "$JNI/SDL"
			else
			    echo "SDL3 already present in app/jni/SDL"
			fi

			if [ ! -d "$JNI/SDL_ttf" ]; then
			    echo "SDL3_ttf not found, cloning $SDL_TTF_TAG..."
			    git clone --depth 1 --branch "$SDL_TTF_TAG" https://github.com/libsdl-org/SDL_ttf.git "$JNI/SDL_ttf"
			fi

			if [ -z "$ANDROID_HOME" ] && [ ! -f "$APP_HOME/local.properties" ]; then
			    echo "ANDROID_HOME is not set. Point it at your Android SDK or copy"
			    echo "local.properties.template to local.properties and set sdk.dir."
			fi

			echo "Done. Build with: ./gradlew assembleDebug"
			""");
		MakeExecutable(Path.Combine(AndroidRoot, "configure_android.sh"));

		SaveFile(Path.Combine(AndroidRoot, "configure_android.bat"), $$"""
			@echo off
			setlocal
			rem Fetches the third party sources the Android build needs.
			set APP_HOME=%~dp0
			set JNI=%APP_HOME%app\jni

			if not exist "%JNI%\SDL\.git" (
			    echo Cloning SDL3 release-{{SdlVersion}}...
			    git clone --depth 1 --branch release-{{SdlVersion}} https://github.com/libsdl-org/SDL.git "%JNI%\SDL"
			    if errorlevel 1 goto error
			) else (
			    echo SDL3 already present in app\jni\SDL
			)

			if not exist "%JNI%\SDL_ttf\.git" (
			    echo Cloning SDL3_ttf release-{{SdlTtfVersion}}...
			    git clone --depth 1 --branch release-{{SdlTtfVersion}} https://github.com/libsdl-org/SDL_ttf.git "%JNI%\SDL_ttf"
			    if errorlevel 1 goto error
			)

			echo Done. Build with: gradlew.bat assembleDebug
			exit /b 0

			:error
			echo Failed to fetch the third party sources.
			exit /b 1
			""");

		SaveFile(Path.Combine(AndroidRoot, "local.properties.template"), """
			# Copy this file to local.properties and point it at your Android SDK.
			sdk.dir=/path/to/Android/Sdk
			""");

		SaveFile(Path.Combine(AndroidRoot, "README.md"), $$"""
			# {{SafeGameName}} - Android

			This project was generated by the NuclearRT exporter. It packages the
			exported runtime (C++17 + SDL3) into an Android APK.

			## Requirements

			- Android SDK platform 35
			- Android NDK 27.2.12479018
			- CMake 3.22.1 (installed through the SDK manager)
			- JDK 17

			The SDK location is read from `ANDROID_HOME` or from `local.properties`
			(copy `local.properties.template`).

			## Setup

			```sh
			./configure_android.sh   # fetches SDL3 and SDL3_ttf into app/jni
			```

			On Windows run `configure_android.bat` once (it uses the same folder).

			## Build

			```sh
			./gradlew assembleDebug     # debug APK
			./gradlew assembleRelease   # unsigned release APK
			./gradlew installDebug      # build and install on a connected device
			```

			The APK is written to `app/build/outputs/apk/<variant>/`.

			## Layout

			- `app/src/main/assets/` - game data (pak files) and loose assets
			- `app/jni/runtime/` - the exported NuclearRT runtime sources
			- `app/jni/SDL`, `app/jni/SDL_ttf` - third party sources, cloned by
			  `configure_android.sh`
			- `app/src/main/AndroidManifest.xml` - orientation, icon and activity

			On Windows use `configure_android.bat` and `gradlew.bat` instead of the
			shell scripts.

			## Controls

			The runtime turns touch input into the player one controls:

			- the on-screen D-pad drives the cursor keys,
			- A / B / X / Y map to space, control, shift and enter,
			- Bluetooth and USB controllers keep working alongside the touch pad.
			""");

		SaveFile(Path.Combine(AndroidRoot, "run.sh"), """
			#!/bin/sh
			# Builds and installs the debug APK on the first connected device.
			set -e
			APP_HOME=$(cd "$(dirname "$0")" && pwd)
			cd "$APP_HOME"
			./configure_android.sh
			./gradlew installDebug
			""");
		MakeExecutable(Path.Combine(AndroidRoot, "run.sh"));
	}

	void WriteGitIgnore()
	{
		SaveFile(Path.Combine(AndroidRoot, ".gitignore"), """
			*.iml
			.gradle
			/local.properties
			/.idea
			.DS_Store
			/build
			/captures
			app/build
			app/jni/SDL
			app/jni/runtime
			app/src/main/assets
			""");
	}

	#endregion
}
