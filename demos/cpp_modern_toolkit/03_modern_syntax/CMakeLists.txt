# 03_modern_syntax — 日常语法糖

add_executable(01_structured_bindings  01_structured_bindings.cpp)
target_compile_features(01_structured_bindings PRIVATE cxx_std_20)

add_executable(02_lambda_evolution     02_lambda_evolution.cpp)
target_compile_features(02_lambda_evolution PRIVATE cxx_std_20)

add_executable(03_ctad                 03_ctad.cpp)
target_compile_features(03_ctad PRIVATE cxx_std_20)

add_executable(04_spaceship_designated 04_spaceship_designated.cpp)
target_compile_features(04_spaceship_designated PRIVATE cxx_std_20)

add_executable(05_format               05_format.cpp)
target_compile_features(05_format PRIVATE cxx_std_20)
