#include "Sprite.h"
#include "SpriteCommon.h"
#include "TextureManager.h"
using namespace Math;

namespace {
	// main.cpp 側の MakeScaleMatrix と衝突しないよう、このファイル内だけで使う
	Matrix4x4 MakeScaleMatrix(const Vector3& scale)
	{
		return {
			scale.x, 0.0f,    0.0f,    0.0f,
			0.0f,    scale.y, 0.0f,    0.0f,
			0.0f,    0.0f,    scale.z, 0.0f,
			0.0f,    0.0f,    0.0f,    1.0f
		};
	}
}

void Sprite::Initialize(SpriteCommon* spriteCommon, const std::string& filePath)
{
	spriteCommon_ = spriteCommon;
	textureIndex_ = TextureManager::GetInstance()->GetTextureIndexByFilePath(filePath);

	CreateVertexData();
	CreateMaterialData();
	CreateTransformationMatrixData();
}

void Sprite::CreateVertexData()
{
	DirectXCommon* dx = spriteCommon_->GetDxCommon();

	// 頂点リソース(4頂点)
	vertexResource_ = dx->CreateBufferResource(sizeof(VertexData) * 4);
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 4;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));

	vertexData_[0].position = { 0.0f,360.0f,0.0f,1.0f };   // 左下
	vertexData_[0].texcoord = { 0.0f,1.0f };
	vertexData_[1].position = { 0.0f,0.0f,0.0f,1.0f };     // 左上
	vertexData_[1].texcoord = { 0.0f,0.0f };
	vertexData_[2].position = { 640.0f,360.0f,0.0f,1.0f }; // 右下
	vertexData_[2].texcoord = { 1.0f,1.0f };
	vertexData_[3].position = { 640.0f,0.0f,0.0f,1.0f };   // 右上
	vertexData_[3].texcoord = { 1.0f,0.0f };
	for (int i = 0; i < 4; ++i) {
		vertexData_[i].normal = { 0.0f,0.0f,-1.0f };
	}

	// インデックスリソース(6個)
	indexResource_ = dx->CreateBufferResource(sizeof(uint32_t) * 6);
	indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
	indexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;
	indexBufferView_.Format = DXGI_FORMAT_R32_UINT;
	indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));

	indexData_[0] = 0; indexData_[1] = 1; indexData_[2] = 2;
	indexData_[3] = 1; indexData_[4] = 3; indexData_[5] = 2;
}

void Sprite::CreateMaterialData()
{
	materialResource_ = spriteCommon_->GetDxCommon()->CreateBufferResource(sizeof(Material));
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));

	materialData_->color = { 1.0f,1.0f,1.0f,1.0f };
	materialData_->enableLighting = 0; // Spriteはライティング不要
	materialData_->uvTransform = MakeIdentity4x4();
}

void Sprite::CreateTransformationMatrixData()
{
	transformationMatrixResource_ = spriteCommon_->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));
	transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));

	transformationMatrixData_->WVP = MakeIdentity4x4();
	transformationMatrixData_->World = MakeIdentity4x4();
}

void Sprite::Update()
{
	// 座標変換行列
	Matrix4x4 world = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
	Matrix4x4 view = MakeIdentity4x4();
	Matrix4x4 proj = MakeOrthographicMatrix(0.0f, 0.0f, float(WinApp::kClientWidth), float(WinApp::kClientHeight), 0.0f, 100.0f);
	transformationMatrixData_->WVP = Multiply(world, Multiply(view, proj));
	transformationMatrixData_->World = world;

	// UV変換行列
	Matrix4x4 uv = MakeScaleMatrix(uvTransform_.scale);
	uv = Multiply(uv, MakeRotateZMatrix(uvTransform_.rotate.z));
	uv = Multiply(uv, MakeTranslateMatrix(uvTransform_.translate));
	materialData_->uvTransform = uv;

}

void Sprite::Draw()
{
	auto* cmd = spriteCommon_->GetDxCommon()->GetCommandList();

	cmd->IASetVertexBuffers(0, 1, &vertexBufferView_);
	cmd->IASetIndexBuffer(&indexBufferView_);
	cmd->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
	cmd->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());
	cmd->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(textureIndex_));
	cmd->DrawIndexedInstanced(6, 1, 0, 0, 0);
}
