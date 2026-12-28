include(FetchContent)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.15.2
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

file(GLOB_RECURSE DREAM_UNIT_TEST_SOURCES *_test.cpp)
add_executable(DreamUnitTest ${DREAM_UNIT_TEST_SOURCES})
target_link_libraries(DreamUnitTest PRIVATE DreamEngine::DreamEngine GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(DreamUnitTest)