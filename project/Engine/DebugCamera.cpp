#include "DebugCamera.h"
#include <windows.h>
#include <cmath>

using namespace Math;

Matrix4x4 MakePerspectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip)
{
	Matrix4x4 result = {};
	float f = 1.0f / tanf(fovY / 2.0f);
	result.m[0][0] = f / aspectRatio;
	result.m[1][1] = f;
	result.m[2][2] = farClip / (farClip - nearClip);
	result.m[2][3] = 1.0f;
	result.m[3][2] = (-nearClip * farClip) / (farClip - nearClip);
	result.m[3][3] = 0.0f;
	return result;
}

Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip)
{
	Matrix4x4 result = {};
	result.m[0][0] = 2.0f / (right - left);
	result.m[1][1] = 2.0f / (top - bottom);
	result.m[2][2] = 1.0f / (farClip - nearClip);
	result.m[3][0] = (left + right) / (left - right);
	result.m[3][1] = (top + bottom) / (bottom - top);
	result.m[3][2] = (nearClip) / (nearClip - farClip);
	result.m[3][3] = 1.0f;
	return result;
}

Matrix4x4 DebugCamera::GetViewMatrix()
{
	return viewMatrix_;
}


void DebugCamera::Initialize() {

	POINT mousePos;
	GetCursorPos(&mousePos);

	translatetion_ = { 0,0,-50.0f };

	matRot_ = MakeIdentity4x4();
	worldMatrix_ = MakeAffineMatrix({ 1.0f,1.0f,1.0f }, { 0,0,0 }, translatetion_);
}

