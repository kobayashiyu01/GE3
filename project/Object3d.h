#pragma once
#include "MyMath.h"
#include "ModelData.h"
#include "Model.h"
#include "Engine/DirectXCommon.h"

class Object3dCommon;
class Model;
class Object3d
{
public:

	void Initialize(Object3dCommon* object3dCommon);
	void Update(const Math::Matrix4x4& viewMatrix, const Math::Matrix4x4& projectionMatrix);
	void Draw();

	const Math::Vector3& GetLightDirection() const { return directionalLightData_->direction; }
	void SetLightDirection(const Math::Vector3& direction);

	float GetLightIntensity() const { return directionalLightData_->intensity; }
	void SetLightIntensity(float intensity) { directionalLightData_->intensity = intensity; }

	void SetModel(const std::string& filePath);

	void SetScale(const Math::Vector3& scale) { transform_.scale = scale; }
	void SetRotate(const Math::Vector3& rotate) { transform_.rotate = rotate; }
	void SetTranslate(const Math::Vector3& translate) { transform_.translate = translate; }

	const Math::Vector3& GetScale() const { return transform_.scale; }
	const Math::Vector3& GetRotate() const { return transform_.rotate; }
	const Math::Vector3& GetTranslate() const { return transform_.translate; }

private:
	void CreateLight();
	void CreateTransformationMatrix();

	Object3dCommon* object3dCommon_ = nullptr;

	Model* model_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	TransformationMatrix* transformationMatrixData_ = nullptr;   // 1回だけ宣言

	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
	DirectionalLight* directionalLightData_ = nullptr;

	Math::Transforms transform_{ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,0.0f } };
};

