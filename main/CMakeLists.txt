file(GLOB_RECURSE SOURCES_C *.c)
file(GLOB_RECURSE SOURCES_CPP *.cpp)
# ---- UI theme table codegen ------------------------------------------------
# themes/registry.txt + themes/*/<id>/theme.toml -> export_path/ui_theme_generated.c
# Runs BEFORE idf_component_register because SRC_DIRS is globbed at register time.
# Adding a theme requires editing registry.txt, and registry.txt is watched
# below, so a new theme always triggers a reconfigure and regeneration.
set(THEMES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../themes")
file(GLOB THEME_MANIFESTS "${THEMES_DIR}/*/*/theme.toml")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${THEMES_DIR}/registry.txt" ${THEME_MANIFESTS})

# 【修改】移除venv路径，再搜索系统Python，兼容旧CMake，不写死路径
# 复制环境PATH
set(ORIGINAL_PATH "$ENV{PATH}")
# 移除venv目录，避免优先选中idf虚拟环境python
string(REPLACE "${IDF_PYTHON_ENV_PATH}/Scripts;" "" CLEAN_PATH "${ORIGINAL_PATH}")
string(REPLACE "${IDF_PYTHON_ENV_PATH}/Scripts" "" CLEAN_PATH "${CLEAN_PATH}")

unset(SYSTEM_PYTHON CACHE)
find_program(SYSTEM_PYTHON
    NAMES python python3
    PATHS ${CLEAN_PATH}
    NO_DEFAULT_PATH
)
if(NOT SYSTEM_PYTHON)
    message(FATAL_ERROR "System python not found in PATH. Please install Python3 and add to system PATH.")
endif()
message(STATUS "Using system python for theme generation: ${SYSTEM_PYTHON}")

execute_process(
    COMMAND "${SYSTEM_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/../tools/gen_themes.py"
    RESULT_VARIABLE THEME_GEN_RESULT
    OUTPUT_VARIABLE THEME_GEN_STDOUT
    ERROR_VARIABLE  THEME_GEN_STDERR
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_STRIP_TRAILING_WHITESPACE
)
if(NOT THEME_GEN_RESULT EQUAL 0)
    message(FATAL_ERROR
            "Theme generation failed.\n${THEME_GEN_STDOUT}\n${THEME_GEN_STDERR}\n"
            "See themes/README.md.")
endif()
if(THEME_GEN_STDERR)
    message(WARNING "${THEME_GEN_STDERR}")
endif()
message(STATUS "${THEME_GEN_STDOUT}")

# Build metadata for app-side compatibility checks and on-device manifests.
set(OBD_GAUGE_GIT_HASH "unknown")
set(OBD_GAUGE_GIT_BRANCH "unknown")
set(OBD_GAUGE_GIT_COUNT 0)
execute_process(
    COMMAND git -C "${CMAKE_CURRENT_SOURCE_DIR}/.." rev-parse --short=12 HEAD
    RESULT_VARIABLE OBD_GAUGE_GIT_HASH_RESULT
    OUTPUT_VARIABLE OBD_GAUGE_GIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
if(NOT OBD_GAUGE_GIT_HASH_RESULT EQUAL 0 OR OBD_GAUGE_GIT_HASH STREQUAL "")
    set(OBD_GAUGE_GIT_HASH "unknown")
endif()
execute_process(
    COMMAND git -C "${CMAKE_CURRENT_SOURCE_DIR}/.." rev-parse --abbrev-ref HEAD
    RESULT_VARIABLE OBD_GAUGE_GIT_BRANCH_RESULT
    OUTPUT_VARIABLE OBD_GAUGE_GIT_BRANCH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
if(NOT OBD_GAUGE_GIT_BRANCH_RESULT EQUAL 0 OR OBD_GAUGE_GIT_BRANCH STREQUAL "")
    set(OBD_GAUGE_GIT_BRANCH "unknown")
endif()
execute_process(
    COMMAND git -C "${CMAKE_CURRENT_SOURCE_DIR}/.." rev-list --count HEAD
    RESULT_VARIABLE OBD_GAUGE_GIT_COUNT_RESULT
    OUTPUT_VARIABLE OBD_GAUGE_GIT_COUNT
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
if(NOT OBD_GAUGE_GIT_COUNT_RESULT EQUAL 0 OR OBD_GAUGE_GIT_COUNT STREQUAL "")
    set(OBD_GAUGE_GIT_COUNT 0)
endif()
string(REGEX REPLACE "[^A-Za-z0-9._-]" "_" OBD_GAUGE_GIT_BRANCH_SAFE "${OBD_GAUGE_GIT_BRANCH}")
set(OBD_GAUGE_BUILD_TAG "${OBD_GAUGE_GIT_BRANCH_SAFE}-${OBD_GAUGE_GIT_COUNT}-${OBD_GAUGE_GIT_HASH}")

idf_component_register(SRC_DIRS
                    "."
                    "export_path/components"
                    "export_path/fonts"
                    "export_path/images"
                    "export_path/theme_assets"
                    "export_path/screens"
                    "export_path"
                    "app_obd_dsp"
                    "bsp_obd_dsp"
                    "bsp_obd_dsp/lcd_driver"
                    "bsp_obd_dsp/lcd_driver/esp_lcd_st77916"
                    "bsp_obd_dsp/exio"
                    "bsp_obd_dsp/i2c_driver"
                    "bsp_obd_dsp/touch_driver"
                    "theme_engine"
                    INCLUDE_DIRS
                    "."
                    REQUIRES
                    esp_http_server
                    esp_wifi
                    bt
                    spiffs
                    mbedtls
                    nvs_flash
                    app_update
                    json)
# ---------------------------------------------------------------------------
#  bootmedia 分区：生成**裸镜像**，不是 SPIFFS 文件系统镜像
#
#  设备端 app_obd_dsp/boot_media_mount.c 用 esp_partition_read() 按固定偏移裸读：
#      0x0000  boot_block.txt 的内容（纯文本 manifest）
#      0x1000  boot_block.bin 的内容（压缩动画）
#
#  这里以前用的是 spiffs_create_partition_image()，它生成的是 SPIFFS 文件系统：
#  偏移 0 是 SPIFFS 对象索引表（实测 01 80 01 00 ...），不是 manifest 文本。
#  设备端 manifest_present() 要求首字节是 'a'..'z'，读到 0x01 就判定"没有动画"，
#  结果**出厂默认开机动画被静默跳过**（不报错、不卡死，就是没有动画）。
#  App 上传的动画走裸写，所以那条路径一直是好的——只有出厂资源这条是断的。
#
#  改成裸镜像后：打包方式与运行时读取方式一致。
# ---------------------------------------------------------------------------
idf_build_get_property(python PYTHON)
set(BOOTMEDIA_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../bootmedia/slot_a")
set(BOOTMEDIA_IMG     "${CMAKE_BINARY_DIR}/bootmedia.bin")

add_custom_command(
    OUTPUT "${BOOTMEDIA_IMG}"
    COMMAND ${python} "${CMAKE_SOURCE_DIR}/tools/make_bootmedia_image.py"
            --src "${BOOTMEDIA_SRC_DIR}"
            --out "${BOOTMEDIA_IMG}"
    DEPENDS
        "${CMAKE_SOURCE_DIR}/tools/make_bootmedia_image.py"
        "${BOOTMEDIA_SRC_DIR}/boot_block.txt"
        "${BOOTMEDIA_SRC_DIR}/boot_block.bin"
    COMMENT "Packing bootmedia raw partition image"
    VERBATIM)

add_custom_target(bootmedia_bin ALL DEPENDS "${BOOTMEDIA_IMG}")

set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" APPEND PROPERTY
    ADDITIONAL_CLEAN_FILES "${BOOTMEDIA_IMG}")

# idf.py flash 时一并烧录到 bootmedia 分区
esptool_py_flash_to_partition(flash "bootmedia" "${BOOTMEDIA_IMG}")
add_dependencies(flash bootmedia_bin)

# 出厂开机动画的“源码”副本（= bootmedia/slot_a）嵌入 app 镜像，供设置页的
# “恢复出厂开机动画”按钮把 bootmedia 分区重写回出厂内容。数据只有约 150 KB，
# 与 build/bootmedia.bin 用的是同一份文件，改出厂动画只需改 bootmedia/slot_a。
target_add_binary_data(${COMPONENT_LIB}
    "${BOOTMEDIA_SRC_DIR}/boot_block.bin" BINARY RENAME_TO bootmedia_factory_bin)
target_add_binary_data(${COMPONENT_LIB}
    "${BOOTMEDIA_SRC_DIR}/boot_block.txt" BINARY RENAME_TO bootmedia_factory_txt)

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    OBD_GAUGE_GIT_HASH="${OBD_GAUGE_GIT_HASH}"
    OBD_GAUGE_GIT_BRANCH="${OBD_GAUGE_GIT_BRANCH_SAFE}"
    OBD_GAUGE_GIT_COUNT=${OBD_GAUGE_GIT_COUNT}
    OBD_GAUGE_BUILD_TAG="${OBD_GAUGE_BUILD_TAG}")
