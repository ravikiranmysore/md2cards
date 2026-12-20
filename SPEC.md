# md2cards Specification
- CLI flags: `--input <folder>` and `--output <file.json>` via `QCommandLineParser`.
- Input: Recursively scan `<folder>` for `.md` files using `QDirIterator`.
- Parsing rule: Every `## Question` heading starts a flashcard; all text until the next `## ` heading (or EOF) is the trimmed answer. Skip cards with empty answers and deduplicate identical questions (case-insensitive).
- Output: Write a formatted JSON array of `{"question": "...", "answer": "..."}` objects using `QJsonDocument`.