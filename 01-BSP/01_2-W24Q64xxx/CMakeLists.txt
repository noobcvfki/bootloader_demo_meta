add_library(BSP_Driver_W24Q64xxx OBJECT)



target_include_directories(BSP_Driver_W24Q64xxx PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/driver/
        ${CMAKE_CURRENT_SOURCE_DIR}/handler/
)

target_sources(BSP_Driver_W24Q64xxx PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/driver/W24Q64xxx_driver.c
        ${CMAKE_CURRENT_SOURCE_DIR}/handler/W24Q64xxx_handler.c
)

target_link_libraries(BSP_Driver_W24Q64xxx PUBLIC
    stm32cubemx
        ThirdParty_elog
)