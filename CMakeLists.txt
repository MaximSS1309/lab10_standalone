cmake_minimum_required(VERSION 3.21)
project(VotingPatterns LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SqliteOrm CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(GTest CONFIG REQUIRED)

# Код застосунку (State, Strategy, Observer, Facade + репозиторії SQLite)
set(CORE_SOURCES
    src/VoteState.cpp
    src/ShareStrategy.cpp
    src/VotingEvents.cpp
    src/VoteWorkflowService.cpp
    src/ResultsService.cpp
    src/SQLiteRepositories.cpp
    src/SQLiteCandidateRepository.cpp
    src/VotingFacade.cpp
)

add_executable(VotingPatterns src/main.cpp src/PatternsDemo.cpp ${CORE_SOURCES})
target_include_directories(VotingPatterns PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(VotingPatterns PRIVATE
    sqlite_orm::sqlite_orm
    unofficial::sqlite3::sqlite3
)

# Модульні тести
enable_testing()
add_executable(VotingTests
    tests/test_patterns.cpp
    tests/test_integration.cpp
    ${CORE_SOURCES}
)
target_include_directories(VotingTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(VotingTests PRIVATE
    sqlite_orm::sqlite_orm
    unofficial::sqlite3::sqlite3
    GTest::gtest
    GTest::gtest_main
)
add_test(NAME VotingTests COMMAND VotingTests)

if(MSVC)
    target_compile_options(VotingPatterns PRIVATE /utf-8 /W4)
    target_compile_options(VotingTests PRIVATE /utf-8 /W4)
endif()
