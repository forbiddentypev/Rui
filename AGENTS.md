# AGENTS.md
 
# Wryden — Agent Instructions
 
## 1. Project Introduction
 
Wryden is a native, lightweight, modular AI agent written in C++, used primarily through its CLI.
 
Wryden is the agent. Ysolenne, a separate project, is the language model intended to be its brain.
 
| Wryden owns | Ysolenne owns |
| --- | --- |
| Memory, personality, chats | Tensors, neural network, autograd |
| CLI, skills, tools, permissions | Transformer architecture and tokenizer |
| Model interfaces | Training, inference and its API |
 
Do not implement model internals in Wryden.
 
The model runs locally on the phone. The target device is an Honor X7b with 8 GB of RAM and 256 GB of storage, running Android with Termux.
 
All contributors and AI agents must follow these instructions.
 
**These rules are mandatory. They are not suggestions.**
 
Before starting any task, read:
 
1. `AGENTS.md`
2. `Architecture.md`
3. `NewTask.md`
 
Also inspect additional documentation relevant to the assigned task.
 
---
 
## 2. Architecture Compliance
 
`Architecture.md` is the authoritative description of Wryden's architecture.
 
Every implementation must respect:
 
- System responsibilities.
- Subsystem boundaries.
- Directory organisation.
- Umbrella-header conventions.
- PCH requirements.
- CMake target boundaries.
- Dependency direction.
- PascalCase naming.
 
Do not introduce architectural changes merely because another approach seems more convenient.
 
If a genuine architectural change is necessary, explain its justification and document the proposed change before implementing it.
 
### 2.1 Language
 
**Wryden is a C++ project. No Python is to be written for it.**
 
The only exception is code imported within a submodule under `ThirdParty/`.
 
### 2.2 Core Boundaries
 
- Dependencies point one way: `Cli` → `Agent` → modules → `Core`.
- `Core` depends on no other Wryden system. Lower systems never depend on higher ones.
- Only `Models` knows which model is running. Everything else uses its interface.
- No tool may run without passing `Permissions`.
- Chats, memory and model files are user data. They are stored outside the repository and are never committed.
 
### 2.3 Phone Constraints
 
- Keep memory use and build times low.
- Stream model responses and allow them to be cancelled.
- Keep context small. Load memories and skills only when needed.
- Save chats as they progress, because Android may stop the process.
- Validate every tool request produced by a model before acting on it.
 
---
 
## 3. Mandatory Repository Structure
 
