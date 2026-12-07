#include "Globals.h"
#include "ModuleRender.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "ModuleResources.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleSampler.h"
#include "ModuleCamera.h"
#include "DebugDrawPass.h"
#include "ReadData.h"
#include <filesystem>
ModuleRender::ModuleRender() = default;
ModuleRender::~ModuleRender() = default;
bool ModuleRender::init()
{
	if (!createRootSignature() || !createPipelineState() || !createQuad() || !loadTexture())
	{
		return false;
	}

	ModuleD3D12* d3d12 = app->getD3D12();
	debugDraw = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getQueue());
	return true;
}
bool ModuleRender::createRootSignature()
{
	CD3DX12_DESCRIPTOR_RANGE srvRange;
	srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);
	CD3DX12_DESCRIPTOR_RANGE samplerRange;
	samplerRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0);
	CD3DX12_ROOT_PARAMETER rootParameters[3] = {};
	rootParameters[0].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
	rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
	rootParameters[2].InitAsDescriptorTable(1, &samplerRange, D3D12_SHADER_VISIBILITY_PIXEL);
	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc;
	rootSignatureDesc.Init(_countof(rootParameters), rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	ComPtr<ID3DBlob> blob;
	ComPtr<ID3DBlob> errorBlob;
	if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errorBlob)))
	{
		LOG("Root signature error: %s", errorBlob ? static_cast<const char*>(errorBlob->GetBufferPointer()) :
			"unknown");
		return false;
	}
	if (FAILED(app->getD3D12()->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
	{
		LOG("CreateRootSignature failed");
		return false;
	}
	return true;
}
bool ModuleRender::createPipelineState()
{
	const D3D12_INPUT_ELEMENT_DESC inputLayout[] =
	{
	{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
	{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
	};
	// Compiled shaders (3_TheGraphicsPipeline p.44)
	const std::vector<uint8_t> vertexShader = DX::ReadData(L"QuadVS.cso");
	const std::vector<uint8_t> pixelShader = DX::ReadData(L"QuadPS.cso");
	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
	psoDesc.pRootSignature = rootSignature.Get();
	psoDesc.VS = { vertexShader.data(), vertexShader.size() };
	psoDesc.PS = { pixelShader.data(), pixelShader.size() };
	psoDesc.InputLayout = { inputLayout, _countof(inputLayout) };
	psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	psoDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
	psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
	psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
	psoDesc.SampleMask = UINT_MAX;
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.NumRenderTargets = 1;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
	psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
	psoDesc.SampleDesc = { 1, 0 };
	if (FAILED(app->getD3D12()->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pipelineState))))
	{
		LOG("CreateGraphicsPipelineState failed");
		return false;
	}
	return true;
}
bool ModuleRender::createQuad()
{
	static const Vertex vertices[] =
	{
	{ Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f, 1.2f) },
	{ Vector3(-1.0f, 1.0f, 0.0f), Vector2(-0.2f, -0.2f) },
	{ Vector3(1.0f, 1.0f, 0.0f), Vector2(1.2f, -0.2f) },
	{ Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f, 1.2f) },
	{ Vector3(1.0f, 1.0f, 0.0f), Vector2(1.2f, -0.2f) },
	{ Vector3(1.0f, -1.0f, 0.0f), Vector2(1.2f, 1.2f) },
	};
	vertexCount = _countof(vertices);
	vertexBuffer = app->getResources()->createDefaultBuffer(vertices, sizeof(vertices), L"Quad Vertex Buffer");
	if (!vertexBuffer)
	{
		return false;
	}

	vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = sizeof(vertices);
	vertexBufferView.StrideInBytes = sizeof(Vertex);
	quadCenter = Vector3::Zero;
	quadRadius = sqrtf(2.0f);
	app->getCamera()->setFocusTarget(quadCenter, quadRadius);
	return true;
}
bool ModuleRender::loadTexture()
{
	std::wstring path = L"Assets/dog.dds";
	if (!std::filesystem::exists(path))
	{
		path.clear();
		if (std::filesystem::exists(L"Assets"))
		{
			for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(L"Assets"))
			{
				std::wstring extension = entry.path().extension().wstring();
				for (wchar_t& c : extension) { c = static_cast<wchar_t>(towlower(c)); }
				if (extension == L".dds" || extension == L".png" || extension == L".jpg" ||
					extension == L".jpeg" || extension == L".tga" || extension == L".bmp")
				{
					path = entry.path().wstring();
					break;
				}
			}
		}
	}
	if (path.empty())
	{
		LOG("No texture found: put an image (dds/png/jpg/tga/bmp) in Game/Assets");
		return false;
	}
	if (!app->getResources()->createTextureFromFile(path, texture))
	{
		return false;
	}
	textureSRV = app->getShaderDescriptors()->createTextureSRV(texture.resource.Get());
	return true;
}
void ModuleRender::render()
{
	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
	const UINT width = d3d12->getWidth();
	const UINT height = d3d12->getHeight();
	BEGIN_EVENT(commandList, "Quad Pass");
	const D3D12_VIEWPORT viewport = { 0.0f, 0.0f, float(width), float(height), 0.0f, 1.0f };
	const D3D12_RECT scissor = { 0, 0, LONG(width), LONG(height) };
	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissor);
	commandList->SetGraphicsRootSignature(rootSignature.Get());
	ID3D12DescriptorHeap* heaps[] = { app->getShaderDescriptors()->getHeap(), app->getSampler()->getHeap() };
	commandList->SetDescriptorHeaps(_countof(heaps), heaps);
	commandList->SetGraphicsRootDescriptorTable(1, app->getShaderDescriptors()->getGPUHandle(textureSRV));
	commandList->SetGraphicsRootDescriptorTable(2, app->getSampler()->getGPUHandle(samplerType));
	commandList->SetPipelineState(pipelineState.Get());
	const Matrix& view = app->getCamera()->getView();
	const Matrix& proj = app->getCamera()->getProjection();
	const Matrix model = Matrix::Identity;
	const Matrix mvp = (model * view * proj).Transpose();
	commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
	commandList->DrawInstanced(vertexCount, 1, 0, 0);
	END_EVENT(commandList);


	if (showGrid)
	{
		dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::Gray);
	}
	if (showAxis)
	{
		dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);
	}
	debugDraw->record(commandList, width, height, view, proj);
}
