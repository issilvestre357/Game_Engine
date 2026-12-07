#pragma once

#include "Globals.h"

#include <array>
#include <vector>
#include <chrono>
#include <memory>

class Module;
class ModuleInput;
class ModuleD3D12;
class ModuleResources;
class ModuleShaderDescriptors;
class ModuleSampler;
class ModuleCamera;
class ModuleRender;
class ModuleEditor;

class Application
{
public:

	Application(int argc, wchar_t** argv, void* hWnd);
	~Application();

	bool         init();
	void         update();
	bool         cleanUp();

    
    float                       getFPS() const { return tickSum > 0 ? 1000.0f * float(MAX_FPS_TICKS) / float(tickSum) : 0.0f; }
    float                       getAvgElapsedMs() const { return tickSum / float(MAX_FPS_TICKS); }
    uint64_t                    getElapsedMilis() const { return elapsedMilis; }
    double                      getInitTimeMs() const { return initTimeMs; }



    bool                        isPaused() const { return paused; }
    bool                        setPaused(bool p) { paused = p; return paused; }

    ModuleD3D12*                getD3D12() const { return d3d12; }
    ModuleResources*            getResources() const { return resources;  }
    ModuleShaderDescriptors*    getShaderDescriptors() const { return shaderDescriptors;  }
    ModuleSampler*              getSampler() const { return sampler;  }
    ModuleCamera*               getCamera() const { return camera; }
    ModuleRender*               getRender() const { return render; }
    ModuleEditor*               getEditor() const { return editor; }



private:
    template<class T, class... Args>
    T* addModule(Args&&... args)
    { 
        std::unique_ptr<T> module = std::make_unique<T>(std::forward<Args>(args)...);
        T* raw = module.get();
        modules.push_back(std::move(module));
        return raw;
    }


    enum { MAX_FPS_TICKS = 30 };
    typedef std::array<uint64_t, MAX_FPS_TICKS> TickList;

    std::vector<std::unique_ptr<Module>> modules;
    
    ModuleD3D12*                    d3d12 = nullptr;
    ModuleResources*                resources = nullptr;
    ModuleShaderDescriptors*        shaderDescriptors = nullptr;
    ModuleSampler*                  sampler = nullptr;
    ModuleCamera*                   camera = nullptr;
    ModuleRender*                   render = nullptr;
    ModuleEditor*                   editor = nullptr;

    uint64_t  lastMilis = 0;
    TickList  tickList;
    uint64_t  tickIndex;
    uint64_t  tickSum = 0;
    uint64_t  elapsedMilis = 0;
    double    initTimeMs = 0.0;
    bool      paused = false;
    bool      updating = false;
};

extern Application* app;
