add_library(ThirdParty_elog OBJECT)

target_sources(ThirdParty_elog PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/elog.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/elog_async.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/elog_buf.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/elog_port.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/elog_utils.c
)

target_include_directories(ThirdParty_elog PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

target_link_libraries(ThirdParty_elog PUBLIC
        STM32_Drivers
        ThirdParty_SEGGER
)
