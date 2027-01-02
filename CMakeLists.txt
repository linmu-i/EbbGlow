# CMakeList.txt: 顶层 CMake 项目文件，在此处执行全局配置
# 并包含子项目。
#
cmake_minimum_required (VERSION 3.8)

# 如果支持，请为 MSVC 编译器启用热重载。
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("EbbGlow")

# Windows 应用的 UTF-8 进程代码页清单（Windows 10 1903+ / UCRT）。
# 只有可执行文件需要嵌入；静态库和 DLL 继承宿主进程的代码页。
set(EBBGLOW_UTF8_MANIFEST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/windows/utf8.manifest")

function(ebbglow_embed_utf8_manifest target)
    if (NOT WIN32 OR NOT MSVC)
        return()
    endif()

    if (NOT CMAKE_MT)
        message(WARNING "CMAKE_MT 未找到，跳过 UTF-8 清单嵌入: ${target}")
        return()
    endif()

    # 不用 /MANIFESTINPUT: link.exe 不接受含逗号的路径（本工程位于 E:\C,C++\...，
    # 会报 LNK1117），而 mt.exe 可以。所以在链接后直接用 mt 写入清单资源。
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_MT}" -nologo -manifest "${EBBGLOW_UTF8_MANIFEST}" "-outputresource:$<TARGET_FILE:${target}>;#1"
        COMMENT "嵌入 UTF-8 进程代码页清单: $<TARGET_FILE_NAME:${target}>"
        VERBATIM)
endfunction()

# 包含子项目。
add_subdirectory ("EbbGlow")
add_subdirectory ("Test")
