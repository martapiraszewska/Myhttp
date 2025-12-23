add_executable(myhttp
    main.cpp
)

set(THREADS_PREFER_PTHREAD_FLAG TRUE)
find_package(Threads)

target_link_libraries(myhttp
    PRIVATE
        myhttplib
        Threads::Threads
)

target_include_directories(myhttp
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/
)
