# 04_stdlib_utilities — 标准库实用工具

add_executable(01_string_view      01_string_view.cpp)
target_compile_features(01_string_view PRIVATE cxx_std_20)

add_executable(02_filesystem        02_filesystem.cpp)
target_compile_features(02_filesystem PRIVATE cxx_std_17)
target_link_libraries(02_filesystem PRIVATE Threads::Threads)

add_executable(03_chrono_calendar   03_chrono_calendar.cpp)
target_compile_features(03_chrono_calendar PRIVATE cxx_std_20)

add_executable(04_source_location   04_source_location.cpp)
target_compile_features(04_source_location PRIVATE cxx_std_20)
