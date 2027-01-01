# Wryden Android APK Task Report

## Task

Build and package the existing Qt 6 Wryden Editor for Android as an arm64-v8a
release APK.

## Implementation summary

Added Android package configuration for `com.artnae.wryden`, a narrow cleartext
network policy for loopback llama.cpp access, private-app-storage resolution in
the existing Editor bridge, launcher icons derived from the Wryden emblem, and
Fedora build/sign/install documentation.

The existing `WrydenEditor`, `WrydenEditorBridge`, `WrydenApplication` and C++
backend remain in place. No CLI or backend duplication was introduced.

## Android configuration

- Package ID: `com.artnae.wryden`
- ABI: `arm64-v8a`
- Minimum SDK: 28
- Target SDK: 35
- Project version: `0.1.0`
- Initial version code: `1`
- Model endpoint: `http://127.0.0.1:8080`

## Toolchain results

- Host Qt desktop version: 6.10.3
- Host CMake: 3.31.10
- Host JDK: OpenJDK 25.0.2
- Qt for Android version: not installed or used
- Android SDK platform/build-tools: not installed or used
- Android NDK: not installed or used
- Gradle: not used
- Android SDK device tooling (`adb`): not available

Qt for Android, Android SDK/NDK and Gradle exact release versions could not be
selected or recorded because the required matching toolchain was absent from the
build host.

## APK and signing results

No APK was produced. No development or release signing key was used or created.
No APK checksum exists. A final release APK and device install remain blocked on
installation of an official matching Qt for Android/Android SDK/NDK/JDK/Gradle
toolchain and, for production signing, a supplied release keystore.

## Device verification

Honor X7b device verification was not performed because `adb` and a connected
Android release toolchain were unavailable. The Editor launch, QML loading,
touch/IME behavior, private-storage persistence, llama.cpp streaming,
cancellation and unavailable-server behavior are therefore unverified on-device.

## Build and test results

Desktop build and tests:

```text
cmake -S . -B build-editor -DWrydenBuildEditor=ON -DWrydenBuildTests=ON
cmake --build build-editor -j2
ctest --test-dir build-editor --output-on-failure
```

Result: `WrydenEditor` built successfully. All 6 test suites passed.

CLI-only build:

```text
cmake -S . -B build-termux -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DWrydenBuildTests=OFF \
  -DWrydenBuildEditor=OFF
cmake --build build-termux -j2
```

Result: `Wryden` built successfully.

Focused storage test:

```text
cmake --build build-editor --target WrydenCoreTests -j2
ctest --test-dir build-editor -R CoreTests --output-on-failure
```

Result: passed.

## Files created

- `Code/Editor/Android/AndroidManifest.xml`
- `Code/Editor/Android/res/mipmap-mdpi/ic_launcher.png`
- `Code/Editor/Android/res/mipmap-hdpi/ic_launcher.png`
- `Code/Editor/Android/res/mipmap-xhdpi/ic_launcher.png`
- `Code/Editor/Android/res/mipmap-xxhdpi/ic_launcher.png`
- `Code/Editor/Android/res/mipmap-xxxhdpi/ic_launcher.png`
- `Code/Editor/Android/res/xml/network_security_config.xml`
- `Docs/AndroidBuild.md`
- `Docs/AndroidReleaseReport.md`

## Files modified

- `Code/Editor/Bridge/WrydenEditorBridge.cpp`
- `Code/Editor/CMakeLists.txt`
- `Code/Tests/Core/DataDirectoryTests.cpp`
- `Docs/Distribution.md`
- `README.md`

## Files deleted

None.

## Architectural decisions

- Android private directories are supplied by Qt `QStandardPaths` to the existing
  `DataDirectory` contract; no backend system depends on Qt.
- The only network exception is loopback HTTP for `127.0.0.1` and `localhost`.
- The package requests only `INTERNET`; no external storage or microphone
  permissions are declared.
- Qt deployment owns collection of Qt libraries, plugins and QML resources.
- Desktop and CLI configurations remain independent of Android SDK variables.

## Known limitations

- A matching Qt for Android arm64 kit, Android SDK/NDK, Gradle/JDK combination,
  signing keystore and Honor X7b are required to finish the release.
- The exact Android versions and signature verification cannot be reported until
  those components are available and used.
