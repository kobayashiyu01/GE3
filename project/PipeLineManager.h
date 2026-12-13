#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include <string>
#include <array>

class DirectXCommon;

enum class PipelineType { Object3d, Sprite, Count };
enum class BlendMode { None, Normal, Add };

struct PipelineDesc {
	std::wstring vsPath;
	std::wstring psPath;
	BlendMode blendMode = BlendMode::Normal;
	D3D12_CULL_MODE cullMode = D3D12_CULL_MODE_BACK;
	bool depthEnable = true;
};

class PipelineManager {
public:
	void Initialize(DirectXCommon* dxCommon);
	void Finalize();

	// RootSignature と PSO をコマンドリストにセットする
	void SetPipeline(ID3D12GraphicsCommandList* cmdList, PipelineType type);

private:
	void CreateRootSignature();
	void CreatePipeline(PipelineType type, const PipelineDesc& desc);

	DirectXCommon* dxCommon_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	std::array<Microsoft::WRL::ComPtr<ID3D12PipelineState>,
		static_cast<size_t>(PipelineType::Count)> pipelines_;
};

