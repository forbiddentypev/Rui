# Wryden Android Build

## Purpose

This guide builds the existing Qt 6 `WrydenEditor` as an arm64-v8a APK. It does not
build or bundle llama.cpp or GGUF model weights.

## Fedora host prerequisites

Install a Qt for Android release containing the `android_arm64_v8a` kit and matching
Qt host tools. The host must also provide:

- Android SDK Platform and Platform Tools
- Android SDK Build Tools
- Android NDK supplied by the selected Qt release
- JDK and Gradle versions required by that Qt release
- CMake 3.20 or newer
- Ninja

Use Qt's `qt-cmake` wrapper from the Android arm64-v8a kit, not the Fedora desktop
`cmake`/Qt installation. Do not mix the Qt Android libraries, host tools, NDK and
Android SDK from arbitrary releases.

## Current repository baseline

The desktop development kit currently present on this Fedora host is Qt 6.10.3 with
CMake 3.31.10 and OpenJDK 25.0.2. It is a desktop kit; no Qt for Android arm64 kit,
Android SDK/NDK or `adb` was present during repository preparation. Those components
must be installed before an APK can be produced.

The exact Qt Android SDK, Android SDK platform/build-tools, NDK, JDK and Gradle
versions must be recorded here after they are actually used for the release build.
Do not substitute release build results for a host-only desktop build.

## Android configuration

The target uses:

- Package ID: `com.artnae.wryden`
- Display name: `Wryden`
- Organization: `Artnae`
- Version name: CMake project version (`0.1.0`)
- Initial version code: `1`
- ABI: `arm64-v8a`
- Minimum SDK: `28`
- Target SDK: `35`
- Minimum device: Android 14 for the Honor X7b release

The minimum SDK is API 28 for broad Qt compatibility while target SDK 35 matches a
current Android release and Android 14 API 34. Confirm the selected Qt release's
official Android support matrix before changing these values. The exact phone ABI
and SDK level must be checked with `adb` before release sign-off.

## Configure and build

Set environment variables to paths under your local account. Do not commit the
values. Example:

```bash
export QT_ANDROID_ARM64_ROOT="$HOME/Qt/6.10.3/android_arm64_v8a"
export ANDROID_SDK_ROOT="$HOME/Android/Sdk"
export ANDROID_NDK_ROOT="$ANDROID_SDK_ROOT/ndk/<matching-ndk-version>"
export JAVA_HOME="/path/to/matching-jdk"
export PATH="$JAVA_HOME/bin:$PATH"
```

Configure and build the target:

```bash
"$QT_ANDROID_ARM64_ROOT/bin/qt-cmake" \
  -G Ninja \
  -S . \
  -B build-android \
  -DCMAKE_BUILD_TYPE=Release \
  -DWrydenBuildTests=OFF \
  -DWrydenBuildEditor=ON \
  -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" \
  -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT"

cmake --build build-android --target WrydenEditor -j2
cmake --build build-android --target apk
```

The Qt target property forces `arm64-v8a`. The generated release APK and Gradle
project are build products only. Do not commit `build-android/`.

## Signing

No release keystore is included in the repository. For a development build, use the
Qt/Gradle-generated development signing setup if the build tooling provides one, and
label the artifact as development-signed.

For a permanent production identity, create or supply a release keystore outside the
repository:

```bash
keytool -genkeypair \
  -v \
  -keystore "$HOME/.keystore/wryden-release.jks" \
  -alias wryden \
  -keyalg RSA \
  -keysize 4096 \
  -validity 10000
```

Configure signing through Qt Creator or the generated Gradle project using the
keystore path and alias. Keep passwords and the keystore outside Git and shell history.
Do not print secrets in build logs.

Until a release keystore is supplied and verified, do not describe the APK as
release-signed or production-signed.

## Output and checksum

Copy the packaged APK only after inspecting the generated build output:

