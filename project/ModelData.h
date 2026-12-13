#pragma once
#include "MyMath.h"
#include <string>
#include <vector>
#include <cstdint>

struct Material
{
	Math::Vector4 color;
	int32_t enableLighting;
	float padding[3];
	Math::Matrix4x4 uvTransform;
};

struct VertexData
{
	Math::Vector4 position;
	Math::Vector2 texcoord;
	Math::Vector3 normal;
};

struct TransformationMatrix
{
	Math::Matrix4x4 WVP;
	Math::Matrix4x4 World;
};

struct MaterialData
{
	std::string textureFilePath;
	uint32_t textureIndex = 0;
};

struct ModelData
{
	std::vector<VertexData> vertices;
	MaterialData material;
};

struct DirectionalLight
{
	Math::Vector4 color; //!< ライトの色
	Math::Vector3 direction; //!< ライトの向き
	float intensity; //!< 輝度
};