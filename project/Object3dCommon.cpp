#include "Object3dCommon.h"

void Object3dCommon::Initialize(DirectXCommon* dxCommon, PipelineManager* pipelineManager)
{
	dxCommon_ = dxCommon;
	pipelineManager_ = pipelineManager;
}
void Object3dCommon::CommonScreenSettings()
{
	pipelineManager_->SetPipeline(dxCommon_->GetCommandList(), PipelineType::Object3d);
}
