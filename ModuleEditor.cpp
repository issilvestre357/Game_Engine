#include "Globals.h"
#include "ModuleEditor.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleSampler.h"
#include "ModuleCamera.h"
#include "ModuleRender.h"
#include "ImGuiPass.h"
#include "Logger.h"
#include <algorithm>
#include <shellapi.h>


namespace
{
	const char* ENGINE_NAME = "Pathogen Engine"; 
	const char* ENGINE_VERSION = "v0.1";
	const char* AUTHOR = "Ian Silvestre";
	const char* GITHUB_URL = "https://github.com/issilvestre357/Game_Engine"; 
}
ModuleEditor::ModuleEditor() = default;
ModuleEditor::~ModuleEditor() = default;
bool ModuleEditor::init()
{
	ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
	imguiFontDescriptor = descriptors->allocate();
	imgui = std::make_unique<ImGuiPass>(app->getD3D12()->getDevice(), app->getD3D12()->getHWnd(),
		descriptors->getCPUHandle(imguiFontDescriptor),
		descriptors->getGPUHandle(imguiFontDescriptor));
	return true;
}
void ModuleEditor::preRender()
{
	imgui->startFrame();
	updateFpsHistory();
	drawMainMenu();
	if (showViewerOptions) { drawTextureViewerOptions(); }
	if (showConsole) { drawConsole(); }
	if (showConfiguration) { drawConfiguration(); }
	if (showProperties) { drawProperties(); }
	if (showAbout) { drawAbout(); }
}
void ModuleEditor::render()
{
	imgui->record(app->getD3D12()->getCommandList());
}

bool ModuleEditor::cleanUp()
{
	app->getD3D12()->flush();
	imgui.reset();
	return true;
}

void ModuleEditor::updateFpsHistory()
{
	std::rotate(fpsHistory.begin(), fpsHistory.begin() + 1, fpsHistory.end());
	std::rotate(msHistory.begin(), msHistory.begin() + 1, msHistory.end());
	fpsHistory.back() = app->getFPS();
	msHistory.back() = app->getAvgElapsedMs();
}

