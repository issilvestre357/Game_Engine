#pragma once

#include "Module.h"

#include <array>

class ImGuiPass;

class ModuleEditor : public Module
{
public:
	
	ModuleEditor();
	~ModuleEditor();

	bool init() override;
	void preRender() override;
	void render() override;
	bool cleanUp() override;

private:
	
	void drawMainMenu();
	void drawSamplerWindow();
	void drawConsole();
	void drawConfiguration();
	void drawAbout();
	void updateFpsHistory();

	std::unique_ptr<ImGuiPass> imgui;
	UINT imguiFontDescriptor = 0;

	bool showSamplerWindow	= true;
	bool showConsole		= true;
	bool showConfiguration	= false;
	bool showAbout			= false;

	static constexpr size_t FPS_HISTORY = 100;
	std::array<float, FPS_HISTORY> fpsHistory = {};
	std::array<float, FPS_HISTORY> msHistory = {};
};

