add_library(Common_Soft_IIC OBJECT)

target_include_directories(Common_Soft_IIC PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_sources(Common_Soft_IIC PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/iic_hal.c
)

target_link_libraries(Common_Soft_IIC PRIVATE
        stm32cubemx
        Common_DWT_delay
)