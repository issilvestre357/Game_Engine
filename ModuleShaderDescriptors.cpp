#include "Globals.h"
#include "ModuleShaderDescriptors.h"

#include "Application.h"
#include "ModuleD3D12.h"

bool ModuleShaderDescriptors::init()
{
	ID3D12Device4* device = app->getD3D12()->getDevice();

	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	heapDesc.NumDescriptors = MAX_DESCRIPTORS;
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

	if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&heap))))
	{
		LOG("Create shader-visible descriptor heap failed");
		return false;
	}
	heap->SetName(L"Shader Descriptors Heap");

	descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	return true;
}

UINT ModuleShaderDescriptors::allocate()
{
	assert(nextFree < MAX_DESCRIPTORS && "Shader descriptor heap is full");
	return nextFree++;
}

UINT ModuleShaderDescriptors::createTextureSRV(ID3D12Resource* texture)
{
	const UINT index = allocate();

	app->getD3D12()->getDevice()->CreateShaderResourceView(texture, nullptr, getCPUHandle(index));
	return index;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getCPUHandle(UINT index) const
{
	return CD3DX12_CPU_DESCRIPTOR_HANDLE(heap->GetCPUDescriptorHandleForHeapStart(), static_cast<INT>(index), descriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getGPUHandle(UINT index) const
{
	return CD3DX12_GPU_DESCRIPTOR_HANDLE(heap->GetGPUDescriptorHandleForHeapStart(), static_cast<INT>(index), descriptorSize);
}
