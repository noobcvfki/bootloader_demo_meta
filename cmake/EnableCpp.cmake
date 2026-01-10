# file: EnableCpp.cmake

option(USE_CPP "Enable C++ support (as a better C)" OFF)

if(USE_CPP)
    message(STATUS "C++ Support Enabled: Using C++ as a better C")

    # 1. 确保启用了 C++ 语言标准
    # 不需要设置 CMAKE_CXX_STANDARD，因为我们在 flags 里直接指定
    enable_language(CXX)

    # 2. 传递 MCU 核心架构标志给 C++
    # 这一步至关重要，否则 C++ 代码不知道你是 Cortex-M4，不会生成 FPU 指令
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${TARGET_FLAGS}")

    # 3. 针对嵌入式优化的 C++ Flags
    # -std=c++17: 引入 std::optional, std::array 等现代工具
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17")
    
    # 注意：在你的主文件中已经设置了 -fno-rtti -fno-exceptions
    # 这里为了保险起见，或者在覆盖的情况下再次强调：
    # set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fno-rtti -fno-exceptions")

    # 4. 优化设置 (继承你的 C 语言配置)
    # Debug 模式
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    # Release 模式
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")

    # 5. 链接器设置
    # 如果你的项目既有 .c 又有 .cpp，C++ 链接器必须参与进来以链接 C++ Standard Library
    # 虽然主文件设置了 CMAKE_LINKER 为 clang，但混合链接通常需要 CXX 标志参与
    
    if(STARM_TOOLCHAIN_CONFIG STREQUAL "STARM_PICOLIBC")
        # Picolibc 通常包含完整的 C++ 支持
        # 确保链接 libstdc++ (如果是 GCC 后端) 或 libc++ (如果是 LLVM 后端)
        # 鉴于你用的是 starm-clang，且用了 PICOLIBC，通常需要手动指定 C++ 库
        # 假设你的工具链包含 libstdc++
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -lstdc++")
        # 或者如果你使用 libc++ (LLVM 的 C++ 库)
        # set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -lc++")
    elseif(STARM_TOOLCHAIN_CONFIG STREQUAL "STARM_HYBRID")
        # Hybrid 模式下，链接的是 GCC 的库，需要链接 libstdc++
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -lstdc++ -lsupc++")
    endif()

    message(STATUS "CXX Flags: ${CMAKE_CXX_FLAGS}")
    message(STATUS "Linker Flags: ${CMAKE_EXE_LINKER_FLAGS}")

else()
    message(STATUS "C++ Support Disabled")
endif()
