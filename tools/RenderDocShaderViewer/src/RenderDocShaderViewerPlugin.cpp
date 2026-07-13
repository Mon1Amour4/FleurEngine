#include "RenderDocShaderViewerExtension.h"

extern "C" bool RegisterRenderDocShaderViewerExtension()
{
    return RenderDocShaderViewerExtension::Initialize();
}
