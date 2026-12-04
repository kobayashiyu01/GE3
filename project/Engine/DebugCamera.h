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

	Math::Matrix4x4 MakeViewMatrix(const Math::Vector3& scale, const Math::Vector3& rotate, const Math::Vector3& translate);

public:

	void Initialize();
	void Update();
	Math::Matrix4x4 GetViewMatrix();
};


