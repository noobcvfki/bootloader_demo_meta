add_library(Adapter_Flash OBJECT)

target_include_directories(Adapter_Flash PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/
)

target_sources(Adapter_Flash PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Flash.c
)

target_link_libraries(Adapter_Flash PUBLIC
        BSP_Driver_W24Q64xxx
        Common_DWT_delay
        stm32cubemx
)