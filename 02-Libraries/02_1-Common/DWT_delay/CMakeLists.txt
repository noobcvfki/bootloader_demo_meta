add_library(Common_DWT_delay OBJECT)

target_include_directories(Common_DWT_delay PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/
)

target_sources(Common_DWT_delay PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/DWT_delay.c
)

target_link_libraries(Common_DWT_delay PRIVATE
        stm32cubemx
        STM32_Drivers
)