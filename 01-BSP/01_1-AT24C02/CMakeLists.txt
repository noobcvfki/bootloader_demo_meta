add_library(BSP_Driver_AT24C02 OBJECT)

target_include_directories(BSP_Driver_AT24C02 PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/driver/
)

target_sources(BSP_Driver_AT24C02 PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/driver/at24c02_driver.c
)