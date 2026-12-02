#include "Globals.h"
#include "ModuleSampler.h"

#include "Application.h"
#include "ModuleD3D12.h"

namespace
{
	D3D12_SAMPLER_DESC makeSampler(D3D12_FILTER filter, D3D12_TEXTURE_ADDRESS_MODE address)
	{
		D3D12_SAMPLER_DESC desc = {};
		desc.Filter				= filter;
		desc.AddressU			= address;
		desc.AddressV			= address;
		desc.AddressW			= address;
		desc.MipLODBias			= 0.0f;
		desc.MaxAnisotropy		= 1;
		desc.ComparisonFunc		= D3D12_COMPARISON_FUNC_NEVER;
		desc.MinLOD				= 0.0f;
		desc.MaxLOD				= D3D12_FLOAT32_MAX;
		return desc;

	}
}

bool ModuleSampler::init()
{
	ID3D12Device4* device = app->getD3D12()->getDevice();

	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
	heapDesc.NumDescriptors = static_cast<UINT>(Type::Count);
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

	if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&heap))))
	{
		LOG("Create sampler heap failed");
		return false;
	}
	heap->SetName(L"Sampler Heap");
	descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

	const D3D12_SAMPLER_DESC samplers[] =
	{
		makeSampler(D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP),
		makeSampler(D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_CLAMP),
		makeSampler(D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_WRAP),
		makeSampler(D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_CLAMP),
	};

	for (UINT i = 0; i < static_cast<UINT>(Type::Count); ++i)
	{
		const CD3DX12_CPU_DESCRIPTOR_HANDLE handle(heap->GetCPUDescriptorHandleForHeapStart(), static_cast<INT>(i), descriptorSize);
		device->CreateSampler(&samplers[i], handle);
	}
	return true;
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleSampler::getGPUHandle(Type type) const
{
	return CD3DX12_GPU_DESCRIPTOR_HANDLE(heap->GetGPUDescriptorHandleForHeapStart(), static_cast<INT>(type), descriptorSize);
}

const char* ModuleSampler::getName(Type type)
{
	switch (type)
	{
	case Type::LinearWrap:	return "Linear / Wrap";
	case Type::LinearClamp: return "Linear / Clamp";
	case Type::PointWrap:	return "Point / Wrap";
	case Type::PointClamp:	return "Point / Clamp";
	default:				return "Unknown";
	}
}