```bash
mkdir -p dist/android
cp build-android/android-build/build/outputs/apk/release/android-build-release.apk \
  dist/android/Wryden-0.1.0-arm64-v8a-release.apk
sha256sum dist/android/Wryden-0.1.0-arm64-v8a-release.apk \
  > dist/android/Wryden-0.1.0-arm64-v8a-release.apk.sha256
```

The exact Gradle output filename can vary by Qt/Gradle version. Inspect
`build-android/android-build/build/outputs/apk/` and copy the actual release APK.
Neither `dist/android/` nor signing secrets should be committed.

## Package inspection

```bash
"$ANDROID_SDK_ROOT/build-tools/<build-tools-version>/aapt" dump badging <apk>
"$ANDROID_SDK_ROOT/build-tools/<build-tools-version>/aapt" list -a <apk>
"$ANDROID_SDK_ROOT/build-tools/<build-tools-version>/apksigner" verify --verbose --print-certs <apk>
```

Confirm package `com.artnae.wryden`, ABI `arm64-v8a`, release build type and a valid
signature. Use `unzip -l <apk>` to confirm Qt libraries, platform plugins, QML modules
and Wryden resources are present.

## Install and run on Honor X7b

```bash
"$ANDROID_SDK_ROOT/platform-tools/adb" devices
"$ANDROID_SDK_ROOT/platform-tools/adb" shell getprop ro.product.cpu.abi
"$ANDROID_SDK_ROOT/platform-tools/adb" shell getprop ro.build.version.sdk
"$ANDROID_SDK_ROOT/platform-tools/adb" install -r <apk>
"$ANDROID_SDK_ROOT/platform-tools/adb" shell monkey -p com.artnae.wryden -c android.intent.category.LAUNCHER 1
"$ANDROID_SDK_ROOT/platform-tools/adb" logcat -c
"$ANDROID_SDK_ROOT/platform-tools/adb" logcat | grep -iE 'Wryden|qt|qml|std'
```

Verify with `adb shell dumpsys package com.artnae.wryden` that private storage,
permissions and package identity match the manifest. No external-storage or microphone
permission should be listed.

## Private storage

The bridge uses `QStandardPaths` on Android:

- `AppConfigLocation` for configuration
- `AppDataLocation` for persistent Wryden data
- `CacheLocation` for temporary and index data

Verify the resolved paths through app logs or Android private app storage. They should
be under `/data/user/0/com.artnae.wryden/` and must persist across relaunch and
upgrade. User data is not stored in public shared storage.

## Local llama.cpp server

Start llama.cpp only on the phone so the loopback address refers to the Android
device:

```bash
llama-server -m /private/path/to/model.gguf -c 4096 --host 127.0.0.1 --port 8080
```

Do not add LAN hostnames or remote endpoints to work around loopback connectivity.
The APK permits cleartext traffic only for `127.0.0.1` and `localhost`.

Test launch, navigation, touch input, keyboard, background/foreground, cancellation,
streaming, chat persistence and unavailable-server behavior. Stop the server and send
a message to confirm a recoverable error.

## Desktop and CLI regression

```bash
cmake -S . -B build-editor -DWrydenBuildEditor=ON
cmake --build build-editor -j2
ctest --test-dir build-editor --output-on-failure

cmake -S . -B build-termux \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DWrydenBuildTests=OFF \
  -DWrydenBuildEditor=OFF
cmake --build build-termux -j2
```

## Troubleshooting

- Missing QML imports: inspect `Engine` startup logs and package the actual module
  imports discovered by Qt deploy.
- Missing Qt plugins: verify the Android kit configuration and rerun the `apk` target.
- ABI mismatch: use an arm64-v8a Qt kit and `QT_ANDROID_ABIS=arm64-v8a`.
- SDK/NDK mismatch: use the NDK and SDK platform versions officially supported by the
  selected Qt release.
- Signing failure: verify alias, key, password, build-tools and Gradle signing setup.
- Loopback connection failure: confirm the server listens on the phone's loopback
  interface and package logs show no cleartext-policy denial.
