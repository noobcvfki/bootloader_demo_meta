add_library(BSP INTERFACE)

add_subdirectory(01_1-AT24C02)
add_subdirectory(01_2-W24Q64xxx)

target_link_libraries(BSP
    INTERFACE
        BSP_Driver_AT24C02
        BSP_Driver_W24Q64xxx
)

target_include_directories(BSP INTERFACE
        01_1-AT24C02/driver
        01_2-W24Q64xxx/driver
)



