# Rui
Rui is an extensible AI agent developed by Artnae, powered by the Artnae foundation models. It integrates intelligence, memory, tools, and skills to understand context, assist users, and execute tasks.


## Build

Requires CMake 3.20 or later and a C++20 compiler. In Termux: `pkg install git cmake clang make`.

```bash
cmake -S . -B build
cmake --build build -j2
ctest --test-dir build --output-on-failure
./build/bin/Rui
```
