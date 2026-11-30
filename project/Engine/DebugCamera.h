#pragma once
#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif 
#include "MyMath.h"

class DebugCamera
{
private:
	
	Math::Matrix4x4 matRot_;

	Math::Vector3 translatetion_ = { 0,0,-50.0f };

	Math::Matrix4x4 worldMatrix_{};

	Math::Matrix4x4 viewMatrix_{};	

	Math::Matrix4x4 MakeViewMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate);

public:

	void Initialize();
	void Update();


	Math::Matrix4x4 MakePerspectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip);
	Math::Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip);
	Math::Matrix4x4 GetViewMatrix();
};


