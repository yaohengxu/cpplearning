# 01_constexpr_family — 编译期值计算（C++11→C++20）
# 每个 demo 钉在它引入时的标准上，体现演进

add_executable(01_constexpr_cpp11        01_constexpr_cpp11.cpp)
target_compile_features(01_constexpr_cpp11 PRIVATE cxx_std_11)

add_executable(02_constexpr_cpp14        02_constexpr_cpp14.cpp)
target_compile_features(02_constexpr_cpp14 PRIVATE cxx_std_14)

add_executable(03_if_constexpr_cpp17     03_if_constexpr_cpp17.cpp)
target_compile_features(03_if_constexpr_cpp17 PRIVATE cxx_std_17)

add_executable(04_consteval_constinit_cpp20 04_consteval_constinit_cpp20.cpp)
target_compile_features(04_consteval_constinit_cpp20 PRIVATE cxx_std_20)
