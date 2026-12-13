#include "Object3d.h"
#include "Object3dCommon.h"
#include "TextureManager.h"
#include "Model.h"
#include "ModelManager.h"
#include <fstream>
#include <cassert>

using namespace Math;

void Object3d::Initialize(Object3dCommon* object3dCommon)
{
	object3dCommon_ = object3dCommon;

	CreateLight();
	CreateTransformationMatrix();
}

void Object3d::Update(const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix)
{
	Matrix4x4 world = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
	transformationMatrixData_->WVP = Multiply(world, Multiply(viewMatrix, projectionMatrix));
	transformationMatrixData_->World = world;
}



void Object3d::SetLightDirection(const Math::Vector3& direction)
{
		float length = std::sqrt(direction.x * direction.x +
			direction.y * direction.y +
			direction.z * direction.z);
		if (length > 0.0001f) {
			directionalLightData_->direction = 
			{ direction.x / length,
		      direction.y / length,
			  direction.z / length };
		}
}

void Object3d::SetModel(const std::string& filePath)
{
	model_ = ModelManager::GetInstance()->FindModel(filePath);
}

void Object3d::CreateLight()
{
	DirectXCommon* dx = object3dCommon_->GetDxCommon();

	directionalLightResource_ = dx->CreateBufferResource(sizeof(DirectionalLight));
	directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));
	directionalLightData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData_->direction = { 0.0f, 0.0f, 1.0f };
	directionalLightData_->intensity = 1.0f;
}

void Object3d::CreateTransformationMatrix()
{
	DirectXCommon* dx = object3dCommon_->GetDxCommon();

	transformationMatrixResource_ = dx->CreateBufferResource(sizeof(TransformationMatrix));
	transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
	transformationMatrixData_->WVP = MakeIdentity4x4();
	transformationMatrixData_->World = MakeIdentity4x4();
}

void Object3d::Draw()
{
	auto* cmd = object3dCommon_->GetDxCommon()->GetCommandList();
	cmd->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());
	cmd->SetGraphicsRootConstantBufferView(3, directionalLightResource_->GetGPUVirtualAddress());

	// 3Dモデルが割り当てられていれば描画する
	if (model_) {
		model_->Draw();
	}
}