# Rui Architecture
 
## 1. Introduction
 
Rui is a native, lightweight, modular AI agent written in C++ and used primarily through its CLI.
 
Rui is the agent. A language model is its brain. Ysolenne, a separate project, is intended to be that model, but Rui works with any model that has an adapter.
 
The project prioritises:
 
- Lightweight implementation.
- Clear system responsibilities.
- Modular architecture.
- Maintainability.
- Reusable components.
- Well-defined public interfaces.
- Extensibility without unnecessary complexity.
 
Each system is compiled into its own static library. They are linked into one executable.
 
The target device is an Honor X7b (8 GB RAM, 256 GB storage) running Android with Termux. The model runs locally on the phone.
 
---
 
## 2. Repository Structure
 
```text
Rui/
├── CMakeLists.txt
├── AGENTS.md
├── Architecture.md
├── NewTask.md
├── README.md
├── LICENSE
├── Code/              All project-owned code
│   ├── CMakeLists.txt
│   ├── PCH/           Precompiled header
│   ├── Core/          Errors, Config, Log, Messages
│   ├── Models/        Interface, LlamaCpp, Ysolenne
│   ├── Agent/         Main loop, context
│   ├── Chats/
│   ├── Memory/
│   ├── Personality/
│   ├── Permissions/
│   ├── Tools/
│   ├── Skills/
│   ├── Cli/           Commands, rendering
│   └── Tests/
├── ThirdParty/        Third-party code
└── Docs/              Further documentation
```
 
This is the authoritative top-level organisation.

| File / Directory | Responsibility |
|---|---|
| AGENTS.md | Mandatory contributor and agent instructions. |
| Architecture.md | Authoritative architecture documentation. |
| NewTask.md | Current task specification. |
| README.md | Introduction and usage. |
| LICENSE | Project and third-party licensing. |
| CMakeLists.txt | Root build configuration. |
| Code/ | All project-owned source, headers and tests. |
| ThirdParty/ | Third-party dependencies and submodules. |
| Docs/ | Further documentation. |

Inside `Code/`, `PCH/` holds the central precompiled header and `Tests/` the automated tests. The remaining directories are Rui's systems.

The root holds no source or header files.

### 2.1 Migration Status

The code has not been moved to this layout yet. Until it is, the files are at their old root paths. The move must not change behaviour.

1. Move `PCH/`, `Tests/` and the ten system directories into `Code/` with `git mv`, so history is kept.
2. Rename `External/` to `ThirdParty/` and `Documentation/` to `Docs/`.
3. Keep `project`, the C++ settings, options, `RuiBuildOptions` and `RuiConfigureTarget` in the root `CMakeLists.txt`, then `add_subdirectory(Code)`.
4. Add `Code/CMakeLists.txt` to add the systems and, when `RuiBuildTests` is on, `Tests`. Keep `enable_testing()` in the root file, so `ctest` still works from the build directory.
5. Change the include root and the PCH path from `${PROJECT_SOURCE_DIR}` to `${PROJECT_SOURCE_DIR}/Code`.
6. Change `External` to `ThirdParty` in the Models, Chats and Tests CMake files, and in the notice paths in `LICENSE`.
7. Build from a clean directory and run all tests.

`#include` lines do not change, because `Code/` becomes the include root. Remove this section when the move is complete.

---

## 3. Systems and Responsibilities
 
Every system has subsystem directories and one umbrella header. No other source or header file sits directly in a system directory.
 
### 3.1 Core
 
**Purpose:** Fundamental infrastructure used by every system.
 
```text
Core/
├── Errors/
├── Config/
├── Log/
├── Messages/
└── Core.h
```
 
| Subsystem | Responsibility |
|---|---|
| Errors | Error and result types. |
| Config | Settings and user data paths. |
| Log | Logging. |
| Messages | Shared types for messages, tool requests and tool results. |
 
### 3.2 Models
 
**Purpose:** Connect Rui to language models. Only this system knows which model is running.
 
```text
Models/
├── Interface/
├── LlamaCpp/
├── Ysolenne/
└── Models.h
```
 
| Subsystem | Responsibility |
|---|---|
| Interface | The model contract: generate, stream, cancel, report limits and capabilities. |
| LlamaCpp | Adapter for a local llama.cpp server. |
| Ysolenne | Adapter for the Ysolenne HTTP API. |
 
Adapters talk to a local server. Rui does not link model code into its executable.
 
### 3.3 Agent
 
**Purpose:** Run the conversation and decide what happens next.
 
```text
Agent/
├── Loop/
├── Context/
└── Agent.h
```
 
| Subsystem | Responsibility |
|---|---|
| Loop | Send input to the model, handle tool requests and return replies. |
| Context | Assemble personality, memory, skills and history within the model's limit. |
 
### 3.4 Chats
 
**Purpose:** Store conversations.
 
```text
Chats/
├── Sessions/
├── Storage/
└── Chats.h
```
 
| Subsystem | Responsibility |
|---|---|
| Sessions | Create, resume, list and delete chats. |
| Storage | Save messages as they arrive. |
 
### 3.5 Memory
 
**Purpose:** Keep what Rui should remember across chats.
 
```text
Memory/
├── Storage/
├── Retrieval/
└── Memory.h
```
 
| Subsystem | Responsibility |
|---|---|
| Storage | Add, update and delete memories. |
| Retrieval | Select the memories relevant to a request. |
 
### 3.6 Personality
 
**Purpose:** Define how Rui behaves and speaks.
 
