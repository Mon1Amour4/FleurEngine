#include <Application.h>
#include <EntryPoint.h>

int APIENTRY FleurMain(HINSTANCE hInst, HINSTANCE hInstPrev, PSTR cmdline, int cmdshow)
{
    UNUSED(hInst);
    UNUSED(hInstPrev);
    UNUSED(cmdline);
    UNUSED(cmdshow);

    AllocConsole();
    FILE* stream;
    assert(freopen_s(&stream, "CONOUT$", "w", stdout) == 0);
    assert(freopen_s(&stream, "CONOUT$", "w", stderr) == 0);

    Fleur::Log::Init();

    Fleur::Application::ApplicationBootSettings settings{};
    settings.Renderer = Fleur::Graphics::EGraphicsAPI::Vulkan;
    settings.Vsync = false;
    settings.FixedDt = 0.025f;
    settings.WindowProperties.x = 100;
    settings.WindowProperties.y = 100;
    settings.WindowProperties.CanFullscreen = false;
    settings.ssaoKernelVecs = 24;
    settings.enableSSAO = true;

    settings.maxPointLights = 100;
    settings.directionalLightSampling = Fleur::Graphics::LightSampling::NoiseTexture;
    settings.pointLightSampling = Fleur::Graphics::LightSampling::NoiseTexture;

    Fleur::Application::instance().Init(settings);
    Fleur::Application::instance().Run();

    FreeConsole();

    return 0;
}
