#pragma once
#include "Engine/DirectXCommon.h"


class SpriteCommon
{

public:
	void Initialize(DirectXCommon* dxCommon);
	void CreateRootSigunature();
	void CreateGtaphicsPipeline();
	void CommonScreenSettings();
	void Update();

	DirectXCommon* GetDxCommon() const { return dxCommon_; }
	D3D12_GRAPHICS_PIPELINE_STATE_DESC GetGraphicsPipelineStateDesc() const { return graphicsPipelineStateDesc; }
private:
	
	DirectXCommon* dxCommon_;

	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature = nullptr;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState;
	D3D12_GRAPHICS_PIPELINE_STATE_DESC graphicsPipelineStateDesc{};
};

