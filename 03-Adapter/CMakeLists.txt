add_library(Adapter INTERFACE)

add_subdirectory(03_1-EEPROM)
add_subdirectory(03_2-Flash)
add_subdirectory(03_3-Debug)

target_link_libraries(Adapter
    INTERFACE
        Adapter_EEPROM
        Adapter_Flash
        Adapter_Debug
)

target_include_directories(Adapter
        INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/03_1-EEPROM
        ${CMAKE_CURRENT_SOURCE_DIR}/03_2-Flash
        ${CMAKE_CURRENT_SOURCE_DIR}/03_3-Debug
)
