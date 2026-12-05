add_library(glacier_canvas STATIC
    include/glacier/canvas/BoardItems.h
    include/glacier/canvas/BoardScene.h
    include/glacier/canvas/BoardView.h
    include/glacier/canvas/ConnectorItem.h
    include/glacier/canvas/ImageCache.h
    include/glacier/canvas/TransformTool.h
    src/BoardItems.cpp
    src/BoardScene.cpp
    src/BoardView.cpp
    src/ConnectorItem.cpp
    src/ImageCache.cpp
    src/TransformTool.cpp)
add_library(glacier::canvas ALIAS glacier_canvas)

glacier_configure_target(glacier_canvas)
target_include_directories(glacier_canvas PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(glacier_canvas PUBLIC glacier::editing glacier::io Qt6::Widgets)
