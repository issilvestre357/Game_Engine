#pragma once
#include "Module.h"
#include "ModuleResources.h" 
#include "ModuleSampler.h" 



class DebugDrawPass;
class ModuleRender : public Module
{
public:
	ModuleRender();
	~ModuleRender() override; 
	bool init() override;
	void render() override;
	bool getShowGrid() const { return showGrid; }
	void setShowGrid(bool show) { showGrid = show; }
	bool getShowAxis() const { return showAxis; }
	void setShowAxis(bool show) { showAxis = show; }
	ModuleSampler::Type getSamplerType() const { return samplerType; }
	void setSamplerType(ModuleSampler::Type type) { samplerType = type; }
	const Texture& getTexture() const { return texture; }
	const Vector3& getQuadCenter() const { return quadCenter; }
	float getQuadRadius() const { return quadRadius; }
private:
	struct Vertex
	{
		Vector3 position;
		Vector2 uv;
	};
	bool createRootSignature();
	bool createPipelineState();
	bool createQuad();
	bool loadTexture();
	ComPtr<ID3D12RootSignature> rootSignature;
	ComPtr<ID3D12PipelineState> pipelineState;
	ComPtr<ID3D12Resource> vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
	UINT vertexCount = 0;
	Texture texture;
	UINT textureSRV = 0;
	std::unique_ptr<DebugDrawPass> debugDraw;
	Vector3 quadCenter = Vector3::Zero;
	float quadRadius = 0.0f;
	bool showGrid = true;
	bool showAxis = true;
	ModuleSampler::Type samplerType = ModuleSampler::Type::LinearWrap;
};