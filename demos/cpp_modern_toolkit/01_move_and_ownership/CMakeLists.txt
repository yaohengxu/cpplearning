# 01_move_and_ownership — 资源管理维度

add_executable(01_move_forward      01_move_forward.cpp)
target_compile_features(01_move_forward PRIVATE cxx_std_17)

add_executable(02_unique_ptr        02_unique_ptr.cpp)
target_compile_features(02_unique_ptr PRIVATE cxx_std_14)

add_executable(03_shared_weak_ptr   03_shared_weak_ptr.cpp)
target_compile_features(03_shared_weak_ptr PRIVATE cxx_std_14)

add_executable(04_span              04_span.cpp)
target_compile_features(04_span PRIVATE cxx_std_20)