```text
Wryden/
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
 
**All project-owned source, headers and tests live under `Code/`.** Only build entry points, project documents, `ThirdParty/` and `Docs/` sit outside it. Never add a system directory to the repository root.

Additional files and subdirectories are permitted when they respect the architecture.
 
`UI` and `Plugins` are future systems. Do not create them until a task calls for them.
 
### 3.1 System Main Folder Rule
 
**NO SOURCE OR HEADER FILES MAY EXIST DIRECTLY INSIDE A SYSTEM DIRECTORY EXCEPT ITS UMBRELLA HEADER.**
 
The systems are `Core`, `Models`, `Agent`, `Chats`, `Memory`, `Personality`, `Permissions`, `Tools`, `Skills` and `Cli`, plus any future system.
 
Valid:
 
```text
Code/Core/Core.h
Code/Core/Errors/Error.h
Code/Core/Errors/Error.cpp
Code/Cli/Application/Main.cpp
```
 
Invalid:
 
```text
Code/Core/Error.h
Code/Core/Error.cpp
Code/Cli/Main.cpp
```
 
`CMakeLists.txt` files are permitted build configuration. `PCH`, `Tests`, `ThirdParty` and `Docs` are not systems and need no umbrella header.
 
---
 
## 4. Umbrella Headers — STRICT
 
Every system exposes exactly one umbrella header at the root of its directory, named after it: `Code/Core/Core.h`, `Code/Models/Models.h`, `Code/Agent/Agent.h`, and so on.

`Code/` is the include root, so include paths do not contain `Code/`.
 
Each umbrella header aggregates its system's public headers.
 
### 4.1 Cross-System Inclusion
 
**Files must never directly include individual headers from another system.** They include that system's umbrella header.
 
Correct:
 
```cpp
#include <PCH/PCH.h>
#include <Core/Core.h>
```
 
Incorrect:
 
```cpp
#include <PCH/PCH.h>
#include <Core/Errors/Error.h>
```
 
An umbrella does not grant permission to break the dependency direction.
 
### 4.2 Same-System Inclusion
 
Direct inclusion between headers of the same system is permitted. Avoid unnecessary dependencies and circular includes.
 
### 4.3 Maintenance
 
Whenever a public header is created, removed or reorganised:
 
1. Update the system umbrella.
2. Verify the include paths.
3. Check for circular dependencies.
4. Test the umbrella independently.
 
Outdated umbrella headers are not acceptable.
 
---
 
## 5. Central Precompiled Header — MANDATORY
 
Wryden uses one central PCH: `Code/PCH/PCH.h`.
 
**No Wryden-owned source or header file may directly include standard C++ library headers. All of them are included through `PCH.h`.**
 
Add headers to the PCH only as the project needs them. Do not create local or subsystem-specific standard-library header collections.
 
### 5.1 Mandatory Inclusion Order
 
Every Wryden-owned `.h` and `.cpp` file follows this order:
 
```cpp
#include <PCH/PCH.h>
 
// Required system umbrellas.
// Explicit headers only within the same system.
 
