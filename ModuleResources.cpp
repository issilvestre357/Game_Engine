#include "Globals.h"
#include "ModuleResources.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "DirectXTex.h"
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <vector>



bool ModuleResources::init()
{
	ID3D12Device4* device = app->getD3D12()->getDevice();

	if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&uploadAllocator))))
	{
		LOG("Create upload allocator failed");
		return false;
	}
	if (FAILED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&uploadCommandList))))
	{
		LOG("Create upload command list failed");
		return false;
	}
	return true;

}

void ModuleResources::beginUpload()
{
	uploadAllocator->Reset();
	uploadCommandList->Reset(uploadAllocator.Get(), nullptr);
}

void ModuleResources::executeAndWait()
{
	uploadCommandList->Close();

	ID3D12CommandList* lists[] = { uploadCommandList.Get() };
	app->getD3D12()->getQueue()->ExecuteCommandLists(1, lists);

	app->getD3D12()->flush();
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size, const wchar_t* name)
{
	ComPtr<ID3D12Resource> buffer;
	const CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);
	const CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
	if (FAILED(app->getD3D12()->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer))))
	{
		LOG("Create upload buffer failed");
		return nullptr;
	}
	buffer->SetName(name);
	if (data)
	{
		void* mapped = nullptr;
		const CD3DX12_RANGE readRange(0, 0); 
		buffer->Map(0, &readRange, &mapped);
		memcpy(mapped, data, size);
		buffer->Unmap(0, nullptr);
	}
	return buffer;
}
ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size, const wchar_t* name)
{
	
	ComPtr<ID3D12Resource> buffer;
	const CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_DEFAULT);
	const CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
	if (FAILED(app->getD3D12()->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer))))
	{
		LOG("Create default buffer failed");
		return nullptr;
	}
	buffer->SetName(name);
	ComPtr<ID3D12Resource> staging = createUploadBuffer(data, size, L"Staging Buffer");
	if (!staging)
	{
		return nullptr;
	}
	beginUpload();
	uploadCommandList->CopyResource(buffer.Get(), staging.Get());
	executeAndWait(); 
	return buffer;
}
bool ModuleResources::createTextureFromFile(const std::wstring& path, Texture& outTexture)
{
	
	std::wstring extension = std::filesystem::path(path).extension().wstring();
	std::transform(extension.begin(), extension.end(), extension.begin(), [](wchar_t c) { return static_cast<wchar_t>
		(std::towlower(c)); });
	
	DirectX::ScratchImage image;
	DirectX::TexMetadata metadata;
	HRESULT hr;
	if (extension == L".dds")
	{
		hr = DirectX::LoadFromDDSFile(path.c_str(), DirectX::DDS_FLAGS_NONE, &metadata, image);
	}
	else if (extension == L".tga")
	{
		hr = DirectX::LoadFromTGAFile(path.c_str(), &metadata, image);
	}
	else
	{
		hr = DirectX::LoadFromWICFile(path.c_str(), DirectX::WIC_FLAGS_NONE, &metadata, image);
	}
	if (FAILED(hr))
	{
		LOG("Could not load texture %ls", path.c_str());
		return false;
	}
	
	if (metadata.mipLevels == 1 && !DirectX::IsCompressed(metadata.format) && (metadata.width > 1 || metadata.height >
		1))
	{
		DirectX::ScratchImage mipChain;
		if (SUCCEEDED(DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(),
			DirectX::TEX_FILTER_DEFAULT, 0, mipChain)))
		{
			image = std::move(mipChain);
			metadata = image.GetMetadata();
		}
	}
	
	ID3D12Device4* device = app->getD3D12()->getDevice();
	ComPtr<ID3D12Resource> texture;
	if (FAILED(DirectX::CreateTexture(device, metadata, &texture)))
	{
		LOG("CreateTexture failed");
		return false;
	}
	texture->SetName(path.c_str());

	std::vector<D3D12_SUBRESOURCE_DATA> subresources;
	if (FAILED(DirectX::PrepareUpload(device, image.GetImages(), image.GetImageCount(), metadata, subresources)))
	{
		LOG("PrepareUpload failed");
		return false;
	}
	
	const UINT64 stagingSize = GetRequiredIntermediateSize(texture.Get(), 0, static_cast<UINT>(subresources.size()));
	ComPtr<ID3D12Resource> staging = createUploadBuffer(nullptr, static_cast<size_t>(stagingSize), L"Texture Staging Buffer");
		if (!staging)
		{
			return false;
		}
	
	beginUpload();
	UpdateSubresources(uploadCommandList.Get(), texture.Get(), staging.Get(), 0, 0,
	static_cast<UINT>(subresources.size()), subresources.data());
	const CD3DX12_RESOURCE_BARRIER toShaderResource = CD3DX12_RESOURCE_BARRIER::Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE); uploadCommandList->ResourceBarrier(1, &toShaderResource);
	executeAndWait();
	
	outTexture.resource = texture;
	outTexture.width = static_cast<UINT>(metadata.width);
	outTexture.height = static_cast<UINT>(metadata.height);
	outTexture.mipLevels = static_cast<UINT>(metadata.mipLevels);
	outTexture.format = metadata.format;
	outTexture.path = path;
	LOG("Loaded texture %ls: %ux%u, %u mip levels", path.c_str(), outTexture.width, outTexture.height,outTexture.mipLevels);
	
	return true;
}

