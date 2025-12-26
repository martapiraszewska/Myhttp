add_executable(myhttp
    main.cpp
)

target_link_libraries(myhttp
    PRIVATE
        myhttplib
)

target_include_directories(myhttp
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/
)
