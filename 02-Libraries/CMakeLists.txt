add_library(Libraries INTERFACE)

add_subdirectory(02_1-Common/DWT_delay)
add_subdirectory(02_1-Common/Soft_IIC)
add_subdirectory(02_1-Common/Ymodem)
#add_subdirectory(02_1-Common/Boot_FLASH)

add_subdirectory(02_2-ThirdParty/elog)
add_subdirectory(02_2-ThirdParty/SEGGER)
add_subdirectory(02_2-ThirdParty/SFUD)

target_link_libraries(Libraries
    INTERFACE
        Common_Soft_IIC
        Common_DWT_delay
        Common_Ymodem
#        Common_Boot_Flash

#        ThirdParty_SFUD
        ThirdParty_elog
        ThirdParty_SEGGER
)

target_include_directories(Libraries
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/02_1-Common/Soft_IIC
        ${CMAKE_CURRENT_SOURCE_DIR}/02_1-Common/DWT_delay
        ${CMAKE_CURRENT_SOURCE_DIR}/02_1-Common/Ymodem
#        ${CMAKE_CURRENT_SOURCE_DIR}/02_1-Common/Boot_FLASH

        ${CMAKE_CURRENT_SOURCE_DIR}/02_2-ThirdParty/elog
        ${CMAKE_CURRENT_SOURCE_DIR}/02_2-ThirdParty/SEGGER
        ${CMAKE_CURRENT_SOURCE_DIR}/02_2-ThirdParty/SFUD
)



