# md2cards (C++20 / Qt 6)

A lightweight Markdown-to-flashcard generator and desktop study viewer built with **C++20** and **Qt 6** (`Qt6::Core`, `Qt6::Test`, and `Qt6::Widgets`), developed using an AI coding agent workflow.

## What It Does
- **Parses Markdown Notes:** Recursively scans a folder of `.md` files and turns every `## Question` heading into a flashcard question and the text below it into the answer.
- **Cleans & Deduplicates:** Skips headings with empty answers and removes duplicate questions (case-insensitive).
- **CLI JSON Exporter (`md2cards`):** Exports flashcards into a formatted JSON deck (`cards.json`).
- **Qt Desktop Study Viewer (`md2cards_gui`):** Opens any folder of Markdown notes and lets you quiz yourself with **Show Answer**, **Previous**, and **Next**.
- **Automated Unit Tests (`tst_CardParser`):** Includes 31 data-driven `QTest` test cases covering parsing, trimming, deduplication, and directory scanning.

## Project Structure
- `SPEC.md` — Functional specification & parsing rules
- `AGENTS.md` — Build rules & conventions for AI coding agents
- `CMakeLists.txt` — CMake build configuration (Qt 6 + CTest)
- `sample_notes/` — Example Markdown flashcards
- `src/CardParser.h` & `src/CardParser.cpp` — Markdown parsing, deduplication & JSON export
- `src/main.cpp` — CLI entry point (`--input`, `--output`)
- `src/gui_main.cpp` — Qt Widgets desktop study viewer
- `tests/tst_CardParser.cpp` — Qt Test unit & integration suite

## Build & Run (Windows / MinGW / Qt 6)
    cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
    cmake --build build -j 2
    ctest --test-dir build --output-on-failure

### Run the CLI
    .\build\md2cards.exe --input sample_notes --output cards.json

### Run the Qt Desktop Viewer
    .\build\md2cards_gui.exe
	
	
## Built With an AI Coding Agent Workflow

This project was built using a **spec-first, test-driven AI agent workflow** (**Gemini CLI** + **C++20 / Qt 6**):

```mermaid
flowchart LR
    A["1. Spec & Rules<br/>(SPEC.md + GEMINI.md)"] --> B["2. AI Agent Loop<br/>(Gemini CLI)"]
    B --> C["3. Generate Code & Tests<br/>(src/ + tests/)"]
    C --> D["4. Compile & Verify<br/>(CMake + Ninja + CTest)"]
    D -- "If errors" --> B
    D -- "31/31 Tests Pass" --> E["5. Layer Qt Widgets UI<br/>(md2cards_gui)"]
```

### Software Architecture
Keeping the core parser in a static library (`md2cards_lib`) allowed the AI agent to verify all logic with `QTest` before adding the desktop GUI:

```mermaid
flowchart TD
    MD["Markdown Notes (*.md)"] --> LIB["md2cards_lib<br/>(CardParser Static Library)"]
    LIB --> CLI["md2cards.exe<br/>(CLI JSON Exporter)"]
    LIB --> GUI["md2cards_gui.exe<br/>(Qt Widgets Study Viewer)"]
    LIB --> TEST["tst_CardParser.exe<br/>(31 Qt Test Cases)"]
```
	