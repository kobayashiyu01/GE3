#pragma once
#include "MyMath.h"

class SpriteCommon;

struct VertexData
{
	Math::Vector4 position;
	Math::Vector2 texcoord;
	Math::Vector3 normal;
};

class Sprite
{
public:

	void Initialize(SpriteCommon* spriteCommon);

private:
	SpriteCommon* spriteCommon_ = nullptr;

};

