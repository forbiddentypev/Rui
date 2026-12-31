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

The NDK integration must pass private application storage roots into Wryden:
files for persistent data, configuration for settings and cache for temporary data.
The Core must not construct or assume Android paths itself.

Model weights and other large assets remain separate from the APK. The application
can be integrated through `WrydenApplication` and JNI or another NDK-facing bridge
without a CLI dependency.
