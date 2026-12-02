#pragma once

#include "Module.h"
#include <dxgi1_6.h>
#include <array>

class ModuleD3D12 : public Module
{
public:
	explicit ModuleD3D12(HWND hWnd);

	bool init() override;
	void preRender() override;
	void postRender() override;
	bool cleanUp() override;

	void resize(UINT newWidth, UINT newHeight);
	void flush();

	ID3D12Device4*						getDevice() const		{ return device.Get(); }
	ID3D12CommandQueue*					getQueue() const		{ return queue.Get(); }
	ID3D12GraphicsCommandList*			getCommandList() const	{ return commandList.Get();  }
	D3D12_CPU_DESCRIPTOR_HANDLE			getRenderTargetDescriptor() const;
	D3D12_CPU_DESCRIPTOR_HANDLE			getDepthStencilDescriptor() const;
	const DXGI_ADAPTER_DESC1&			getAdapterDesc() const	{ return adapterDesc; }
	HWND								getHWnd() const			{ return hWnd;  }
	UINT								getWidth() const		{ return width;  }
	UINT								getHeight() const		{ return height;  }
	bool								getVSync() const		{ return vsync;  }
	void								setVSync(bool enabled)	{ vsync = enabled;  }
	
private:

	bool createDevice();
	bool createCommandObjects();
	bool createSwapChain();
	bool createRenderTargets();
	bool createDepthBuffer();
	void waitForFence(uint64_t value);
	
	HWND hWnd = nullptr;
	UINT width = 0;
	UINT height = 0;
	bool vsync = true;

	ComPtr<IDXGIFactory6>				factory;
	ComPtr<IDXGIAdapter1>				adapter;
	DXGI_ADAPTER_DESC1					adapterDesc = {};
	ComPtr<ID3D12Device4>				device;
	ComPtr<ID3D12CommandQueue>			queue;
	ComPtr<IDXGISwapChain3>				swapChain;

	std::array<ComPtr<ID3D12Resource>, FRAMES_IN_FLIGHT> backBuffers;
	ComPtr<ID3D12DescriptorHeap>	rtvHeap;
	UINT							rtvDescriptorSize = 0;

	ComPtr<ID3D12Resource>			depthBuffer;
	ComPtr<ID3D12DescriptorHeap>	dsvHeap;

	std::array<ComPtr<ID3D12CommandAllocator>, FRAMES_IN_FLIGHT> allocators;
	ComPtr<ID3D12GraphicsCommandList> commandList;

	ComPtr<ID3D12Fence>						fence;
	HANDLE									fenceEvent = nullptr;
	uint64_t								fenceValue = 0;
	std::array<uint64_t,FRAMES_IN_FLIGHT>	frameFenceValues = {};
	UINT									currentIndex = 0;


};

