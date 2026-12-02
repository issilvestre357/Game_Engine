#pragma once

#include "Module.h"

class ModuleSampler : public Module
{
public:
	enum class Type { LinearWrap, LinearClamp, PointWrap, PointClamp, Count };

	bool init() override;

	D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(Type type) const;
	ID3D12DescriptorHeap*		getHeap() const { return heap.Get(); }
	static const char*			getName(Type type);

private:
	ComPtr<ID3D12DescriptorHeap> heap;
	UINT descriptorSize = 0;
};