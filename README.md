# Wryden
Wryden is an extensible AI agent developed by Artnae, powered by the Artnae foundation models. It integrates intelligence, memory, tools, and skills to understand context, assist users, and execute tasks.

## Build

Requires CMake 3.20 or later and a C++20 compiler. In Termux: `pkg install git cmake clang make`.

```bash
cmake -S . -B build
cmake --build build -j2
ctest --test-dir build --output-on-failure
./build/bin/Wryden
```

## Native graphical Editor

The Qt 6 Editor target is optional when configuring the project:

```bash
cmake -S . -B build-editor -DWrydenBuildEditor=ON
cmake --build build-editor --target WrydenEditor
./build-editor/bin/WrydenEditor
```

Required Qt 6 modules are `Core`, `Gui`, `Quick` and `QuickControls2`. They are not
vendored or bundled. If Qt 6 is unavailable, configure with
`-DWrydenBuildEditor=OFF`; the CLI and backend tests remain available.

See [Docs/AndroidBuild.md](Docs/AndroidBuild.md) for the arm64-v8a Android APK,
signing and Honor X7b installation workflow.

## Chat with a local model

Wryden talks to a llama.cpp server. In Termux, install it with `pkg install llama-cpp`, then start it with a GGUF model you have downloaded:

```bash
llama-server -m model.gguf -c 4096
```

In a second Termux session, run `./build/bin/Wryden`. Use `--url` if the server is not at `http://127.0.0.1:8080`. Ctrl+C stops a reply.

## The screen

In a terminal, Wryden shows a responsive Soft Tech dashboard. Set `WRYDEN_USER` to choose the name in the greeting, and `NO_COLOR` to turn colours off. During model requests, one right-aligned activity indicator appears above the input box only while the model is thinking, briefly switches to `Receiving response` at the first token, and clears the transient prompt panel before response text streams. `/status` shows a transient indicator during its live model check. Resizing the terminal redraws the dashboard and input at the new width. Set `WRYDEN_REDUCED_MOTION=1` or `NO_MOTION=1` to reduce motion, and `WRYDEN_NO_UNICODE=1` or `NO_UNICODE=1` to force ASCII symbols. Piped input and output stay plain text.

| Key | Behaviour |
| --- | --- |
| Tab | Complete a command. |
| Up / Down | Recall earlier input. |
| Ctrl+C | Clear the input line, or stop a reply. |
| Ctrl+D | Clear the screen. |

`/status` shows the home screen again with current values. `/exit` leaves Wryden. `/mem`, `/plan`, `/code`, `/game`, `/sm`, `/cf`, `/cr`, `/gi` and `/Mix` are not built yet.

## Saved chats

Wryden saves conversations as they progress, so they survive restart. Messages are stored one per line in `$WRYDEN_HOME/Chats/<id>.jsonl`. If `WRYDEN_HOME` is not set, Wryden uses `$HOME/.wryden`. Both the data directory and the chat files are readable only by your user account. If neither `WRYDEN_HOME` nor `HOME` is available, Wryden reports an error instead of writing into the current folder.

| Command | Behaviour |
| --- | --- |
| `/new` | Start a new chat. The previous one stays saved. |
| `/clear` | Same as `/new`. |
| `/chats` | List saved chats, newest first, with a number, date and first message. |
| `/open <number>` | Open a chat from the last `/chats` list and show its messages. |
| `/delete <number>` | Ask `y/N`, then delete that chat. Only `y` confirms. |

Wryden starts each run with a new chat. A chat with no messages does not create a file. Unanswered questions are dropped when a chat is loaded.
