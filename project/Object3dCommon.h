#pragma once
#include "Engine/DirectXCommon.h"
#include "PipeLineManager.h"
class Object3dCommon
{
public:
	void Initialize(DirectXCommon* dxCommon, PipelineManager* pipelineManager);
	void CommonScreenSettings();
	void Update();

	DirectXCommon* GetDxCommon() const { return dxCommon_; }
	D3D12_GRAPHICS_PIPELINE_STATE_DESC GetGraphicsPipelineStateDesc() const { return graphicsPipelineStateDesc; }
private:

	DirectXCommon* dxCommon_ = nullptr;
	PipelineManager* pipelineManager_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature = nullptr;
	D3D12_GRAPHICS_PIPELINE_STATE_DESC graphicsPipelineStateDesc{};


};

