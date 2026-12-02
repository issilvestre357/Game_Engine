#pragma once

#include "Module.h"

class ModuleShaderDescriptors : public Module
{
public:
	bool init() override;

	UINT allocate();
	UINT createTextureSRV(ID3D12Resource* texture);

	D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(UINT index) const;
	D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(UINT index) const;
	ID3D12DescriptorHeap* getHeap() const { return heap.Get(); }

private:
	static constexpr UINT MAX_DESCRIPTORS = 256;

	ComPtr<ID3D12DescriptorHeap> heap;
	UINT descriptorSize = 0;
	UINT nextFree = 0;
};