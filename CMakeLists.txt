cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME Bootloader_demo)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Add EEPROM BSP generated sources
add_subdirectory(01-BSP)

# Add user sotflib generated sources
add_subdirectory(02-Libraries)

add_subdirectory(03-Adapter)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
        Core/Src/Bootloder.c
        $<TARGET_OBJECTS:BSP_Driver_AT24C02>
        $<TARGET_OBJECTS:BSP_Driver_W24Q64xxx>

        $<TARGET_OBJECTS:Common_Soft_IIC>
        $<TARGET_OBJECTS:Common_DWT_delay>
        $<TARGET_OBJECTS:Common_Ymodem>

        $<TARGET_OBJECTS:ThirdParty_SFUD>
        $<TARGET_OBJECTS:ThirdParty_elog>
        $<TARGET_OBJECTS:ThirdParty_SEGGER>

        $<TARGET_OBJECTS:Adapter_EEPROM>
        $<TARGET_OBJECTS:Adapter_Flash>
        $<TARGET_OBJECTS:Adapter_Debug>
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
        Core/Inc
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)



# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)

target_link_libraries(${CMAKE_PROJECT_NAME}
        BSP
        Libraries
        Adapter
)


# 1. 添加自定义命令生成hex文件
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.hex
        COMMENT "Generating HEX file"
        VERBATIM
)
