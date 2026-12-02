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

	ModuleSampler::Type getSamplerType() const { return samplerType; }
	void setSamplerType(ModuleSampler::Type type) { samplerType = type; }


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
	
	ComPtr<ID3D12Resource>		vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW	vertexBufferView = {};
	UINT						vertexCount = 0;
	Texture						texture;
	UINT						textureSRV = 0;

	std::unique_ptr<DebugDrawPass> debugDraw;

	ModuleSampler::Type samplerType = ModuleSampler::Type::LinearWrap;
};
