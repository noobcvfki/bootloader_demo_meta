add_library(Common_Ymodem OBJECT)

target_sources(Common_Ymodem PRIVATE
        common.c
        ymodem.c
)

target_include_directories(Common_Ymodem PUBLIC
        ./
)

target_link_libraries(Common_Ymodem PRIVATE
        stm32cubemx
        ThirdParty_elog
)