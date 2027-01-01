# Distribution Architecture

## Linux

Flatpak application ID: `com.artnae.wryden`

Storage is supplied through XDG conventions. Configuration belongs under the
XDG config root, persistent data under the XDG data root, and cache under the XDG
cache root. Each root ends in `wryden` for Wryden-owned files.

Model weights are not bundled in the executable or default installer. Packaging
must grant only the filesystem and network permissions needed for model
management and llama.cpp communication.

## Android

Android package: `com.artnae.wryden`

The Android Qt target is `WrydenEditor` and the APK uses the arm64-v8a ABI only.
The package source directory is `Code/Editor/Android/`. Qt deploy tooling packages
the QML modules, Qt plugins and native Qt libraries. The package contains no model
weights or llama.cpp binaries.

On Android, `WrydenEditorBridge` resolves private application directories with
`QStandardPaths` and passes them to `DataDirectory` through
`WRYDEN_ANDROID_CONFIG`, `WRYDEN_ANDROID_FILES` and `WRYDEN_ANDROID_CACHE`.
Configuration, chats, memories, projects, skills and cache data remain in
app-private storage. Core does not construct or assume Android paths itself.

The Editor connects only to `http://127.0.0.1:8080`. Android network policy permits
cleartext HTTP only for loopback addresses; no LAN host or other cleartext domain is
enabled. Only the `INTERNET` permission is declared. No external-storage or
microphone permission is requested.

Model weights and the llama.cpp server remain outside the APK. The application
integrates through `WrydenApplication` and has no CLI dependency.
