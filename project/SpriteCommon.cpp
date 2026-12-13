#include "SpriteCommon.h"

void SpriteCommon::Initialize(DirectXCommon* dxCommon, PipelineManager* pipelineManager)
{
	dxCommon_ = dxCommon;
	pipelineManager_ = pipelineManager;
}

void SpriteCommon::CommonScreenSettings()
{
	pipelineManager_->SetPipeline(dxCommon_->GetCommandList(), PipelineType::Sprite);
}
