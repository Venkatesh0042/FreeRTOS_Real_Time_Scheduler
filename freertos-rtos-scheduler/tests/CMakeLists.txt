cmake_minimum_required(VERSION 3.20)

# Unity test framework (download or add as submodule)
# For simplicity, we include a minimal unity.c stub here.
# In production: add Unity as a git submodule at tests/unity/

add_executable(test_scheduler
    test_scheduler.c
    unity.c
)

target_include_directories(test_scheduler PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_options(test_scheduler PRIVATE
    -Wall -Wextra -g3 -DUNIT_TEST
)

target_link_libraries(test_scheduler m)

add_test(NAME SchedulerTests COMMAND test_scheduler)
