## What is QCommandLineParser?
A Qt Core class that handles command-line flags like --input and --output.

## Why keep core logic in a static library?
It lets both the CLI executable and QTest binaries link against the same tested code.

## What are you trying to do here?
Just created new application, using Gemini CLI