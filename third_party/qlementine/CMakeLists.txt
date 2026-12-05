# Vendored Qlementine 1.5.2 (MIT), commit 7825161fce66ac5a49bc0ffe39ab13df5ff8ff4a.
# See docs/DEPENDENCIES.md for provenance. Only lib/ is vendored (as include/,
# src/, resources/); this file replaces upstream's CMake: one static library,
# no Qt style plugin, no install or export rules, no -Werror.

include(GenerateExportHeader)

file(GLOB_RECURSE _qlementine_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp")
list(FILTER _qlementine_sources EXCLUDE REGEX "QlementineStylePlugin")
file(GLOB_RECURSE _qlementine_headers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")

add_library(glacier_qlementine STATIC ${_qlementine_sources} ${_qlementine_headers})
add_library(glacier::qlementine ALIAS glacier_qlementine)

qt_add_resources(glacier_qlementine qlementine
    PREFIX "/qlementine/resources"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources"
    FILES
        resources/icons/messagebox_critical_bg.svg
        resources/icons/messagebox_critical_fg.svg
        resources/icons/messagebox_information_bg.svg
        resources/icons/messagebox_information_fg.svg
        resources/icons/messagebox_question_bg.svg
        resources/icons/messagebox_question_fg.svg
        resources/icons/messagebox_warning_bg.svg
        resources/icons/messagebox_warning_fg.svg
        resources/themes/dark.json
        resources/themes/light.json)
qt_add_resources(glacier_qlementine qlementine_font_inter
    PREFIX "/qlementine/resources"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources"
    FILES
        resources/fonts/inter/Inter-Bold.ttf
        resources/fonts/inter/Inter-BoldItalic.ttf
        resources/fonts/inter/Inter-Regular.ttf
        resources/fonts/inter/Inter-Italic.ttf
        resources/fonts/inter/InterDisplay-Bold.ttf
        resources/fonts/inter/InterDisplay-BoldItalic.ttf
        resources/fonts/inter/InterDisplay-Regular.ttf
        resources/fonts/inter/InterDisplay-Italic.ttf)
qt_add_resources(glacier_qlementine qlementine_font_roboto
    PREFIX "/qlementine/resources"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources"
    FILES
        resources/fonts/roboto-mono/RobotoMono-Bold.ttf
        resources/fonts/roboto-mono/RobotoMono-BoldItalic.ttf
        resources/fonts/roboto-mono/RobotoMono-Italic.ttf
        resources/fonts/roboto-mono/RobotoMono-Regular.ttf)

generate_export_header(glacier_qlementine
    BASE_NAME QLEMENTINE
    EXPORT_FILE_NAME "${CMAKE_CURRENT_BINARY_DIR}/include/oclero/qlementine/qlementine_export.h"
    EXPORT_MACRO_NAME QLEMENTINE_EXPORT
    NO_EXPORT_MACRO_NAME QLEMENTINE_NO_EXPORT
    STATIC_DEFINE QLEMENTINE_STATIC_DEFINE)

target_include_directories(glacier_qlementine SYSTEM
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_BINARY_DIR}/include")
target_include_directories(glacier_qlementine PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(glacier_qlementine PUBLIC QLEMENTINE_STATIC_DEFINE)
target_link_libraries(glacier_qlementine PUBLIC Qt6::Core Qt6::Widgets Qt6::Svg)
target_compile_features(glacier_qlementine PUBLIC cxx_std_17)
set_target_properties(glacier_qlementine PROPERTIES
    AUTOMOC ON
    POSITION_INDEPENDENT_CODE ON)

# Third-party code: do not apply project warnings.
if(MSVC)
    target_compile_options(glacier_qlementine PRIVATE /W0 /utf-8)
else()
    target_compile_options(glacier_qlementine PRIVATE -w)
endif()
