# Vendored qlementine-icons 1.16.1 (MIT), commit e7cf96d0c60836b285f117cede9ed8c4113ebfa8.
# See docs/DEPENDENCIES.md for provenance. Only sources/ is vendored (as
# include/, src/, resources/); this file replaces upstream's CMake: one static
# library, no install or export rules.

file(GLOB_RECURSE _qlementine_icon_svgs CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/*.svg")

add_library(glacier_qlementine_icons STATIC
    include/oclero/qlementine/icons/Icons12.hpp
    include/oclero/qlementine/icons/Icons16.hpp
    include/oclero/qlementine/icons/Icons24.hpp
    include/oclero/qlementine/icons/Icons32.hpp
    include/oclero/qlementine/icons/QlementineIcons.hpp
    src/icons/QlementineIcons.cpp)
add_library(glacier::qlementine_icons ALIAS glacier_qlementine_icons)

qt_add_resources(glacier_qlementine_icons qlementine_icons
    PREFIX "/qlementine/icons"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons"
    FILES ${_qlementine_icon_svgs})

target_include_directories(glacier_qlementine_icons SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(glacier_qlementine_icons PUBLIC Qt6::Core Qt6::Gui PRIVATE Qt6::Svg)
target_compile_features(glacier_qlementine_icons PUBLIC cxx_std_17)
set_target_properties(glacier_qlementine_icons PROPERTIES
    AUTOMOC ON
    POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    target_compile_options(glacier_qlementine_icons PRIVATE /W0 /utf-8)
else()
    target_compile_options(glacier_qlementine_icons PRIVATE -w)
endif()
