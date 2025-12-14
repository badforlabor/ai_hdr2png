cmake_minimum_required(VERSION 3.15)
project(hdr2png)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 添加可执行文件
add_executable(${PROJECT_NAME} main.cpp)

# 设置包含目录
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR})

# 设置编译选项
if(MSVC)
    # Visual Studio 编译选项
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4
        /WX-
        /permissive-
        /Zc:__cplusplus
    )

    # 启用多处理器编译
    target_compile_options(${PROJECT_NAME} PRIVATE /MP)

    # 设置运行时库
    string(REPLACE "/MD" "/MT" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    string(REPLACE "/MD" "/MT" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/MD" "/MT" CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
    string(REPLACE "/MD" "/MT" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")

    # 设置链接器选项
    target_link_options(${PROJECT_NAME} PRIVATE
        /DEBUG
        /INCREMENTAL:NO
    )
else()
    # GCC/Clang 编译选项
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall
        -Wextra
        -Werror
        -O2
    )
endif()

# 设置资源目录
file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/Resources)
file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/saved)

# 复制资源目录到构建目录
add_custom_command(
    TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/Resources"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/Resources"
    COMMENT "Copying Resources directory..."
)

# 创建输出目录
add_custom_command(
    TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/saved"
    COMMENT "Creating saved directory..."
)