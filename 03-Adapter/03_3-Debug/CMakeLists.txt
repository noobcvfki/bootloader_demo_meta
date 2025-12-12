add_library(Adapter_Debug OBJECT)

target_include_directories(Adapter_Debug PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/
)

target_sources(Adapter_Debug PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Debug.c
)

target_link_libraries(Adapter_Debug PUBLIC
        Libraries
)