# 02_template_expressiveness — 模板表达力（C++11→C++20）

add_executable(01_variadic_cpp11  01_variadic_cpp11.cpp)
target_compile_features(01_variadic_cpp11 PRIVATE cxx_std_11)

add_executable(02_fold_cpp17      02_fold_cpp17.cpp)
target_compile_features(02_fold_cpp17 PRIVATE cxx_std_17)

add_executable(03_concepts_cpp20  03_concepts_cpp20.cpp)
target_compile_features(03_concepts_cpp20 PRIVATE cxx_std_20)

add_executable(04_ranges_cpp20    04_ranges_cpp20.cpp)
target_compile_features(04_ranges_cpp20 PRIVATE cxx_std_20)
