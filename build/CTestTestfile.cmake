# CMake generated Testfile for 
# Source directory: D:/lab10_voting_patterns
# Build directory: D:/lab10_voting_patterns/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test("VotingTests" "D:/lab10_voting_patterns/build/Debug/VotingTests.exe")
  set_tests_properties("VotingTests" PROPERTIES  _BACKTRACE_TRIPLES "D:/lab10_voting_patterns/CMakeLists.txt;45;add_test;D:/lab10_voting_patterns/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test("VotingTests" "D:/lab10_voting_patterns/build/Release/VotingTests.exe")
  set_tests_properties("VotingTests" PROPERTIES  _BACKTRACE_TRIPLES "D:/lab10_voting_patterns/CMakeLists.txt;45;add_test;D:/lab10_voting_patterns/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test("VotingTests" "D:/lab10_voting_patterns/build/MinSizeRel/VotingTests.exe")
  set_tests_properties("VotingTests" PROPERTIES  _BACKTRACE_TRIPLES "D:/lab10_voting_patterns/CMakeLists.txt;45;add_test;D:/lab10_voting_patterns/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test("VotingTests" "D:/lab10_voting_patterns/build/RelWithDebInfo/VotingTests.exe")
  set_tests_properties("VotingTests" PROPERTIES  _BACKTRACE_TRIPLES "D:/lab10_voting_patterns/CMakeLists.txt;45;add_test;D:/lab10_voting_patterns/CMakeLists.txt;0;")
else()
  add_test("VotingTests" NOT_AVAILABLE)
endif()
