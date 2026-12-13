#pragma once
#include <map>
#include <memory>
#include <string>
#include "Model.h"
#include "ModelCommon.h"
class ModelManager
{

private:
	static ModelManager* instance;

	ModelManager() = default;
	~ModelManager() = default;
	ModelManager(ModelManager&) = delete;
	ModelManager& operator=(const ModelManager& other) = delete;

public:
	static ModelManager* GetInstance();
	void Initialize(DirectXCommon* dxCommon);
	void LoadModel(const std::string& filePath);
	Model* FindModel(const std::string& filePath);
	void Finalize();


private:

	std::unique_ptr<ModelCommon> modelCommon_;
	std::map<std::string, std::unique_ptr<Model>> models_;
};