void ModuleEditor::drawMainMenu()
{
	if (!ImGui::BeginMainMenuBar())
	{
		return;
	}

	if (ImGui::BeginMenu("File"))
	{
		if (ImGui::MenuItem("Quit"))
		{
			PostMessage(app->getD3D12()->getHWnd(), WM_CLOSE, 0, 0);
		}
		ImGui::EndMenu();
	}

	if (ImGui::BeginMenu("Windows"))
	{
		ImGui::MenuItem("Texture Viewer Options", nullptr, &showViewerOptions);
		ImGui::MenuItem("Console", nullptr, &showConsole);
		ImGui::MenuItem("Configuration", nullptr, &showConfiguration);
		ImGui::MenuItem("Properties", nullptr, &showProperties);
		ImGui::EndMenu();
	}

	if (ImGui::BeginMenu("Help"))
	{
		if (ImGui::MenuItem("Open GitHub page"))
		{
			ShellExecuteA(nullptr, "open", GITHUB_URL, nullptr, nullptr, SW_SHOWNORMAL);
		}
		ImGui::MenuItem("About", nullptr, &showAbout);
		ImGui::EndMenu();
	}
	ImGui::EndMainMenuBar();

}
void ModuleEditor::drawTextureViewerOptions()
{
	ImGui::SetNextWindowPos(ImVec2(20.0f, 40.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(360.0f, 230.0f), ImGuiCond_FirstUseEver);
	
	if (!ImGui::Begin("Texture Viewer Options", &showViewerOptions))
	{
		ImGui::End();
		return;
	}

	ImGui::Text("FPS: %.1f (%.2f ms)", app->getFPS(), app->getAvgElapsedMs());

	const int fpsPresets[] = { 30, 60, 90, 120 };
	ImGui::Text("FPS cap:");
	for (int preset : fpsPresets)
	{
		ImGui::SameLine();
		char label[8];
		sprintf_s(label, "%d", preset);
		if (ImGui::Button(label))
		{
			app->setFpsLimit(preset);
		}
	}
	int fpsLimit = app->getFpsLimit();
	if (ImGui::SliderInt("Max FPS", &fpsLimit, Application::MIN_FPS_LIMIT, Application::MAX_FPS_LIMIT))
	{
		app->setFpsLimit(fpsLimit);
	}
	if (app->getD3D12()->getVSync())
	{
		ImGui::TextDisabled("VSync is on: FPS can't go above the monitor's refresh rate");
	}
	ImGui::Separator();

	ModuleRender* render = app->getRender();
	bool showGrid = render->getShowGrid();
	if (ImGui::Checkbox("Show grid", &showGrid))
	{
		render->setShowGrid(showGrid);
	}
	bool showAxis = render->getShowAxis();
	if (ImGui::Checkbox("Show axis", &showAxis))
	{
		render->setShowAxis(showAxis);
	}

	const char* samplerNames[] =
	{
	ModuleSampler::getName(ModuleSampler::Type::LinearWrap),
	ModuleSampler::getName(ModuleSampler::Type::LinearClamp),
	ModuleSampler::getName(ModuleSampler::Type::PointWrap),
	ModuleSampler::getName(ModuleSampler::Type::PointClamp),
	};
	int currentSampler = static_cast<int>(render->getSamplerType());
	if (ImGui::Combo("Sampler", &currentSampler, samplerNames, IM_ARRAYSIZE(samplerNames)))
	{
		render->setSamplerType(static_cast<ModuleSampler::Type>(currentSampler));
	}
	ImGui::End();
}
void ModuleEditor::drawConsole()
{
	const ImVec2 screen = ImGui::GetMainViewport()->WorkSize;
	ImGui::SetNextWindowPos(ImVec2(20.0f, screen.y - 220.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(600.0f, 200.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Console", &showConsole))
	{
		ImGui::End();
		return;
	}
	if (ImGui::Button("Clear"))
	{
		Logger::get().clear();
	}
	ImGui::Separator();
	ImGui::BeginChild("ConsoleScroll", ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
	for (const std::string& line : Logger::get().getLines())
	{
		ImGui::TextUnformatted(line.c_str());
	}
	if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
	{
		ImGui::SetScrollHereY(1.0f);
	}
	ImGui::EndChild();
	ImGui::End();
}
void ModuleEditor::drawConfiguration()
{
	const ImVec2 screen = ImGui::GetMainViewport()->WorkSize;
	ImGui::SetNextWindowPos(ImVec2(screen.x - 360.0f, 240.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(340.0f, 420.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Configuration", &showConfiguration))
	{
		ImGui::End();
		return;
	}
	ModuleD3D12* d3d12 = app->getD3D12();
	if (ImGui::CollapsingHeader("Application", ImGuiTreeNodeFlags_DefaultOpen))
	{
		char title[64];
		sprintf_s(title, "Framerate %.1f", fpsHistory.back());
		ImGui::PlotHistogram("##framerate", fpsHistory.data(), int(fpsHistory.size()), 0, title, 0.0f, float(Application::MAX_FPS_LIMIT),
			ImVec2(310, 100));
		sprintf_s(title, "Milliseconds %.1f", msHistory.back());
		ImGui::PlotHistogram("##milliseconds", msHistory.data(), int(msHistory.size()), 0, title, 0.0f, 40.0f,
			ImVec2(310, 100));
		ImGui::Text("Engine init time: %.1f ms", app->getInitTimeMs());
	}
	if (ImGui::CollapsingHeader("Window"))
	{
		ImGui::Text("Size: %u x %u", d3d12->getWidth(), d3d12->getHeight());
		bool vsync = d3d12->getVSync();
		if (ImGui::Checkbox("VSync", &vsync))
		{
			d3d12->setVSync(vsync);
		}
	}
	if (ImGui::CollapsingHeader("Camera"))
	{
		ModuleCamera* camera = app->getCamera();
		float fovDegrees = XMConvertToDegrees(camera->getFov());
		
		if (ImGui::SliderFloat("Horizontal FOV", &fovDegrees, 40.0f, 120.0f, "%.0f deg"))
		{
			camera->setFov(XMConvertToRadians(fovDegrees));
		}

		ImGui::Text("Vertical FOV: %.0f deg (follows the window shape)", XMConvertToDegrees(camera->getVerticalFov()));
		float nearPlane = camera->getNearPlane();
		float farPlane = camera->getFarPlane();
		const bool nearChanged = ImGui::SliderFloat("Near plane", &nearPlane, 0.01f, 5.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
		const bool farChanged = ImGui::SliderFloat("Far plane", &farPlane, 10.0f, 5000.0f, "%.0f", ImGuiSliderFlags_Logarithmic);
		if (nearChanged || farChanged)
		{
			camera->setPlaneDistances(nearPlane, farPlane);
		}
		float speed = camera->getMoveSpeed();

		if (ImGui::SliderFloat("Move speed", &speed, 0.5f, 20.0f))
		{
			camera->setMoveSpeed(speed);
		}
		float sensitivity = camera->getRotationSpeed();


		if (ImGui::SliderFloat("Mouse sensitivity", &sensitivity, 0.001f, 0.01f, "%.3f"))
		{
			camera->setRotationSpeed(sensitivity);
		}

	}
	if (ImGui::CollapsingHeader("Hardware"))
	{
		SYSTEM_INFO systemInfo = {};
		GetSystemInfo(&systemInfo);
		MEMORYSTATUSEX memory = {};
		memory.dwLength = sizeof(memory);
		GlobalMemoryStatusEx(&memory);
		const DXGI_ADAPTER_DESC1& gpu = d3d12->getAdapterDesc();
		ImGui::Text("CPU cores: %u", systemInfo.dwNumberOfProcessors);
		ImGui::Text("System RAM: %.1f GB", double(memory.ullTotalPhys) / (1024.0 * 1024.0 * 1024.0));
		ImGui::Text("GPU: %ls", gpu.Description);
		ImGui::Text("VRAM: %.0f MB", double(gpu.DedicatedVideoMemory) / (1024.0 * 1024.0));
	}
	ImGui::End();

}
void ModuleEditor::drawProperties()
{
	const ImVec2 screen = ImGui::GetMainViewport()->WorkSize;
	ImGui::SetNextWindowPos(ImVec2(screen.x - 360.0f, 40.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(340.0f, 180.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Properties", &showProperties))
	{
		ImGui::End();
		return;
	}


	const Texture& texture = app->getRender()->getTexture();
	ImGui::Text("Texture: %ls", texture.path.c_str());
	ImGui::Text("Size: %u x %u", texture.width, texture.height);
	ImGui::Text("Mip levels: %u", texture.mipLevels);
	ImGui::Text("DXGI format: %d", int(texture.format));
	ImGui::Separator();
	const Vector3& cameraPosition = app->getCamera()->getPosition();
	ImGui::Text("Camera position: %.2f, %.2f, %.2f", cameraPosition.x, cameraPosition.y, cameraPosition.z);
	ImGui::Text("Sampler: %s", ModuleSampler::getName(app->getRender()->getSamplerType()));
	ImGui::End();
}
void ModuleEditor::drawAbout()
{
	if (!ImGui::Begin("About", &showAbout, ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::End();
		return;
	}


	ImGui::Text("%s %s", ENGINE_NAME, ENGINE_VERSION);
	ImGui::Text("A DirectX 12 quad and texture viewer.");
	ImGui::Text("Author: %s", AUTHOR);
	ImGui::Separator();
	ImGui::Text("Libraries:");
	ImGui::BulletText("DirectX 12");
	ImGui::BulletText("Dear ImGui %s", IMGUI_VERSION);
	ImGui::BulletText("DirectXTex, DirectXTK (SimpleMath, Keyboard, Mouse)");
	ImGui::BulletText("debug-draw");
	ImGui::Separator();
	ImGui::Text("Licence: MIT");
	ImGui::End();
}