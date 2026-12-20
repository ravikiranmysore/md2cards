# Project Rules
- Language & Framework: C++20 with Qt 6.10 (`Qt6::Core` and `Qt6::Test` only; no Widgets/QML yet).
- Architecture: Put all core logic in a static library (`md2cards_lib`) so both the CLI (`main.cpp`) and tests (`tst_CardParser.cpp`) link against it.
- Build & Test Command (ALWAYS run this after changes inside G:\QT_projects\md2cards; `-j 2` prevents RAM spikes):
  cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=G:/QT/Tools/mingw1310_64/bin/gcc.exe -DCMAKE_CXX_COMPILER=G:/QT/Tools/mingw1310_64/bin/g++.exe -DCMAKE_PREFIX_PATH=G:/QT/6.10.2/mingw_64; if ($LASTEXITCODE -eq 0) { cmake --build build -j 2 }; if ($LASTEXITCODE -eq 0) { ctest --test-dir build --output-on-failure }