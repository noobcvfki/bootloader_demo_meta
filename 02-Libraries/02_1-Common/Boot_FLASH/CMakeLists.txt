add_library(Common_Boot_Flash OBJECT)

target_include_directories(Common_Boot_Flash PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/
)

target_sources(Common_Boot_Flash PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Boot_FLASH.c
)

target_link_libraries(Common_Boot_Flash PRIVATE
        stm32cubemx
)