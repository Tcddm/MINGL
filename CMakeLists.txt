cmake_minimum_required(VERSION 3.27)
project(MINGL C)

set(CMAKE_C_STANDARD 11)
set(KCONFIG_PY "${CMAKE_SOURCE_DIR}/tools/kconfig.py")
if(WIN32)
    set(_PYTHON_DEFAULT "python")
else()
    set(_PYTHON_DEFAULT "python3")
endif()


if(WIN32)
    set(Python_EXECUTABLE "${CMAKE_SOURCE_DIR}/tools/.venv/Scripts/python.exe" CACHE FILEPATH "Python interpreter")
else()
    set(Python_EXECUTABLE "${CMAKE_SOURCE_DIR}/tools/.venv/bin/python" CACHE FILEPATH "Python interpreter")
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/tools/.venv")
    message(STATUS "Virtual environment already exists.")
else()
    message(STATUS "Creating virtual environment...")
    execute_process(
            COMMAND ${_PYTHON_DEFAULT} -m venv .venv
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/tools"
            RESULT_VARIABLE _VENV_RES
    )
    if(NOT _VENV_RES EQUAL 0)
        message(FATAL_ERROR "Failed to create virtual environment in tools/.venv")
    endif()

    message(STATUS "Installing dependencies from requirements.txt...")
    if(EXISTS "${CMAKE_SOURCE_DIR}/tools/requirements.txt")
        execute_process(
                COMMAND ${Python_EXECUTABLE} -m pip install -r requirements.txt
                WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/tools"
                RESULT_VARIABLE _PIP_RES
        )
        if(NOT _PIP_RES EQUAL 0)
            message(FATAL_ERROR "Failed to install Python dependencies")
        endif()
        message(STATUS "Dependencies installed.")
    else()
        message(WARNING "requirements.txt not found, skipping dependency installation")
    endif()
endif()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/.config")
    execute_process(
            COMMAND ${Python_EXECUTABLE} ${KCONFIG_PY} alldefconfig
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            RESULT_VARIABLE _KCONFIG_RES
    )
    if(NOT _KCONFIG_RES EQUAL 0)
        message(FATAL_ERROR "Failed to generate default .config")
    endif()
endif()

set(MGL_CONFIG_CMAKE "${CMAKE_SOURCE_DIR}/generated/config/mgl_config_gen.cmake")
execute_process(
        COMMAND ${Python_EXECUTABLE} ${KCONFIG_PY} gencmake
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        RESULT_VARIABLE _KCONFIG_CMAKE_RES
)
if(NOT _KCONFIG_CMAKE_RES EQUAL 0)
    message(FATAL_ERROR "Failed to generate ${MGL_CONFIG_CMAKE}")
endif()
include(${MGL_CONFIG_CMAKE})
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/.config"
        "${CMAKE_SOURCE_DIR}/Kconfig")
