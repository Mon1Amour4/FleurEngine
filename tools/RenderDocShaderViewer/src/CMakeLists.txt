add_library(RenderDocShaderViewerExtension SHARED
    RenderDocShaderViewerPlugin.cpp
    RenderDocShaderViewerExtension.cpp
    RenderDocShaderViewerExtension.h
)

target_compile_features(RenderDocShaderViewerExtension PRIVATE cxx_std_20)
set_target_properties(RenderDocShaderViewerExtension PROPERTIES FOLDER "Tools")
