# ЛР10 — State, Strategy, Observer + Facade (варіант 22)

Самостійний проєкт: усе потрібне вже всередині.
Структура: include/ (заголовки), src/ (реалізація), tests/ (GoogleTest),
CMakeLists.txt, vcpkg.json (sqlite3, sqlite-orm, gtest).

Збірка з vcpkg:
  cmake -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake
  cmake --build build
Запуск: build/VotingPatterns   Тести: ctest --test-dir build  (або build/VotingTests)
