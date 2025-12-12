add_library(ThirdParty_SFUD OBJECT)

target_include_directories(ThirdParty_SFUD PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

target_sources(ThirdParty_SFUD PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/sfud.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/sfud_port.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/sfud_sfdp.c
)

target_link_libraries(ThirdParty_SFUD PUBLIC
        stm32cubemx
        ThirdParty_SEGGER
)