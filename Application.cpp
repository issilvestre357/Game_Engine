#include "Globals.h"
#include "Application.h"
#include "ModuleInput.h"
#include "ModuleD3D12.h"
#include "ModuleResources.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleSampler.h"
#include "ModuleCamera.h"
#include "ModuleRender.h"
#include "ModuleEditor.h"
#include "Timer.h"
#include <thread>
#include <timeapi.h>

#pragma comment(lib, "winmm.lib")


Application::Application(int argc, wchar_t** argv, void* hWnd)
{
    addModule<ModuleInput>((HWND)hWnd);
    d3d12 = addModule<ModuleD3D12>((HWND)hWnd);
    resources = addModule<ModuleResources>();
    shaderDescriptors = addModule<ModuleShaderDescriptors>();
    sampler = addModule<ModuleSampler>();
	camera = addModule<ModuleCamera>();
    render = addModule<ModuleRender>();
    editor = addModule<ModuleEditor>();

    // Make Sleep accurate to ~1 ms (Windows default is ~15.6 ms) so the FPS cap is precise
    timeBeginPeriod(1);
}

Application::~Application()
{
    cleanUp();
    timeEndPeriod(1);

	while(!modules.empty())
    {
        modules.pop_back();
    }
}
 
bool Application::init()
{
    Timer initTimer;
    initTimer.start();
    
    bool ret = true;

	for(auto it = modules.begin(); it != modules.end() && ret; ++it)
		ret = (*it)->init();

    initTimeMs = initTimer.stop();
    LOG("Engine init took %.1f ms", initTimeMs);

    lastMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

	return ret;
}

void Application::update()
{
    
    if (updating)
    {
        return;
    }
    updating = true;
    using namespace std::chrono_literals;
    const std::chrono::steady_clock::time_point frameStart = std::chrono::steady_clock::now();

    
    uint64_t currentMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    elapsedMilis = currentMilis - lastMilis;
    lastMilis = currentMilis;
    tickSum -= tickList[tickIndex];
    tickSum += elapsedMilis;
    tickList[tickIndex] = elapsedMilis;
    tickIndex = (tickIndex + 1) % MAX_FPS_TICKS;

    if (!app->paused)
    {
        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->update();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->preRender();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->render();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->postRender();
    }

    waitForFrameLimit(frameStart);
    updating = false;
}

void Application::waitForFrameLimit(std::chrono::steady_clock::time_point frameStart) const
{
    using namespace std::chrono;
    const steady_clock::time_point frameEnd = frameStart + duration_cast<steady_clock::duration>(duration<double>(1.0 / double(fpsLimit)));

    // Sleep through most of the remaining time (frees the CPU), then wait out the last millisecond precisely
    const steady_clock::time_point sleepEnd = frameEnd - milliseconds(1);
    if (steady_clock::now() < sleepEnd)
    {
        std::this_thread::sleep_until(sleepEnd);
    }
    while (steady_clock::now() < frameEnd)
    {
        std::this_thread::yield();
    }
}

bool Application::cleanUp()
{
	bool ret = true;

	for(auto it = modules.rbegin(); it != modules.rend() && ret; ++it)
		ret = (*it)->cleanUp();

	return ret;
}
