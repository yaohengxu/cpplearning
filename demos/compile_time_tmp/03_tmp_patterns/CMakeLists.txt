# 03_tmp_patterns — TMP 核心范式
# 这些范式横跨多个标准，统一用 C++17 编译（含 if constexpr / void_t / fold）

add_executable(01_type_traits              01_type_traits.cpp)
target_compile_features(01_type_traits PRIVATE cxx_std_17)

add_executable(02_value_calc_old_vs_new    02_value_calc_old_vs_new.cpp)
target_compile_features(02_value_calc_old_vs_new PRIVATE cxx_std_17)

add_executable(03_sfinae_vs_concepts       03_sfinae_vs_concepts.cpp)
target_compile_features(03_sfinae_vs_concepts PRIVATE cxx_std_20)

add_executable(04_crtp                     04_crtp.cpp)
target_compile_features(04_crtp PRIVATE cxx_std_17)

add_executable(05_expression_templates     05_expression_templates.cpp)
target_compile_features(05_expression_templates PRIVATE cxx_std_17)

add_executable(06_units_dsl               06_units_dsl.cpp)
target_compile_features(06_units_dsl PRIVATE cxx_std_17)