// Third-party and platform headers.
```
 
A file may omit an include it does not need, but it must not omit the PCH.
 
### 5.2 PCH Configuration
 
CMake must configure the PCH for every Wryden-owned target using `target_precompile_headers`.
 
The PCH must not contain Wryden system headers or replace the umbrella architecture.
 
---
 
## 6. Third-Party Management
 
**All third-party dependencies, vendored repositories and Git submodules are placed inside `ThirdParty/`.**
 
Before introducing a dependency:
 
1. Check whether it already exists or an integration can be reused.
2. Identify its licence and verify compatibility.
3. Document it in `LICENSE`.
4. Integrate it through CMake.
 
Dependency rules:
 
- Do not add a dependency simply because it is convenient.
- Prefer header-only libraries.
- For compiled libraries, prefer prebuilt or system-installed packages over rebuilding them.
- Do not build an entire third-party library from source unless required or explicitly authorised.
- Never copy third-party implementation files into Wryden's system directories.
 
---
 
## 7. CMake Architecture
 
The root `CMakeLists.txt` declares the project, sets the C++ standard and project-wide options, and adds `Code/`.

`Code/CMakeLists.txt` adds each system and `Tests`.
 
Each system has its own `CMakeLists.txt`, which:
 
- Defines one static library named after the system, such as `WrydenCore` or `WrydenModels`.
- Configures include directories and the PCH.
- Links only the targets allowed by the dependency direction.
 
`Code/Cli/CMakeLists.txt` also defines the `Wryden` executable, whose entry point is `Code/Cli/Application/Main.cpp`.
 
Do not switch to shared libraries or runtime module loading without an explicit architectural decision.
 
---
 
## 8. Testing
 
Tests live in `Code/Tests/`, organised in one subdirectory per system.
 
- Tests must not require a running model unless the task is about model integration.
- Use a fake model behind the model interface to test the agent loop.
- Changes affecting the model or performance must also be checked on the phone. If that is not possible, say so.
 
---
 
## 9. PascalCase Naming
 
Use PascalCase for all project-owned directories, source and header files, classes, structures, enumerations, functions and variables.
 
```text
AgentLoop.cpp
ModelClient.h
```
 
```cpp
class ModelClient;
void SendMessage();
```
 
Mandatory filenames and tool conventions remain unchanged, including `main`, `CMakeLists.txt`, `PCH.h`, `README.md`, `AGENTS.md`, `Architecture.md`, `NewTask.md` and `LICENSE`.
 
Never rename third-party files or identifiers to enforce this convention.
 
---
 
## 10. Repository Inspection
 
Before implementing anything, inspect the repository.
 
You must:
 
1. Inspect the directory structure.
2. Inspect relevant source and header files.
3. Read the relevant documentation.
4. Understand existing interfaces and dependencies.
5. Inspect all relevant CMake configuration.
6. Identify existing implementations related to the task.
7. Check the current Git status and branch.
 
Never assume a class, function, feature, or utility does not exist before checking.
 
Do not create duplicate implementations.
 
Do not replace working implementations without a valid reason.
 
---
 
## 11. Code Reuse and Implementation Discipline
 
Follow these rules:
 
- Reuse existing implementations whenever appropriate.
- Extend existing functionality instead of duplicating it.
- Avoid unnecessary abstractions.
- Avoid speculative systems.
- Do not introduce dependencies without justification.
- Do not create unnecessary files.
- Preserve existing coding conventions.
- Keep classes and functions focused.
- Avoid circular dependencies.
- Keep implementation lightweight.
- Respect the system that owns each responsibility.
- Do not bypass umbrella headers.
- Do not bypass the central PCH.
 
Do not rewrite an entire subsystem to implement a small feature.
 
Only modify what is necessary to complete the assigned task.
 
---
 
## 12. Task Scope
 
`NewTask.md` defines the currently assigned task.
 
You must:
 
1. Read the entire task specification.
2. Identify its objectives.
3. Understand its scope.
4. Identify required deliverables.
5. Identify acceptance criteria.
6. Inspect relevant existing code.
7. Implement only what the task requires.
 
Do not silently expand the task.
 
Do not skip required deliverables.
 
Do not overwrite `NewTask.md` unless explicitly instructed.
 
If the task is incomplete, contradictory, or architecturally impossible, explain the issue before proceeding.
 
---
 
## 13. Git Branching and Contribution Workflow
 
**Every task must be completed in its own separate Git branch.**
 
Never implement a task directly on `main`.
 
### 13.1 Starting a Task
 
Before making changes:
 
1. Inspect `git status`.
2. Ensure the working tree is clean.
3. Switch to the latest `main`.
4. Fetch the latest remote changes.
5. Synchronise local `main` with `origin/main`.
6. Create a descriptive branch of your choice.
 
Example:
 
```bash
git switch main
git fetch origin
git pull --ff-only origin main
git switch -c feature/descriptive-name
```
 
### 13.2 During Implementation
 
- Commit changes regularly.
- Use meaningful commit messages.
- Keep commits focused.
- Push the working branch to GitHub regularly.
- Do not accumulate the entire task into one unexplained commit.
 
Agents have permission to push to GitHub.
 
Never force-push shared branches or rewrite shared history without explicit authorisation.
 
### 13.3 Testing and Stability
 
Before merging:
 
1. Build the affected targets.
2. Run relevant tests.
3. Verify implemented functionality.
4. Check compilation errors and warnings.
5. Inspect the final diff.
6. Check for unrelated modifications.
7. Verify directory organisation.
8. Verify umbrella headers.
9. Verify PCH usage.
10. Verify cross-system inclusion rules.
11. Verify CMake target relationships.
12. Ensure acceptance criteria are satisfied.
 
Do not claim tests passed if they were not executed.
 
Clearly report anything that could not be tested.
 
### 13.4 Merging
 
After successful implementation and verification:
 
1. Push the completed branch.
2. Synchronise `main` with the latest remote state.
3. Merge the completed branch into `main`.
4. Resolve conflicts carefully.
5. Verify the merged result.
6. Push the updated `main` to GitHub.
7. Delete the completed branch locally and remotely.
 
Never merge untested or unstable work.
 
Never delete a branch if the merge has failed or the result has not been verified.
 
### 13.5 Final Repository State
 
After a successful task:
 
```text
main
```
 
The working tree must be clean.
 
The task branch must no longer exist locally or remotely.
 
The final checkout must be on `main`, synchronised with `origin/main`.
 
---
 
## 14. Commit Requirements and Final Report
 
Commit changes regularly throughout development.
 
Use meaningful messages such as:
 
```text
feat(core): introduce application lifecycle
feat(agent): add conversation loop
fix(build): resolve compiler discovery
refactor(cli): separate command handling
test(core): add error type tests
```
 
The final merge commit must contain a comprehensive report of the completed task.
 
If the merge strategy does not create a merge commit, create an appropriate final documentation/report commit on `main`.
 
The report must contain:
 
- Task name.
- Implementation summary.
- What was completed.
- Important technical and architectural decisions.
- Every file created.
- Every file modified.
- Every file deleted.
- Tests performed and actual results.
- Build results.
- Known limitations.
- Unfinished work.
 
The report must accurately describe the actual merged changes.
 
Provide a final response summarising the task and linking to the relevant commit or pull request when available.
 
---
 
## 15. Third-Party Dependencies and Licensing
 
**Every third-party or externally sourced component introduced into Wryden must be documented in the root `LICENSE` file.**
 
This includes:
 
- External libraries.
- Cloned repositories.
- Git submodules.
- Copied or adapted source code.
- Third-party code snippets.
- External tools or bundled components.
- Other externally sourced assets or implementations.
 
For every applicable component, document:
 
1. Component name.
2. Version or commit reference.
3. Original author or copyright holder.
4. Original source or repository URL.
5. Applicable licence.
6. Required copyright and licence notices.
7. Modifications made, if applicable.
8. Redistribution conditions and restrictions.
 
Preserve required original licence texts and notices.
 
Do not assume publicly available code is free to copy.
 
Do not introduce components with incompatible or unclear licensing without investigation.
 
**Documentation does not replace permission to use third-party software.**
 
---
 
## 16. Quality and Maintenance
 
Every contribution must prioritise:
 
- Correctness.
- Maintainability.
- Architectural consistency.
- Readability.
- Lightweight implementation.
- Clear ownership.
- Appropriate testing.
- Long-term stability.
 
Do not invent functionality that already exists.
 
Do not implement features outside the assigned scope.
 
Do not leave the repository in a broken or undocumented state.
 
---
 
## 17. Completion Requirements
 
A task is not complete until:
 
- [ ] All task requirements are fulfilled.
- [ ] Architecture.md is respected.
- [ ] All files follow the directory rules.
- [ ] No forbidden files exist in system main directories.
- [ ] All umbrella headers are updated.
- [ ] Cross-system includes use umbrella headers exclusively.
- [ ] All Wryden-owned source and header files use the PCH.
- [ ] No direct standard-library includes exist outside PCH.h.
- [ ] No Python has been written for Wryden.
- [ ] Dependency direction and CMake targets are correct.
- [ ] Tools cannot bypass Permissions.
- [ ] No user data or model files are committed.
- [ ] Third-party dependencies are in ThirdParty/.
- [ ] All project-owned code is under `Code/`.
- [ ] Third-party licensing is documented.
- [ ] PascalCase naming is respected.
- [ ] Existing functionality has been reused where appropriate.
- [ ] No unnecessary duplication has been introduced.
- [ ] Relevant builds and tests have passed.
- [ ] Changes have been committed regularly.
- [ ] The task branch has been pushed.
- [ ] The task has been merged into main.
- [ ] The merge has been verified.
- [ ] The task branch has been deleted locally and remotely.
- [ ] The final report has been committed.
- [ ] The working tree is clean.
- [ ] The final checkout is main.
 
**The final repository must be stable, clean, and ready for the next task.**
 
These instructions apply to every agent and every contribution, without exception.
