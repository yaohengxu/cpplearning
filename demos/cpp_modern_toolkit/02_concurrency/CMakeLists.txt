# 02_concurrency — 并发/异步维度
# 并发 demo 需要 pthread

add_executable(01_thread_mutex      01_thread_mutex.cpp)
target_compile_features(01_thread_mutex PRIVATE cxx_std_17)
target_link_libraries(01_thread_mutex PRIVATE Threads::Threads)

add_executable(02_future_async      02_future_async.cpp)
target_compile_features(02_future_async PRIVATE cxx_std_17)
target_link_libraries(02_future_async PRIVATE Threads::Threads)

add_executable(03_atomic            03_atomic.cpp)
target_compile_features(03_atomic PRIVATE cxx_std_17)
target_link_libraries(03_atomic PRIVATE Threads::Threads)

add_executable(04_jthread_stop      04_jthread_stop.cpp)
target_compile_features(04_jthread_stop PRIVATE cxx_std_20)
target_link_libraries(04_jthread_stop PRIVATE Threads::Threads)

add_executable(05_coroutine_generator 05_coroutine_generator.cpp)
target_compile_features(05_coroutine_generator PRIVATE cxx_std_20)