```text
Personality/
├── Profiles/
└── Personality.h
```
 
| Subsystem | Responsibility |
|---|---|
| Profiles | Load and select personality profiles. |
 
### 3.7 Permissions
 
**Purpose:** Decide what Rui is allowed to do.
 
```text
Permissions/
├── Policy/
├── Approval/
└── Permissions.h
```
 
| Subsystem | Responsibility |
|---|---|
| Policy | Rules that allow, deny or require approval. |
| Approval | The contract for asking the user. `Cli` implements it. |
 
Anything not explicitly allowed requires approval.
 
### 3.8 Tools
 
**Purpose:** Let Rui act.
 
```text
Tools/
├── Registry/
├── Execution/
├── BuiltIn/
└── Tools.h
```
 
| Subsystem | Responsibility |
|---|---|
| Registry | Register and describe tools. |
| Execution | Validate requests, check permission and run tools. |
| BuiltIn | Tools shipped with Rui. |
 
Image generation, voice and other tools are added under this system. `Execution` is the only way to run a tool.
 
### 3.9 Skills
 
**Purpose:** Reusable instructions for particular tasks.
 
```text
Skills/
├── Registry/
├── Loader/
└── Skills.h
```
 
| Subsystem | Responsibility |
|---|---|
| Registry | Discover available skills. |
| Loader | Load a skill's instructions when needed. |
 
### 3.10 Cli
 
**Purpose:** The user's interface to Rui.
 
```text
Cli/
├── Application/
├── Commands/
├── Input/
├── Rendering/
└── Cli.h
```
 
| Subsystem | Responsibility |
|---|---|
| Application | Entry point, startup, shutdown and wiring systems together. |
| Commands | CLI commands. |
| Input | Reading input and handling cancellation. |
| Rendering | Streaming replies, approval prompts and status. |
 
`Cli` presents functionality owned by other systems. It does not take over their responsibilities.
 
---
 
## 4. Dependency Direction
 
| System | May depend on |
|---|---|
| Core | No Rui system |
| Models, Chats, Memory, Personality, Permissions, Skills | Core |
| Tools | Core, Permissions |
| Agent | All of the above |
| Cli | Agent and all of the above |
 
Dependencies never point the other way. Where a lower system must call upwards, as with approval prompts or streamed text, it defines an interface or callback and the higher system supplies it.
 
---
 
## 5. Request Flow
 
1. `Cli` reads the user's input.
2. `Agent` builds the context from personality, memory, skills and chat history.
3. `Models` sends it to the model and streams the reply.
4. If the model requests a tool, `Tools` validates it and checks `Permissions`.
5. The result returns to the model, until it gives a final reply. The number of steps is limited.
6. `Chats` saves each message as it arrives.
 
---
 
## 6. Precompiled Header
 
Location: `Code/PCH/PCH.h`.
 
Every Rui-owned `.h` and `.cpp` file includes it first. No standard C++ library header is included anywhere else. It contains no Rui headers and no third-party headers.
 
```cpp
#include <PCH/PCH.h>
#include <Core/Core.h>
```
 
CMake configures it with `target_precompile_headers` for every Rui-owned target.
 
---
 
## 7. Umbrella Headers
 
Each system exposes one umbrella header, such as `Code/Core/Core.h` or `Code/Tools/Tools.h`, which aggregates its public headers. `Code/` is the include root, so they are included as `<Core/Core.h>` and `<Tools/Tools.h>`.
 
- Cross-system includes use the umbrella header only.
- Same-system headers may be included directly.
- Umbrella headers are updated whenever public headers change.
 
---
 
## 8. Build Architecture
 
```text
CMakeLists.txt
└── Code/CMakeLists.txt
    ├── Core/CMakeLists.txt         RuiCore
    ├── Models/CMakeLists.txt       RuiModels
    ├── Chats/CMakeLists.txt        RuiChats
    ├── Memory/CMakeLists.txt       RuiMemory
    ├── Personality/CMakeLists.txt  RuiPersonality
    ├── Permissions/CMakeLists.txt  RuiPermissions
    ├── Skills/CMakeLists.txt       RuiSkills
    ├── Tools/CMakeLists.txt        RuiTools
    ├── Agent/CMakeLists.txt        RuiAgent
    ├── Cli/CMakeLists.txt          RuiCli and Rui
    └── Tests/CMakeLists.txt        Test executables
```
 
The root file sets the project, C++ standard and global options, and adds `Code/`, which adds each directory.
 
`Rui` is the executable, built from `Code/Cli/Application/Main.cpp` and linked against `RuiCli`. `Main.cpp` is not part of the `RuiCli` library.
 
---
 
## 9. User Data
 
Settings, chats, memories, personality profiles, user skills and model files are stored outside the repository, in a user data directory set through `Core/Config`.
 
---
 
## 10. Third-Party Dependencies
 
All third-party code resides in `ThirdParty/` and is documented in `LICENSE` with its origin, version, licence and notices.
 
Prefer header-only libraries, then prebuilt or system-installed packages. Do not build large libraries from source without explicit authorisation. See `AGENTS.md` for the full rules.
 
---
 
## 11. Naming Convention
 
Rui uses PascalCase for project-owned directories, files and identifiers. Tool-required names and third-party code keep their own conventions.
 
---
 
## 12. Architectural Evolution
 
- `UI` and `Plugins` are future systems. They are added only when a task requires them.
- New systems follow the same directory, umbrella, PCH and naming rules.
- Rui evolves through practical implementation, not speculative infrastructure.
 
