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

	AdjustTextureSize();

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

    vertexData_[0].position = { 0.0f, 1.0f, 0.0f, 1.0f };
    vertexData_[0].texcoord = { 0.0f, 1.0f };
    vertexData_[1].position = { 0.0f, 0.0f, 0.0f, 1.0f };
    vertexData_[1].texcoord = { 0.0f, 0.0f };
    vertexData_[2].position = { 1.0f, 1.0f, 0.0f, 1.0f };
    vertexData_[2].texcoord = { 1.0f, 1.0f };
    vertexData_[3].position = { 1.0f, 0.0f, 0.0f, 1.0f };
    vertexData_[3].texcoord = { 1.0f, 0.0f };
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
    // メンバ変数を Transform に反映
    transform_.translate = { position_.x, position_.y, 0.0f };
    transform_.rotate = { 0.0f, 0.0f, rotation_ };
    transform_.scale = { 1.0f, 1.0f, 1.0f };   // ← 重要（下で説明）

    // 座標変換行列
    Matrix4x4 world = MakeAffineMatrix(
        transform_.scale,
        transform_.rotate,
        transform_.translate
    );

    Matrix4x4 view = MakeIdentity4x4();

    Matrix4x4 proj = MakeOrthographicMatrix(
        0.0f, 0.0f,
        float(WinApp::kClientWidth),
        float(WinApp::kClientHeight),
        0.0f, 100.0f
    );

    transformationMatrixData_->WVP = Multiply(world, Multiply(view, proj));
    transformationMatrixData_->World = world;

    // UV変換行列
    Matrix4x4 uv = MakeScaleMatrix(uvTransform_.scale);
    uv = Multiply(uv, MakeRotateZMatrix(uvTransform_.rotate.z));
    uv = Multiply(uv, MakeTranslateMatrix(uvTransform_.translate));

    materialData_->uvTransform = uv;

    // アンカーポイント
    float left = 0.0f - anchorPoint.x;
    float right = 1.0f - anchorPoint.x;
    float top = 0.0f - anchorPoint.y;
    float bottom = 1.0f - anchorPoint.y;

    // 左右反転
    if (isFlipX_) {
        left = -left;
        right = -right;
    }

    // 上下反転
    if (isFlipY_) {
        top = -top;
        bottom = -bottom;
    }

    // テクスチャ情報を取得
    const DirectX::TexMetadata& metadata =
        TextureManager::GetInstance()->GetMetadata(textureIndex_);

    // 切り出す範囲をUV座標に変換
    float tex_left =
        textureLeftTop_.x / static_cast<float>(metadata.width);
    float tex_right =
        (textureLeftTop_.x + textureSize_.x) /
        static_cast<float>(metadata.width);
    float tex_top =
        textureLeftTop_.y / static_cast<float>(metadata.height);
    float tex_bottom =
        (textureLeftTop_.y + textureSize_.y) /
        static_cast<float>(metadata.height);

    // 頂点位置に反映
    vertexData_[0].position = {
        left * size_.x, bottom * size_.y, 0.0f, 1.0f
    };
    vertexData_[1].position = {
        left * size_.x, top * size_.y, 0.0f, 1.0f
    };
    vertexData_[2].position = {
        right * size_.x, bottom * size_.y, 0.0f, 1.0f
    };
    vertexData_[3].position = {
        right * size_.x, top * size_.y, 0.0f, 1.0f
    };


    // UV座標に反映
    vertexData_[0].texcoord = { tex_left, tex_bottom };
    vertexData_[1].texcoord = { tex_left, tex_top };
    vertexData_[2].texcoord = { tex_right, tex_bottom };
    vertexData_[3].texcoord = { tex_right, tex_top };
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

void Sprite::AdjustTextureSize()
{
	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetadata(textureIndex_);
	textureSize_.x = static_cast<float>(metadata.width);
	textureSize_.y = static_cast<float>(metadata.height);

	size_ = textureSize_;
}


