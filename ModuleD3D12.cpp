#include "Globals.h"
#include "ModuleD3D12.h"

#include <algorithm>

ModuleD3D12::ModuleD3D12(HWND hWnd) : hWnd(hWnd)
{

}

bool ModuleD3D12::init()
{
	RECT rect = {};
	GetClientRect(hWnd, &rect);
	width = std::max<LONG>(rect.right - rect.left, 1);
	height = std::max<LONG>(rect.bottom - rect.top, 1);

	return createDevice()
		&& createCommandObjects()
		&& createSwapChain()
		&& createRenderTargets()
		&& createDepthBuffer();

}

bool ModuleD3D12::createDevice()
{
	UINT factoryFlags = 0;

#ifdef _DEBUG

	ComPtr<ID3D12Debug> debugController;
	if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
	{
		debugController->EnableDebugLayer();
		factoryFlags = DXGI_CREATE_FACTORY_DEBUG;
	}
	else
	{
		LOG("D3D12 debug layer not available");
	}
#endif

	if (FAILED(CreateDXGIFactory2(factoryFlags, IID_PPV_ARGS(&factory))))
	{
		LOG("CreateDXGIFactory2 failed");
		return false;
	}

	if (FAILED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter))))

	{
		LOG("no GPU adapter found");
		return false;
	}
	adapter->GetDesc1(&adapterDesc);

	if (FAILED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device))))
	{
		LOG("D3D12CreativeDevice failed");
		return false;
	}
	device->SetName(L"Main Device");

#ifdef _DEBUG
	ComPtr<ID3D12InfoQueue> infoQueue;
	if (IsDebuggerPresent() && SUCCEEDED(device.As(&infoQueue)))
	{
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
	}