file(GLOB _MGL_PLATFORM_KCONFIGS CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/platform/*/Kconfig")
if(_MGL_PLATFORM_KCONFIGS)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            ${_MGL_PLATFORM_KCONFIGS})
endif()

if(MGL_PLATFORM_FB)
    set(MGL_PLATFORM fb)
elseif(MGL_PLATFORM_SDL)
    set(MGL_PLATFORM sdl)
else()
    message(FATAL_ERROR "未选择目标平台，请先运行menuconfig或加载defconfig")
endif()

if(MGL_DEMO)
    if(MGL_DEMO_DEV)
        set(MGL_DEMO_NAME dev)
    elseif(MGL_DEMO_HELLO)
        set(MGL_DEMO_NAME hello)
    elseif(MGL_DEMO_MUSIC)
        set(MGL_DEMO_NAME music)
    else()
        message(FATAL_ERROR "MGL_DEMO已开启但没有选择示例")
    endif()
    set(MGL_FONT_GEN_SCAN_PATH "demo/${MGL_DEMO_NAME}")
endif()

set(MGL_CONFIG_HEADER "${CMAKE_SOURCE_DIR}/generated/config/mgl_config_gen.h")

add_custom_command(
        OUTPUT ${MGL_CONFIG_HEADER}
        COMMAND ${Python_EXECUTABLE} ${KCONFIG_PY} genheader
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        DEPENDS ${CMAKE_SOURCE_DIR}/.config
                ${CMAKE_SOURCE_DIR}/Kconfig
                ${_MGL_PLATFORM_KCONFIGS}
        COMMENT "Generating mgl_config_gen.h from .config"
)

add_custom_target(generate_config DEPENDS ${MGL_CONFIG_HEADER})

set(MGL_CORE_SOURCES
        src/draw/mgl_draw_ctx.c
        src/draw/mgl_draw_ctx_arc.c
        src/draw/mgl_draw_ctx_circle.c
        src/draw/mgl_draw_ctx_fill_polygon.c
        src/draw/mgl_draw_ctx_round_rect.c
        src/draw/mgl_draw_ctx_bitmap.c
        src/draw/mgl_draw_ctx_text.c
        src/core/mgl_core.c
        src/core/mgl_math.c
        src/pool/mgl_page_pool.c
        src/widget/mgl_widget.c
        src/widget/mgl_widget_blueprint.c
        src/widget/layout/mgl_linear_layout.c
        src/widget/label/mgl_label.c
        src/widget/button/mgl_button.c
        src/widget/mgl_layout_utils.c
        src/page/mgl_page.c
        src/page/mgl_render.c
        src/page/mgl_page_manager.c
        src/logger/mgl_log.c
        src/event/mgl_event.c
        src/hal/mgl_hal_sw.c
        src/core/mgl_rect.c
        src/painter/mgl_empty_painter.c
        src/widget/slider/mgl_slider.c
        src/widget/scrollbar/mgl_scrollbar.c
        src/widget/list/mgl_list.c
        src/theme/mgl_theme.c
        src/widget/switch/mgl_switch.c
        src/timer/mgl_timer.c
        src/core/mgl_array.c
)

if(MGL_FRAMEBUFFER_INTERNAL OR MGL_FRAMEBUFFER_EXTERNAL)
    list(APPEND MGL_CORE_SOURCES src/hal/mgl_hal_fb.c)
endif()

include(${CMAKE_SOURCE_DIR}/src/overlay/overlay.cmake)

set(_SCAN_ARG "")
if(MGL_TOOL_FONT_GEN)
    if(MGL_FONT_GEN_SCAN_PATH)
        set(_SCAN_ARG "--scan-path" "${MGL_FONT_GEN_SCAN_PATH}")
        file(GLOB_RECURSE _MGL_FONT_SCAN_FILES CONFIGURE_DEPENDS
                "${CMAKE_SOURCE_DIR}/${MGL_FONT_GEN_SCAN_PATH}/*.c"
                "${CMAKE_SOURCE_DIR}/${MGL_FONT_GEN_SCAN_PATH}/*.h"
                "${CMAKE_SOURCE_DIR}/${MGL_FONT_GEN_SCAN_PATH}/*.cpp")
        if(_MGL_FONT_SCAN_FILES)
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                    ${_MGL_FONT_SCAN_FILES})
        endif()
    else()
        set(_SCAN_ARG "")
    endif()

    #配置阶段先生成字体，保证file(GLOB)能收集到字体源文件
    execute_process(
            COMMAND ${Python_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/font_gen.py ${_SCAN_ARG}
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/tools
            RESULT_VARIABLE _FONT_GEN_RES
    )
    if(NOT _FONT_GEN_RES EQUAL 0)
        message(FATAL_ERROR "Failed to generate fonts")
    endif()

    file(GLOB MGL_FONT_GENERATED CONFIGURE_DEPENDS
            ${CMAKE_SOURCE_DIR}/generated/font/mgl_*_font_*.c)
    list(APPEND MGL_CORE_SOURCES ${MGL_FONT_GENERATED})
endif()

if(MGL_HW_ACCEL_NEON)
    include(CheckCSourceCompiles)
    set(_MGL_NEON_TEST "
#include <arm_neon.h>
int main(void){
    uint16_t buf[8]={0};
    vst1q_u16(buf,vdupq_n_u16(0));
    return (int)buf[0];
}
")
    set(MGL_NEON_FLAGS "")
    set(_MGL_NEON_OK FALSE)
    check_c_source_compiles("${_MGL_NEON_TEST}" MGL_NEON_NO_FLAG_OK)
    if(MGL_NEON_NO_FLAG_OK)
        set(_MGL_NEON_OK
                TRUE)
    else()
        set(CMAKE_REQUIRED_FLAGS "-mfpu=neon")
        check_c_source_compiles("${_MGL_NEON_TEST}" MGL_NEON_FPU_OK)
        unset(CMAKE_REQUIRED_FLAGS)
        if(MGL_NEON_FPU_OK)
            set(MGL_NEON_FLAGS "-mfpu=neon")
            set(_MGL_NEON_OK TRUE)
        endif()
    endif()
    if(_MGL_NEON_OK)
        if(MGL_NEON_FLAGS)
            set_source_files_properties(
                    ${CMAKE_SOURCE_DIR}/src/hal/mgl_hal_fb.c
                    PROPERTIES COMPILE_OPTIONS "${MGL_NEON_FLAGS}"
            )
        endif()
        message(STATUS "ARM NEON加速已启用 (flags='${MGL_NEON_FLAGS}')")
    else()
        message(WARNING "MGL_HW_ACCEL_NEON已启用，但当前工具链无法编译ARM NEON，"
                        "已回退到标量实现。请使用aarch64工具链，或带-mfpu=neon的armv7工具链")
    endif()
endif()

add_library(mgl_core STATIC ${MGL_CORE_SOURCES})
add_dependencies(mgl_core generate_config)
target_include_directories(mgl_core PUBLIC
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/generated/config
)

if(MGL_TOOL_FONT_GEN)
    target_include_directories(mgl_core PUBLIC ${CMAKE_SOURCE_DIR}/generated/font)
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/platform/${MGL_PLATFORM}/CMakeLists.txt")
    add_subdirectory(platform/${MGL_PLATFORM})
    if(TARGET mgl_platform)
        add_dependencies(mgl_platform generate_config)
        target_include_directories(mgl_platform PUBLIC ${CMAKE_SOURCE_DIR}/generated/config)
    endif()
else()
    add_library(mgl_platform INTERFACE)
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/platform/${MGL_PLATFORM}/main_${MGL_PLATFORM}.c")
    set(MGL_APP_SOURCES
            platform/${MGL_PLATFORM}/main_${MGL_PLATFORM}.c
    )

    if(MGL_DEMO)
        set(_demo_dir "${CMAKE_SOURCE_DIR}/demo/${MGL_DEMO_NAME}")
        if(EXISTS "${_demo_dir}/CMakeLists.txt")
            add_subdirectory("${_demo_dir}")
            set(_demo_target "mgl_demo_${MGL_DEMO_NAME}")
            if(NOT TARGET ${_demo_target})
                message(FATAL_ERROR "Target ${_demo_target} not defined in ${_demo_dir}/CMakeLists.txt")
            endif()
        else()
            message(FATAL_ERROR "Demo directory ${_demo_dir} does not contain CMakeLists.txt")
        endif()
    endif()

    add_executable(${PROJECT_NAME} ${MGL_APP_SOURCES})
    target_link_libraries(${PROJECT_NAME} PRIVATE mgl_core mgl_platform)
    if(MGL_DEMO)
        target_link_libraries(${PROJECT_NAME} PRIVATE ${_demo_target})
    endif()
endif()

add_custom_target(menuconfig
        COMMAND ${Python_EXECUTABLE} ${KCONFIG_PY} menuconfig
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        USES_TERMINAL
)
add_custom_target(alldefconfig
        COMMAND ${Python_EXECUTABLE} ${KCONFIG_PY} alldefconfig
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

file(GLOB MGL_DEFCONFIG_FILES CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/configs/*_defconfig")
foreach(_defconfig ${MGL_DEFCONFIG_FILES})
    get_filename_component(_defconfig_name "${_defconfig}" NAME_WE)
    string(REGEX REPLACE "_defconfig$" "" _defconfig_name "${_defconfig_name}")
    add_custom_target(defconfig_${_defconfig_name}
            COMMAND ${Python_EXECUTABLE} ${KCONFIG_PY} defconfig "${_defconfig}"
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            COMMENT "Loading ${_defconfig_name} defconfig"
    )
endforeach()

set(MGL_FONT_STAMP "${CMAKE_SOURCE_DIR}/generated/font/.stamp")

add_custom_target(fonts
        COMMAND ${Python_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/font_gen.py ${_SCAN_ARG}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/tools
        COMMENT "Generating font files from source code"
)

add_custom_command(
        OUTPUT ${MGL_FONT_STAMP}
        COMMAND ${Python_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/font_gen.py ${_SCAN_ARG}
        COMMAND ${CMAKE_COMMAND} -E touch ${MGL_FONT_STAMP}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/tools
        DEPENDS ${CMAKE_SOURCE_DIR}/tools/font_gen.py ${CMAKE_SOURCE_DIR}/.config
        COMMENT "Auto-generating font files (stamp)"
)
add_custom_target(fonts_auto DEPENDS ${MGL_FONT_STAMP})

add_dependencies(mgl_core fonts_auto)