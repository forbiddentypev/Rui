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

## The screen

In a terminal, Rui shows its home screen and a boxed input line. The full layout needs 128 columns; narrower terminals get a stacked layout. Set `RUI_USER` to choose the name in the greeting, and `NO_COLOR` to turn colours off. Piped input and output stay plain text.

| Key | Behaviour |
| --- | --- |
| Tab | Complete a command. |
| Up / Down | Recall earlier input. |
| Ctrl+C | Clear the input line, or stop a reply. |
| Ctrl+D | Clear the screen. |

`/status` shows the home screen again with current values. `/exit` leaves Rui. `/mem`, `/plan`, `/code`, `/game`, `/sm`, `/cf`, `/cr`, `/gi` and `/Mix` are not built yet.

## Saved chats

Rui saves conversations as they progress, so they survive restart. Messages are stored one per line in `$RUI_HOME/Chats/<id>.jsonl`. If `RUI_HOME` is not set, Rui uses `$HOME/.rui`. Both the data directory and the chat files are readable only by your user account. If neither `RUI_HOME` nor `HOME` is available, Rui reports an error instead of writing into the current folder.

| Command | Behaviour |
| --- | --- |
| `/new` | Start a new chat. The previous one stays saved. |
| `/clear` | Same as `/new`. |
| `/chats` | List saved chats, newest first, with a number, date and first message. |
| `/open <number>` | Open a chat from the last `/chats` list and show its messages. |
| `/delete <number>` | Ask `y/N`, then delete that chat. Only `y` confirms. |

Rui starts each run with a new chat. A chat with no messages does not create a file. Unanswered questions are dropped when a chat is loaded.