#endif 
	return true;
}
bool ModuleD3D12::createCommandObjects()
{
	
	D3D12_COMMAND_QUEUE_DESC queueDesc = {};
	queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	if (FAILED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue))))
	{
		LOG("CreateCommandQueue failed");
		return false;
	}
	
	for (ComPtr<ID3D12CommandAllocator>& allocator : allocators)
	{
		if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator))))
		{
			LOG("CreateCommandAllocator failed");
			return false;
		}
	}
	
	if (FAILED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE,
		IID_PPV_ARGS(&commandList))))
	{
		LOG("CreateCommandList1 failed");
		return false;
	}
	
	if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence))))
	{
		LOG("CreateFence failed");
		return false;
	}
	fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	return fenceEvent != nullptr;
}
bool ModuleD3D12::createSwapChain()
{
	
	DXGI_SWAP_CHAIN_DESC1 desc = {};
	desc.Width = width;
	desc.Height = height;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.Stereo = FALSE;
	desc.SampleDesc = { 1, 0 };
	desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	desc.BufferCount = FRAMES_IN_FLIGHT;
	desc.Scaling = DXGI_SCALING_STRETCH;
	desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	desc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	desc.Flags = 0;
	ComPtr<IDXGISwapChain1> swapChain1;
	if (FAILED(factory->CreateSwapChainForHwnd(queue.Get(), hWnd, &desc, nullptr, nullptr, &swapChain1)))
	{
		LOG("CreateSwapChainForHwnd failed");
		return false;
	}
	factory->MakeWindowAssociation(hWnd, DXGI_MWA_NO_ALT_ENTER);
	
	return SUCCEEDED(swapChain1.As(&swapChain));
}
bool ModuleD3D12::createRenderTargets()
{
	
	if (!rtvHeap)
	{
		D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
		heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		heapDesc.NumDescriptors = FRAMES_IN_FLIGHT;
		if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&rtvHeap))))
		{
			LOG("Create RTV heap failed");
			return false;
		}
		rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	}
	for (UINT i = 0; i < FRAMES_IN_FLIGHT; ++i)
	{
		if (FAILED(swapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i]))))
		{
			LOG("GetBuffer failed");
			return false;
		}
		backBuffers[i]->SetName(L"Back Buffer");
		CD3DX12_CPU_DESCRIPTOR_HANDLE handle(rtvHeap->GetCPUDescriptorHandleForHeapStart(), i, rtvDescriptorSize);
		device->CreateRenderTargetView(backBuffers[i].Get(), nullptr, handle);
	}
	return true;
}
bool ModuleD3D12::createDepthBuffer()
{
	
	if (!dsvHeap)
	{
		D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
		heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		heapDesc.NumDescriptors = 1;
		if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&dsvHeap))))
		{
			LOG("Create DSV heap failed");
			return false;
		}
	}
	
	const CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_DEFAULT);
	const CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, width, height, 1, 1, 1, 0,D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
	D3D12_CLEAR_VALUE clearValue = {};
	clearValue.Format = DXGI_FORMAT_D32_FLOAT;
	clearValue.DepthStencil.Depth = 1.0f;
	if (FAILED(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_DEPTH_WRITE,
		&clearValue, IID_PPV_ARGS(&depthBuffer))))
	{
		LOG("Create depth buffer failed");
		return false;
	}
	depthBuffer->SetName(L"Depth Buffer");
	device->CreateDepthStencilView(depthBuffer.Get(), nullptr, getDepthStencilDescriptor());
	return true;
}
D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getRenderTargetDescriptor() const
{
	return CD3DX12_CPU_DESCRIPTOR_HANDLE(rtvHeap->GetCPUDescriptorHandleForHeapStart(), currentIndex,rtvDescriptorSize);
}
D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getDepthStencilDescriptor() const
{
	return dsvHeap->GetCPUDescriptorHandleForHeapStart();
}
void ModuleD3D12::waitForFence(uint64_t value)
{
	// 1_Commands p.28-29
	if (fence->GetCompletedValue() < value)
	{
		fence->SetEventOnCompletion(value, fenceEvent);
		WaitForSingleObject(fenceEvent, INFINITE);
	}
}
void ModuleD3D12::flush()
{
	// 2_ResourceCreation p.25
	if (!queue || !fence || !fenceEvent)
	{
		return;
	}
	queue->Signal(fence.Get(), ++fenceValue);
	waitForFence(fenceValue);
}
void ModuleD3D12::preRender()
{
	
	currentIndex = swapChain->GetCurrentBackBufferIndex();
	waitForFence(frameFenceValues[currentIndex]);
	allocators[currentIndex]->Reset();
	commandList->Reset(allocators[currentIndex].Get(), nullptr);
	const CD3DX12_RESOURCE_BARRIER toRenderTarget = CD3DX12_RESOURCE_BARRIER::Transition(
	backBuffers[currentIndex].Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &toRenderTarget);
	const D3D12_CPU_DESCRIPTOR_HANDLE rtv = getRenderTargetDescriptor();
	const D3D12_CPU_DESCRIPTOR_HANDLE dsv = getDepthStencilDescriptor();
	const float clearColor[] = { 0.2f, 0.2f, 0.2f, 1.0f };
	commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);
}
void ModuleD3D12::postRender()
{
	
	const CD3DX12_RESOURCE_BARRIER toPresent = CD3DX12_RESOURCE_BARRIER::Transition(
	backBuffers[currentIndex].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &toPresent);
	commandList->Close();
	ID3D12CommandList* lists[] = { commandList.Get() };
	queue->ExecuteCommandLists(1, lists);
	swapChain->Present(vsync ? 1 : 0, 0);
	queue->Signal(fence.Get(), ++fenceValue);
	frameFenceValues[currentIndex] = fenceValue;
}
void ModuleD3D12::resize(UINT newWidth, UINT newHeight)
{
	
	if (!swapChain || newWidth == 0 || newHeight == 0 || (newWidth == width && newHeight == height))
	{
		return;
	}
	flush();
	
	for (ComPtr<ID3D12Resource>& buffer : backBuffers)
	{
		buffer.Reset();
	}
	depthBuffer.Reset();
	if (FAILED(swapChain->ResizeBuffers(FRAMES_IN_FLIGHT, newWidth, newHeight, DXGI_FORMAT_R8G8B8A8_UNORM, 0)))
	{
		LOG("ResizeBuffers failed");
		return;
	}
	width = newWidth;
	height = newHeight;
	currentIndex = swapChain->GetCurrentBackBufferIndex();
	createRenderTargets();
	createDepthBuffer();
}
bool ModuleD3D12::cleanUp()
{
	flush();
	if (fenceEvent)
	{
		CloseHandle(fenceEvent);
		fenceEvent = nullptr;
	}
	return true;

}