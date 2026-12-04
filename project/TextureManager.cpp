#include "TextureManager.h"
#include <cassert>

TextureManager* TextureManager::instance = nullptr;
uint32_t TextureManager::kSRVIndexTop = 1;
// シングルトン
TextureManager* TextureManager::GetInstance() {

	if (instance == nullptr) {
		instance = new TextureManager();
	}

	return instance;
}

// 初期化
void TextureManager::Initialize(DirectXCommon* dxCommon) {
	dxCommon_ = dxCommon;
	textureDatas_.reserve(DirectXCommon::kMaxSRVCount);
}

// 終了
void TextureManager::Finalize() {

	textureDatas_.clear();

	dxCommon_ = nullptr;

	delete instance;
	instance = nullptr;
}

void TextureManager::LoadTexture(const std::string& filePath) {

    assert(dxCommon_ != nullptr);

    // すでに読み込んでいるテクスチャか検索
    auto it = std::find_if(textureDatas_.begin(), textureDatas_.end(),
        [&filePath](const TextureData& textureData) {
            return textureData.filePath == filePath;
        });

    if (it != textureDatas_.end()) {
        return;
    }

    // テクスチャの登録数を確認
    uint32_t descriptorIndex =
        kTextureDescriptorStart +
        static_cast<uint32_t>(textureDatas_.size());

    assert(descriptorIndex < DirectXCommon::kMaxSRVCount);

    // テクスチャを読み込む
    DirectX::ScratchImage mipImages = dxCommon_->LoadTexture(filePath);

    // テクスチャデータ
    TextureData textureData{};

    // ファイルパスを保存
    textureData.filePath = filePath;

    // メタデータを取得
    textureData.metadata = mipImages.GetMetadata();

    // テクスチャリソースを作成
    textureData.resource =
        dxCommon_->CreateTextureResource(textureData.metadata);

    // SRVのCPUハンドルを取得
    textureData.srvHandleCPU =
        dxCommon_->GetSRVCPUDescriptorHandle(descriptorIndex);

    // SRVのGPUハンドルを取得
    textureData.srvHandleGPU =
        dxCommon_->GetSRVGPUDescriptorHandle(descriptorIndex);

    // SRVの設定
    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};

    srvDesc.Format = textureData.metadata.format;
    srvDesc.Shader4ComponentMapping =
        D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels =
        UINT(textureData.metadata.mipLevels);

    // SRVを作成
    dxCommon_->GetDevice()->CreateShaderResourceView(
        textureData.resource.Get(),
        &srvDesc,
        textureData.srvHandleCPU
    );

    // テクスチャデータを転送
    dxCommon_->UploadTextureData(textureData.resource, mipImages);

    // コンテナに追加
    textureDatas_.push_back(textureData);
}

uint32_t TextureManager::GetTextureIndexByFilePath(
	const std::string& filePath) {
    auto it = std::find_if(
        textureDatas_.begin(),
        textureDatas_.end(),
        [&filePath](const TextureData& textureData) {
            return textureData.filePath == filePath;
        }
    );

    // 見つかった場合、テクスチャ番号を返す
    if (it != textureDatas_.end()) {
        return static_cast<uint32_t>(
            std::distance(textureDatas_.begin(), it)
            );
    }

    assert(false && "Texture not found");
    return 0;
}

D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandleGPU(
	uint32_t textureIndex) {

	assert(textureIndex < textureDatas_.size());
    TextureData& textureData = textureDatas_[textureIndex];
	return textureData.srvHandleGPU;
}

const DirectX::TexMetadata& TextureManager::GetMetadata(uint32_t textureIndex)
{
    assert(textureIndex < textureDatas_.size());
    TextureData& textureData = textureDatas_[textureIndex];
    return textureData.metadata;
}