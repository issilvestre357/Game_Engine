#pragma once

#include "Module.h"

#include <string>



struct Texture
{
	ComPtr<ID3D12Resource> resource;
	UINT width = 0;
	UINT height = 0;
	UINT mipLevels = 0;
	DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
	std::wstring path;
};

class ModuleResources : public Module
{
public:
	bool init() override;

	ComPtr<ID3D12Resource>	createUploadBuffer(const void* data, size_t size, const wchar_t* name);
	ComPtr<ID3D12Resource>	createDefaultBuffer(const void* data, size_t size, const wchar_t* name);
	bool					createTextureFromFile(const std::wstring& path, Texture& outTexture);

private:
	void beginUpload();
	void executeAndWait();

	ComPtr <ID3D12CommandAllocator>		uploadAllocator;
	ComPtr <ID3D12GraphicsCommandList>	uploadCommandList;
};