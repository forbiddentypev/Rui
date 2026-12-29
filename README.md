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

## Chat with a local model

Rui talks to a llama.cpp server. In Termux, install it with `pkg install llama-cpp`, then start it with a GGUF model you have downloaded:

```bash
llama-server -m model.gguf -c 4096
```

In a second Termux session, run `./build/bin/Rui`. Use `--url` if the server is not at `http://127.0.0.1:8080`. Ctrl+C stops a reply.

Chats are not saved yet.
