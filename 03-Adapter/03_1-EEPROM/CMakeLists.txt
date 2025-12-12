add_library(Adapter_EEPROM OBJECT)

target_include_directories(Adapter_EEPROM PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_sources(Adapter_EEPROM PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/AT24C02.c
)

target_link_libraries(Adapter_EEPROM PUBLIC
        stm32cubemx
        BSP
        Libraries
)