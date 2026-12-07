#pragma once
#include "Module.h"
#include <array>


class ImGuiPass;

class ModuleEditor : public Module
{
public:
	ModuleEditor();
	~ModuleEditor() override; 
	bool init() override;
	void preRender() override;
	void render() override;
	bool cleanUp() override;
private:
	void drawMainMenu();
	void drawTextureViewerOptions(); 
	void drawConsole();
	void drawConfiguration();
	void drawProperties();
	void drawAbout();
	void updateFpsHistory();
	std::unique_ptr<ImGuiPass> imgui;
	UINT imguiFontDescriptor = 0;
	bool showViewerOptions = true;
	bool showConsole = true;
	bool showConfiguration = false;
	bool showProperties = true;
	bool showAbout = false;
	static constexpr size_t FPS_HISTORY = 100;
	std::array<float, FPS_HISTORY> fpsHistory = {};
	std::array<float, FPS_HISTORY> msHistory = {};
};