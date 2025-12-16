add_library(BSP_Driver_W24Q64xxx OBJECT)

target_include_directories(BSP_Driver_W24Q64xxx PUBLIC
        .
)

target_sources(BSP_Driver_W24Q64xxx PRIVATE
        driver/W24Q64xxx_driver.c
        handler/W24Q64xxx_handler.c
)

target_link_libraries(BSP_Driver_W24Q64xxx PUBLIC
    stm32cubemx
)