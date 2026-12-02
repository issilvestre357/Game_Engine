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
	const char* ENGINE_NAME		= "Pathogen Engine";
	const char* ENGINE_VERSION	= "v0.1";
	const char* AUTHOR			= "Ian Silvestre";
	const char* GITHUB_URL		= "https://github.com/issilvestre357/Game_Engine";
}

ModuleEditor::ModuleEditor() = default;
ModuleEditor::~ModuleEditor() = default;


bool ModuleEditor::init()
{
	ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
	imguiFontDescriptor = descriptors->allocate();

	imgui = std::make_unique<ImGuiPass>(app->getD3D12()->getDevice(), app->getD3D12()->getHWnd(), descriptors->getCPUHandle(imguiFontDescriptor), descriptors->getGPUHandle(imguiFontDescriptor));

	return true;
}

void ModuleEditor::preRender()
{
	imgui->startFrame();
	updateFpsHistory();

	drawMainMenu();
	if (showSamplerWindow)	{ drawSamplerWindow(); }
	if (showConsole)		{ drawConsole(); }
	if (showConfiguration)	{ drawConfiguration(); }
	if (showAbout)			{ drawAbout(); }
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
	fpsHistory.back()	= app->getFPS();
	msHistory.back()	= app->getAvgElapsedMs();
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
		ImGui::MenuItem("Sampler", nullptr, &showSamplerWindow);
		ImGui::MenuItem("Console", nullptr, &showConsole);
		ImGui::MenuItem("Configuration", nullptr, &showConfiguration);
		ImGui::EndMenu();
	}
	
	if (ImGui::BeginMenu("Help"))
	{
		if (ImGui::MenuItem("Open Github page"))
		{
			ShellExecuteA(nullptr, "open", GITHUB_URL, nullptr, nullptr, SW_SHOWNORMAL);
		}
		ImGui::MenuItem("About", nullptr, &showAbout);
		ImGui::EndMenu();
	}
	ImGui::EndMainMenuBar();
}

void ModuleEditor::drawSamplerWindow()
{
	ImGui::SetNextWindowPos(ImVec2(20.0f, 40.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(330.0f, 80.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Sampler", &showSamplerWindow))
	{
		ImGui::End();
		return;
	}
	ModuleRender* render = app->getRender();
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
		ImGui::PlotHistogram("##framerate", fpsHistory.data(), int(fpsHistory.size()), 0, title, 0.0f, 200.0f,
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
		if (ImGui::SliderFloat("FOV", &fovDegrees, 20.0f, 120.0f, "%.0f deg"))
		{
			camera->setFov(XMConvertToRadians(fovDegrees));
		}
		float speed = camera->getMoveSpeed();
		if (ImGui::SliderFloat("Move speed", &speed, 0.5f, 20.0f))
		{
			camera->setMoveSpeed(speed);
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
void ModuleEditor::drawAbout()
{
	// 15_Editor p.22: name, description, author, libraries, licence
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
