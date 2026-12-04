#pragma once
#include "MyMath.h"
#include "Engine/DirectXCommon.h"
class SpriteCommon;
class TextureManager;
struct VertexData
{
	Math::Vector4 position;
	Math::Vector2 texcoord;
	Math::Vector3 normal;
};

class Sprite
{
public:
	struct Material
	{
		Math::Vector4 color;
		int32_t enableLighting;
		float padding[3];
		Math::Matrix4x4 uvTransform;
	};
	struct TransformationMatrix
	{
		Math::Matrix4x4 WVP;
		Math::Matrix4x4 World;
	};

	void CreateVertexData();
	void CreateMaterialData();
	void CreateTransformationMatrixData();
	// srvHandleGPU: このSpriteが使うテクスチャのSRV(GPU)ハンドル
	void Initialize(SpriteCommon* spriteCommon, const std::string& filePath);
	void Update();
	void Draw();


private:
	void AdjustTextureSize();


private:

	Math::Vector2 position_ = { 0.0f,0.0f };
	Math::Vector2 anchorPoint = { 0.0f,0.0f };
	Math::Vector2 textureLeftTop_ = { 0.0f,0.0f };
	Math::Vector2 size_ = { 100.0f, 100.0f };
	Math::Vector2 textureSize_ = { 100.0f,100.0f };
	SpriteCommon* spriteCommon_ = nullptr;
	uint32_t textureIndex_ = 0;

	bool isFlipX_ = false;
	bool isFlipY_ = false;

	// 頂点
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	VertexData* vertexData_ = nullptr;
	uint32_t* indexData_ = nullptr;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	// マテリアル
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;

	// 座標変換行列
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	TransformationMatrix* transformationMatrixData_ = nullptr;

	Math::Transforms transform_{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };
	Math::Transforms uvTransform_{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };
public:

	const Math::Vector4& GetColor() const { return materialData_->color; }
	void SetColor(const Math::Vector4& color) { materialData_->color = color; }

	const Math::Vector2& GetAnchorPoint() const { return anchorPoint; }
	void SetAnchorPoint(const Math::Vector2& anchorPoint) { this->anchorPoint = anchorPoint; }

	void SetFlipX(bool isFlipX) { isFlipX_ = isFlipX; }
	bool GetFlipX() const { return isFlipX_; }

	void SetFlipY(bool isFlipY) { isFlipY_ = isFlipY; }
	bool GetFlipY() const { return isFlipY_; }

	const Math::Vector2& GetTextureLeftTop() const { return textureLeftTop_; }
	void SetTextureLeftTop(const Math::Vector2& textureLeftTop) { textureLeftTop_ = textureLeftTop; }

	const Math::Vector2& GetTextureSize() const { return textureSize_; }
	void SetTextureSize(const Math::Vector2& textureSize) { textureSize_ = textureSize; }

	// ImGuiなどから直接いじれるように参照を返す
	Math::Transforms& GetTransform() { return transform_; }
	Math::Transforms& GetUVTransform() { return uvTransform_; }
	Microsoft::WRL::ComPtr<ID3D12Resource> GetMaterialResource() const { return materialResource_; }
	Microsoft::WRL::ComPtr<ID3D12Resource> GetTransformationMatrixResource() const { return transformationMatrixResource_; }
	D3D12_VERTEX_BUFFER_VIEW GetVertexBufferView() const { return vertexBufferView_; }
	D3D12_INDEX_BUFFER_VIEW GetIndexBufferView() const { return indexBufferView_; }

};

