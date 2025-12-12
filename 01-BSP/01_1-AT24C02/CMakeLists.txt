add_library(BSP_Driver_AT24C02 OBJECT)

target_include_directories(BSP_Driver_AT24C02 PUBLIC
        .
)

target_sources(BSP_Driver_AT24C02 PRIVATE
        driver/at24c02_driver.c
)