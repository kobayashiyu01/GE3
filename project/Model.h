#pragma once
#include "ModelData.h"
#include "Engine/DirectXCommon.h"

class ModelCommon;

class Model
{
public:
	ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);
	MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);

	void Initialize(ModelCommon* modelCommon, const std::string& directorypath, const std::string& filename);
	void Draw();

	const Math::Vector4& GetColor() { return materialData_->color; }
	void SetColor(const Math::Vector4& color) { materialData_->color = color; }

private:

	void CreateVertexData();
	ModelCommon* modelCommon_ = nullptr;
	ModelData modelData_;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
	VertexData* vertexData_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;


};

