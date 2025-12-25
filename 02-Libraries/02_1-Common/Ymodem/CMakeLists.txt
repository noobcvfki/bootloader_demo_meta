add_library(Common_Ymodem OBJECT)

target_sources(Common_Ymodem PRIVATE
        Ymodem_port.c
        Ymodem.c
)

target_include_directories(Common_Ymodem PUBLIC
        ./
)

target_link_libraries(Common_Ymodem PRIVATE
        stm32cubemx
        ThirdParty_elog
        BSP_Driver_W24Q64xxx
        Adapter_Flash
)