add_library(Common_Ymodem OBJECT)

target_sources(Common_Ymodem PRIVATE
        common.c
        ymodem.c
        ../Ymodem_myself/Ymodem_myself.c
        ../Ymodem_myself/Ymodem_port.c
)

target_include_directories(Common_Ymodem PUBLIC
        ./
        ../Ymodem_myself/
)

target_link_libraries(Common_Ymodem PRIVATE
        stm32cubemx
        ThirdParty_elog
)