void DebugCamera::Update() {

	//HWND hwnd = GetActiveWindow();

	//RECT rect;
	//GetClientRect(hwnd, &rect);

	//POINT center;
	//center.x = (rect.right - rect.left) / 2;
	//center.y = (rect.bottom - rect.top) / 2;


	//ClientToScreen(hwnd, &center);

	//POINT mousePos;
	//GetCursorPos(&mousePos);


	//const float rotateSpeed = 0.005f;
	//if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) {


	//	if (mouseDelta.y != 0.0f)
	//	{
	//		// X軸周りの角度を計算する
	//		const float rotateSpeed = 0.005f;
	//		Matrix4x4 matRotDelta = MakeIdentity4x4();

	//		matRotDelta = Multiply(MakeRotateXMatrix(mouseDelta.x * rotateSpeed), matRotDelta);

	//		//matRotDelta = Multiply(matRotDelta, MakeRotateYMatrix(mouseDelta.y * rotateSpeed));

	//		matRot_ = Multiply(matRotDelta, matRot_);
	//		//rotatetion_.x += mouseDelta.y * rotateSpeed;
	//	}

	//	if (mouseDelta.x != 0.0f)
	//	{
	//		// Y軸周りの角度を計算する
	//		const float rotateSpeed = 0.005f;
	//		Matrix4x4 matRotDelta = MakeIdentity4x4();

	//		//matRotDelta = Multiply(MakeRotateXMatrix(mouseDelta.x * rotateSpeed), matRotDelta);

	//		matRotDelta = Multiply(MakeRotateYMatrix(mouseDelta.y * rotateSpeed), matRotDelta);

	//		matRot_ = Multiply(matRotDelta, matRot_);
	//		//rotatetion_.y += mouseDelta.x * rotateSpeed;
	//	}

	//	//if (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
	//	//{
	//	//	if (mouseDelta.x != 0.0f)
	//	//	{
	//	//		// Z軸周りの角度を計算する
	//	//		const float rotateSpeed = 0.005f;
	//	//		Matrix4x4 matRotDelta = MakeIdentity4x4();

	//	//		matRotDelta = Multiply(matRotDelta, MakeRotateXMatrix(mouseDelta.x * rotateSpeed));

	//	//		matRotDelta = Multiply(matRotDelta, MakeRotateYMatrix(mouseDelta.y * rotateSpeed));

	//	//		matRot_ = Multiply(matRotDelta, matRot_);

	//	//	}
	//	//}

	//}


	//if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
	//{
	//	// X軸
	//	rotatetion_.x += mouseMoveY * rotateSpeed;

	//	// Y軸
	//	rotatetion_.y += mouseMoveX * rotateSpeed;

	//	
	//}



	if (GetAsyncKeyState('Q') & 0x8000) {
		const float speed = 0.5f;

		Vector3 move = { 0,0,speed };
		Vector3 scale_ = { 1.0f, 1.0f, 1.0f };
		Matrix4x4 translationMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 rotateMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 scaleMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);


		//worldMatrix_ = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);



		translatetion_.x += move.x;
		translatetion_.y += move.y;
		translatetion_.z += move.z;


	}
	if (GetAsyncKeyState('W') & 0x8000) {
		const float speed = 0.5f;

		Vector3 move = { 0,-speed,0 };
		Vector3 scale_ = { 1.0f, 1.0f, 1.0f };
		Matrix4x4 translationMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 rotateMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 scaleMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);

	

		//worldMatrix_ = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);



		translatetion_.x += move.x;
		translatetion_.y += move.y;
		translatetion_.z += move.z;



	}
	if (GetAsyncKeyState('D') & 0x8000) {
		const float speed = 0.5f;

		Vector3 move = { -speed,0,0 };
		Vector3 scale_ = { 1.0f, 1.0f, 1.0f };
		Matrix4x4 translationMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 rotateMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 scaleMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);



		//worldMatrix_ = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);



		translatetion_.x += move.x;
		translatetion_.y += move.y;
		translatetion_.z += move.z;



	}
	if (GetAsyncKeyState('A') & 0x8000) {
		const float speed = 0.5f;

		Vector3 move = { speed,0,0 };
		Vector3 scale_ = { 1.0f, 1.0f, 1.0f };
		Matrix4x4 translationMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 rotateMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 scaleMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);

	

		//worldMatrix_ = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);



		translatetion_.x += move.x;
		translatetion_.y += move.y;
		translatetion_.z += move.z;
	}
	if (GetAsyncKeyState('S') & 0x8000) {
		const float speed = 0.5f;

		Vector3 move = { 0,speed,0 };
		Vector3 scale_ = { 1.0f, 1.0f, 1.0f };
		Matrix4x4 translationMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 rotateMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 scaleMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);

		

		//worldMatrix_ = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);



		translatetion_.x += move.x;
		translatetion_.y += move.y;
		translatetion_.z += move.z;

	}
	if (GetAsyncKeyState('E') & 0x8000) {
		const float speed = 0.5f;

		Vector3 move = { 0,0,-speed };
		Vector3 scale_ = { 1.0f, 1.0f, 1.0f };
		Matrix4x4 translationMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 rotateMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);
		Matrix4x4 scaleMatrix = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);

	

		 //worldMatrix_ = MakeAffineMatrix(scale_, { 0,0,0 }, translatetion_);

		translatetion_.x += move.x;
		translatetion_.y += move.y;
		translatetion_.z += move.z;
	}

	//座標から平行移動行列を計算する

	//座標から平行移動行列を計算する

	Vector3 scale_ = { 1.0f, 1.0f, 1.0f };
	//Matrix4x4 matRotDelta = MakeIdentity4x4();
	//
	//matRotDelta = Multiply(matRotDelta, MakeRotateXMatrix(mouseDelta.x));
	//
	//matRotDelta = Multiply(matRotDelta, MakeRotateYMatrix(mouseDelta.y));
	//
	//matRot_ = Multiply(matRotDelta, matRot_);

	//Matrix4x4 translationMatrix = MakeAffineMatrix(scale_, rotation_, translatetion_);
	//Matrix4x4 rotateMatrix = MakeAffineMatrix(scale_, rotation_, translatetion_);
	//Matrix4x4 scaleMatrix = MakeAffineMatrix(scale_, rotation_, translatetion_);

	Matrix4x4 translationMatrix = MakeTranslateMatrix(translatetion_);
	worldMatrix_ = Multiply(Multiply(MakeIdentity4x4(), matRot_), translationMatrix);
	viewMatrix_ = Inverse(worldMatrix_);
	Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f, 720.0f / 1280.0f, 0.1f, 100.0f);
}

