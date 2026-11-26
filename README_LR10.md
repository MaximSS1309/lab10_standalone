# ЛР10 — State, Strategy, Observer + Facade (варіант 22, «Результати голосування»)

Файли розкладіть у ваш проєкт (папки `include/`, `src/`, `tests/`).
Замінюються: `include/Vote.h`, `include/Database.h`, `src/main.cpp`, `CMakeLists.txt`, `vcpkg.json`.
Решта файлів — нові. `Candidate.h`, `ICandidateRepository.h`, `SQLiteCandidateRepository.*`,
`VoteRepository.*`, `Config.h`, `Demos.h`, `TestData.*` не змінювалися.

Запуск: cmake --preset/--build як раніше; тести: `ctest` або `VotingTests`.
