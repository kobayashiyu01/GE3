#pragma once
#include "Engine/DirectXCommon.h"
#include "MyMath.h"
#include <string>

class TextureManager {
private:
    // テクスチャ1枚分の情報
    struct TextureData {
        std::string filePath;
        DirectX::TexMetadata metadata;
        Microsoft::WRL::ComPtr<ID3D12Resource> resource;
        D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU{};
        D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU{};
    };

    // シングルトン
    static TextureManager* instance;

    TextureManager() = default;
    ~TextureManager() = default;

    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

    // 読み込んだテクスチャを保存する
    std::vector<TextureData> textureDatas_;

    DirectXCommon* dxCommon_ = nullptr;


    // ImGui用に先頭のスロットを空ける
    static constexpr uint32_t kImGuiDescriptorIndex = 0;

    static constexpr uint32_t kTextureDescriptorStart = 3;
public:
    static uint32_t kSRVIndexTop;

    static TextureManager* GetInstance();

    void Initialize(DirectXCommon* dxCommon);
    void Finalize();

    // テクスチャを読み込む
    void LoadTexture(const std::string& filePath);

    // ファイルパスからテクスチャ番号を取得
    uint32_t GetTextureIndexByFilePath(const std::string& filePath);

    // テクスチャ番号からGPUハンドルを取得
    D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(uint32_t textureIndex);
    const DirectX::TexMetadata& GetMetadata(uint32_t textureIndex);
};

