#include <format>
#include <strsafe.h>
#include <fstream>
#include <sstream>
#include <xaudio2.h>
#include "Engine/DebugCamera.h"
#include "Engine/Input.h"
#include "Engine/DirectXCommon.h"
#include "Engine/StringUtility.h"
#include "Engine/Logger.h"
#include "SpriteCommon.h"
#include "Sprite.h"
#include "TextureManager.h"
#pragma comment(lib,"dxcompiler.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib,"xaudio2.lib")
// ファイルやディレクトリに関する操作を行うライブラリ
#include <filesystem>
// 時間を扱うライブラリ
#include <chrono>
// ファイルに書いたり読んだりするライブラリ

// Debug用のあれやこれやを使えるようにする
#include <dbghelp.h>
#pragma comment(lib, "Dbghelp.lib")

using namespace Math;

struct MaterialData
{
	std::string textureFilePath;
};
struct ModelData
{
	std::vector<VertexData> vertices;
	MaterialData material;
};
struct TransformationMatrix
{
	Matrix4x4 WVP;
	Matrix4x4 World;
};

struct DirectionalLight
{
	Vector4 color; //!< ライトの色
	Vector3 direction; //!< ライトの向き
	float intensity; //!< 輝度
};


struct D3DResourceLeakChecker
{
	~D3DResourceLeakChecker()
	{
		// リソースチェック
		Microsoft::WRL::ComPtr<IDXGIDebug1> debug;
		if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&debug))))
		{
			debug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_ALL);
			debug->ReportLiveObjects(DXGI_DEBUG_APP, DXGI_DEBUG_RLO_ALL);
			debug->ReportLiveObjects(DXGI_DEBUG_D3D12, DXGI_DEBUG_RLO_ALL);
		}
	}
};

// チャンクヘッダ
struct ChunkHeader
{
	char id[4]; // チャンク毎のID
	int32_t size; // チャンクサイズ
};

// RIFFヘッダチャンク
struct RiffHeader
{
	ChunkHeader chunk;  // "RIFF"
	char type[4]; // "WAVE"
};

// FMTチャンク
struct FormatChunk
{
	ChunkHeader chunk; // "fmt"
	WAVEFORMATEX fmt;   // 波系フォーマット

};

// 音声データ
struct SoundData
{
	// 波系フォーマット
	WAVEFORMATEX wfex;

	// バッファの先頭アドレス
	BYTE* pBuffer;

	// バッファのサイズ
	unsigned int bufferSize;

};

float materialColor[4] =
{
	1.0f,
	1.0f,
	1.0f,
	1.0f
};
float materialColorSprite[4] =
{
	1.0f,
	1.0f,
	1.0f,
	1.0f
};


Matrix4x4 MakeScaleMatrix(const Vector3& scale)
{
	Matrix4x4 result =
	{
		scale.x, 0.0f,    0.0f,    0.0f,
		0.0f,    scale.y, 0.0f,    0.0f,
		0.0f,    0.0f,    scale.z, 0.0f,
		0.0f,    0.0f,    0.0f,    1.0f
	};

	return result;
}

static LONG WINAPI ExportDump(EXCEPTION_POINTERS* exception)
{



	// 時刻を取得して、時刻を名前に入れたファイルを作成。Dumpsディレクトリいかに出力
	SYSTEMTIME time;
	GetLocalTime(&time);
	wchar_t filePath[MAX_PATH] = { 0 };
	CreateDirectory(L"./Dumps", nullptr);
	StringCchPrintfW(filePath, MAX_PATH, L"./Dumps/%04d-%02d%02d-%02d%02d.dmp", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute);
	HANDLE dumpFileHandle = CreateFile(filePath,
		GENERIC_READ | GENERIC_WRITE, FILE_SHARE_WRITE |
		FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
	// processId（このexeとId）とクラッシュ（例外）の発生したthreadIdを取得
	DWORD processId = GetCurrentProcessId();
	DWORD threadId = GetCurrentThreadId();

	//設定情報を入力
	MINIDUMP_EXCEPTION_INFORMATION minidumpInformation{ 0 };
	minidumpInformation.ThreadId = threadId;
	minidumpInformation.ExceptionPointers = exception;
	minidumpInformation.ClientPointers = TRUE;

	// Dumpを出力。MiniDumpNormalは最低限の情報を出力するフラグ
	MiniDumpWriteDump(GetCurrentProcess(), processId, dumpFileHandle, MiniDumpNormal, &minidumpInformation, nullptr, nullptr);

	// 他に関連づけられているSEH例外ハンドラがあれば実行。通常はプロセスを終了する
	return EXCEPTION_EXECUTE_HANDLER;
}

// ウィンドウプロシージャ
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg,
	WPARAM wparam, LPARAM lparam) {
#ifdef USE_IMGUI
	if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
		return true;
	}
	// メッセージに応じてゲーム固有の処理を行う
#endif // USE_IMGUI
	switch (msg) {
		// ウィンドウが破棄された
	case WM_DESTROY:
		// OSに対して、アプリの終了を伝える
		PostQuitMessage(0);
		return 0;
	}

	// 標準 のメッセージ処理を行う
	return DefWindowProc(hwnd, msg, wparam, lparam);

}

MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename) {

	// 1.中で必要になるファイルの宣言
	MaterialData materialData; // 構築するMaterialData
	std::string line; // ファイルから読んだ1行を格納するもの

	// 2.ファイルを開く
	std::ifstream file(directoryPath + "/" + filename); // ファイルを開く
	assert(file.is_open()); // とりあえず開けなかったら止める

	// 3.実際にファイルを読み、MaterialDataを構築していく
	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream s(line);
		s >> identifier;

		// identifierに応じた処理
		if (identifier == "map_Kd") {
			std::string textureFilename;
			s >> textureFilename;

			// 連結してファイルパスにする
			materialData.textureFilePath = directoryPath + "/" + textureFilename;
		}
	}

	// 4.MaterialData を返す
	return materialData;
}

ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename) {

	// 1. 中で必要となる変数の宣言
	ModelData modelData; // 構築するModelData

	std::vector<Vector4> positions; // 位置
	std::vector<Vector3> normals; // 法線
	std::vector<Vector2> texcoords; // テクスチャ座標
	std::string line; // ファイルから読んだ1行を格納するもの

	// 2. ファイルを開く
	std::ifstream file(directoryPath + "/" + filename); // ファイルを開く
	assert(file.is_open()); // とりあえず開けなかったら止める

	// 3. 実際にファイルを読み、ModelDataを構築していく
	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream s(line);
		s >> identifier; // 先頭の識別子を読む

		// identifierに応じた処理 v:位置
		if (identifier == "v") {
			Vector4 position;
			s >> position.x >> position.y >> position.z;
			position.w = 1.0f;
			positions.push_back(position);
		}                   // vt:テクスチャ座標
		else if (identifier == "vt") {
			Vector2 texcoord;
			s >> texcoord.x >> texcoord.y;
			texcoords.push_back(texcoord);
		}                   // vn:法線
		else if (identifier == "vn") {
			Vector3 normal;
			s >> normal.x >> normal.y >> normal.z;
			normals.push_back(normal);
		}                   // f:面
		else if (identifier == "f") {

			VertexData triangle[3];

			// 面は三角限定。そのほかは未対応
			for (int32_t faceVertex = 0; faceVertex < 3;++faceVertex) {

				//．．．ここは今までと同じ．．．
				std::string vertexDefinition;
				s >> vertexDefinition;

				// 頂点の要素へのIndexは「位置/UV/法線」で格納されているので、分解してIndexを取得する
				std::istringstream v(vertexDefinition);
				uint32_t elementIndices[3];
				for (int32_t element = 0; element < 3;++element) {
					std::string index;
					std::getline(v, index, '/'); // /区切りでインデックスを読んでいく
					elementIndices[element] = std::stoi(index);
				}

				// 要素へのIndexから、実際の要素の値を取得して、頂点を構築する
				Vector4 position = positions[elementIndices[0] - 1];
				position.x *= -1;
				Vector2 texcoord = texcoords[elementIndices[1] - 1];
				Vector3 normal = normals[elementIndices[2] - 1];
				normal.x *= -1;
				texcoord.y = 1.0f - texcoord.y;
				VertexData vertex = { position,texcoord,normal };

				triangle[faceVertex] = { position,texcoord,normal };
			}
			// 頂点を逆順で登録することで、周り順を逆にする
			modelData.vertices.push_back(triangle[2]);
			modelData.vertices.push_back(triangle[1]);
			modelData.vertices.push_back(triangle[0]);
		}
		else if (identifier == "mtllib") {
			// materialTemplateLibraryファイルの名前を取得する
			std::string materialFilename;
			s >> materialFilename;

			// 基本的にobjファイルと同一階層にmtlは存在させるので、ディレクトリ名とファイル名を渡す
			modelData.material = LoadMaterialTemplateFile(directoryPath, materialFilename);
		}
	}

	// 4. ModelDataを返す
	return modelData;
}


SoundData SoundLoadWave(const char* filename) {

	// 1. ファイルオープン
	// ファイル入力ストリームのインスタンス
	std::ifstream file;

	// .wavファイルをバイナリモードで開く
	file.open(filename, std::ios_base::binary);

	// ファイルオープン失敗を検出する
	assert(file.is_open());

	// 2. .wavデータ読み込み
	// RIFFヘッダーの読み込み
	RiffHeader riff;
	file.read((char*)&riff, sizeof(riff));

	// ファイルがRIFFかチェック
	if (strncmp(riff.type, "WAVE", 4) != 0) {
		assert(0);
	}

	// Formatチャンクの読み込み
	FormatChunk format = {};

	// チャンクヘッダーの確認
	file.read((char*)&format, sizeof(ChunkHeader));
	if (strncmp(format.chunk.id, "fmt ", 4) != 0) {
		assert(0);
	}

	// チャンク本体の読み込み
	assert(format.chunk.size <= sizeof(format.fmt));
	file.read((char*)&format.fmt, format.chunk.size);

	// Dataチャンクの読み込み
	ChunkHeader data;
	file.read((char*)&data, sizeof(data));

	// JUNKチャンクを検出した場合
	if (strncmp(data.id, "JUNK", 4) == 0) {

		// 読み取り位置をJUNKチャンクの終わりまで進める
		file.seekg(data.size, std::ios_base::cur);

		// 再読み込み
		file.read((char*)&data, sizeof(data));
	}

	if (strncmp(data.id, "data", 4) != 0) {
		assert(0);
	}

	// Dataチャンクのデータ部（波形データ)の読み込み
	char* pBuffer = new char[data.size];
	file.read(pBuffer, data.size);

	// 3. ファイルクローズ
	// Waveファイルを閉じる
	file.close();

	// 4. 読み込んだ音声データをreturn
	SoundData soundData = {};

	soundData.wfex = format.fmt;
	soundData.pBuffer = reinterpret_cast<BYTE*>(pBuffer);
	soundData.bufferSize = data.size;

	return soundData;
}

// 音声データの解散
void SoundUnload(SoundData* soundData) {

	// バッファののメモリを解放
	delete[] soundData->pBuffer;

	soundData->pBuffer = 0;
	soundData->bufferSize = 0;
	soundData->wfex = {};
}


void SoundPlayWave(IXAudio2* xAudio2, const SoundData& soundData) {

	HRESULT hr;

	// 波形フォーマットを基にSourceVoiceの生成
	IXAudio2SourceVoice* pSourceVoice = nullptr;
	hr = xAudio2->CreateSourceVoice(&pSourceVoice, &soundData.wfex);
	assert(SUCCEEDED(hr));

	// 再生する波形データの設定
	XAUDIO2_BUFFER buf{};
	buf.pAudioData = soundData.pBuffer;
	buf.AudioBytes = soundData.bufferSize;
	buf.Flags = XAUDIO2_END_OF_STREAM;

	// 波形データの再生
	hr = pSourceVoice->SubmitSourceBuffer(&buf);
	hr = pSourceVoice->Start();
}

//Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{


	//assert(false && &"assertのテストだよ");

	D3DResourceLeakChecker leakCheck;
	HRESULT hr = CoInitializeEx(0, COINIT_MULTITHREADED);
	assert(SUCCEEDED(hr));
	SetUnhandledExceptionFilter(ExportDump);

	WinApp* winApp = nullptr;

	winApp = new WinApp();
	winApp->Initialize();

	DirectXCommon* dxCommon = nullptr;
	dxCommon = new DirectXCommon();
	dxCommon->Initialize(winApp);

	TextureManager::GetInstance()->Initialize(dxCommon);

	/////////////////////////////////////////////////////////////↑ここまでWindow処理


	// 文字列を格納
	std::string str0 = { "STRING!!!" };

	// 整数を文字列にする
	std::string str1{ std::to_string(10) };


	// ログのディレクトリを用意
	std::filesystem::create_directory("logs");

	// 現在時刻を取得（UTC時刻）
	std::chrono::system_clock::time_point now = std::chrono::system_clock::now();

	// ログファイルの名前にコンマ何秒はいらないので、削って秒にする
	std::chrono::time_point < std::chrono::system_clock, std::chrono::seconds>
		nowSeconds = std::chrono::time_point_cast<std::chrono::seconds>(now);

	// 日本時間（PCの設定時間）に変換
	std::chrono::zoned_time localeTime{ std::chrono::current_zone(),nowSeconds };

	// formatを使って年月日_時分秒の文字列に変換
	std::string dateString = std::format("{:%Y%m%d_%H%M%S}", localeTime);

	// 時刻を使ってファイル名を決定
	std::string logFilePath = std::string("logs/") + dateString + ".log";

	// ファイルを作って書き込み準備
	std::ofstream logStream(logFilePath);


	//////////////////////////////////////////////////////////↓ここからDirectX12

	//dxcommon->DeviceInitialize();

	//////////////////////////////////////////////////////////////////////////////////////////////////////////

	//dxCommon->CommandListInitialize();

	///////////////////////////////////////////////////////////////////////////////////↓スワップチェーン

	//dxCommon->SwapChainInitialize();	


	// dxCommon->RenderTargetViewInitialize();

	// 初期値0でFenceを作る
// dxCommon->FenceInitialize();


// dxcCompilerを初期化
	// dxCommon->DxcCompilerInitialize();

	// Input呼び出し

	Input* input = nullptr;
	input = new Input();
	input->Initialize(winApp);



	///////////////////////////////////////////////////////////////////////////////////


	// 1枚目のテクスチャを読み込む
	TextureManager::GetInstance()->LoadTexture("resources/uvChecker.png");

	// 2枚目のテクスチャを読み込む
	TextureManager::GetInstance()->LoadTexture("resources/monsterBall.png");

	// モデル読み込み
	ModelData modelData = LoadObjFile("resources", "plane.obj");

	// 2枚目のTextureを読んで転送する
	DirectX::ScratchImage mipImages2 = dxCommon->LoadTexture(modelData.material.textureFilePath);
	const DirectX::TexMetadata& metadata2 = mipImages2.GetMetadata();
	Microsoft::WRL::ComPtr<ID3D12Resource> textureResource2 = dxCommon->CreateTextureResource(metadata2);
	dxCommon->UploadTextureData(textureResource2, mipImages2);


	// metaDataを基にSRVを設定
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc2{};
	srvDesc2.Format = metadata2.format;
	srvDesc2.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc2.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; // 2Dテクスチャ
	srvDesc2.Texture2D.MipLevels = UINT(metadata2.mipLevels);

	// SRVを作成するDescriptorHeapの場所を決める
	D3D12_CPU_DESCRIPTOR_HANDLE textureSrvHandleCPU = dxCommon->GetSRVCPUDescriptorHandle(1);
	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU = dxCommon->GetSRVGPUDescriptorHandle(1);

	D3D12_CPU_DESCRIPTOR_HANDLE textureSrvHandleCPU2 = dxCommon->GetSRVCPUDescriptorHandle(2);
	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU2 = dxCommon->GetSRVGPUDescriptorHandle(2);

	// 先頭はImGuiが使っているのでその次を使う
	textureSrvHandleCPU.ptr += dxCommon->GetDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	textureSrvHandleGPU.ptr += dxCommon->GetDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

	// SRVの生成

	dxCommon->GetDevice()->CreateShaderResourceView(textureResource2.Get(), &srvDesc2, textureSrvHandleCPU2);

	////////////////////////////////////////////////////////////////////////////////////////////
	SpriteCommon* spriteCommon = nullptr;
	spriteCommon = new SpriteCommon();
	spriteCommon->Initialize(dxCommon);

	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLight = dxCommon->CreateBufferResource(sizeof(DirectionalLight));

	DirectionalLight* directionalLightData = nullptr;

	directionalLight->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData));

	directionalLightData->color = { 1.0f,1.0f,1.0f,1.0f };
	directionalLightData->direction = { 0.0f,-1.0f,0.0f };
	directionalLightData->intensity = 1.0f;

	//std::vector<Sprite*> sprites;
	//for (uint32_t i = 0;i < 5;++i) {
	//	Sprite* sprite = new Sprite();
	//	// 画像を交互に指定する
	//	if (i % 2 == 0) {
	//		sprite->Initialize(spriteCommon, "resources/uvChecker.png");
	//	}
	//	else {
	//		sprite->Initialize(spriteCommon, "resources/monsterBall.png");
	//	}
	//	sprite->GetTransform().translate.x = 100.0f + i * 150.0f;
	//	sprite->GetTransform().scale.x = 0.2f;
	//	sprite->GetTransform().scale.y = 0.3f;

	//	sprites.push_back(sprite);

	//}
	Sprite* sprite = nullptr;
	sprite = new Sprite();
	sprite->Initialize(spriteCommon, "resources/uvChecker.png");


	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMaterialResourceObj = dxCommon->CreateBufferResource(sizeof(TransformationMatrix));

	// データを書き込む
	TransformationMatrix* transformationMaterialDataObj = nullptr;

	// 書き込むためのアドレスを取得
	transformationMaterialResourceObj->Map(0, nullptr, reinterpret_cast<void**>(&transformationMaterialDataObj));

	// 単位行列を書き込んでおく
	transformationMaterialDataObj->World = MakeIdentity4x4();
	transformationMaterialDataObj->WVP = MakeIdentity4x4();


	// マテリアル用のリソースを作る。今回はcolor1つ分のサイズを用意する
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResourceObj = dxCommon->CreateBufferResource(sizeof(Sprite::Material));

	// マテリアルにデータを書き込む
	Sprite::Material* materialDataObj = nullptr;

	// 書き込むためのアドレスを取得
	materialResourceObj->Map(0, nullptr, reinterpret_cast<void**>(&materialDataObj));

	// 今回は赤を書き込んでみる
	materialDataObj->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	materialDataObj->enableLighting = 1;
	materialDataObj->uvTransform = MakeIdentity4x4();


	// DepthstencilStateの設定
	D3D12_DEPTH_STENCIL_DESC depthStencilDesc{};

	// Depthの機能を有効にする
	depthStencilDesc.DepthEnable = true;

	// 書き込みします
	depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;

	// 比較関数はLessWqual。つまり、近ければ描画される
	depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;

	// 誰も捕捉しなかった場合に(Unhandled)、補足する関数を登録
	// main関数始まってすぐに登録すると良い

	MSG msg{};

	Transforms transform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };

	Transforms cameraTransform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-5.0f} };


	DebugCamera* debugCamera = nullptr;

	debugCamera = new DebugCamera();
	debugCamera->Initialize();


	Microsoft::WRL::ComPtr<IXAudio2> xAudio2;
	IXAudio2MasteringVoice* masterVoice;

	// XAudioエンジンのインスタンスを生成
	hr = XAudio2Create(&xAudio2, 0, XAUDIO2_DEFAULT_PROCESSOR);

	// マスターボイス生成
	hr = xAudio2->CreateMasteringVoice(&masterVoice);

	// 音声読み込み
	SoundData soundData1 = SoundLoadWave("Resources/Alarm01.wav");

	// 音声再生
	SoundPlayWave(xAudio2.Get(), soundData1);

	//ウィンドウボタンの×ボタンが押されるまでループ
	while (true) {

		// Windowsのメッセージ処理
		if (winApp->ProcessMessage()) {

			// ゲームループを抜ける
			break;
		}
		else {

			// キーボード情報の取得開始
			input->Update();

			// 数字の0キーが押されていたら
			if (input->TriggerKey(DIK_0))
			{
				OutputDebugStringA("Hit 0\n"); // 出力ウィンドウに「Hit 0」と表示
			}
			debugCamera->Update(/*{io.MouseDelta.x, io.MouseDelta.y}*/);

			//ゲームの処理
			//transform.rotate.y += 0.03f;
			Matrix4x4 worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
			Matrix4x4 viewMatrix = debugCamera->GetViewMatrix();
			Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f, float(WinApp::kClientWidth) / float(WinApp::kClientHeight), 0.1f, 100.0f);
			Matrix4x4 worldviewProjectionMatrix = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));

			transformationMaterialDataObj->WVP = worldviewProjectionMatrix;
			transformationMaterialDataObj->World = worldMatrix;

			/*for (auto sprite : sprites) {
				sprite->Update();
			}*/
			sprite->Update();
			/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef USE_IMGUI
			ImGui_ImplDX12_NewFrame();
			ImGui_ImplWin32_NewFrame();

			ImGui::NewFrame();
			// 開発用UIの処理。実際に開発用のUIを出す場合はここをゲーム固有の処理に置き換える
			ImGui::ShowDemoWindow();
			ImGui::Begin("Debug");



			if (ImGui::TreeNode("Cameras")) {
				ImGui::DragFloat3("CameraTranslate", &cameraTransform.translate.x, 0.01f, -20.0f);
				ImGui::SliderAngle("CameraRotateX", &cameraTransform.rotate.x);
				ImGui::SliderAngle("CameraRotateY", &cameraTransform.rotate.y);
				ImGui::SliderAngle("CameraRotateZ", &cameraTransform.rotate.z);
				ImGui::DragFloat3("CameraScale", &cameraTransform.scale.x, 0.1f, 20.0f);

				ImGui::TreePop();
			}

			if (ImGui::TreeNode("Obj")) {

				ImGui::SliderAngle("objRotateX", &transform.rotate.x);
				ImGui::SliderAngle("objRotateY", &transform.rotate.y);
				ImGui::SliderAngle("objRotateZ", &transform.rotate.z);


				ImGui::TreePop();
			}



			if (ImGui::TreeNode("Ligthing")) {

				ImGui::DragFloat3("LightDirection", &directionalLightData->direction.x, 0.01f, 10.0f);
				ImGui::DragFloat("LightIntensity", &directionalLightData->intensity, 0.01f, 10.0f);
				ImGui::DragFloat4("LightColor", &directionalLightData->color.x);

				ImGui::TreePop();
			}

			//Vector4 color = sprites[0]->GetColor();
			Vector4 color = sprite->GetColor();


			ImGui::ColorEdit4("SpriteColor", materialColorSprite);

			ImGui::ColorEdit4("OBJColor", materialColor);

			if (ImGui::TreeNode("Sprite")) {

				ImGui::DragFloat2("spriteTranslate", &sprite->GetTransform().translate.x, 0.01f, -10.0f, 1280.0f);
				ImGui::DragFloat2("spriteScale", &sprite->GetTransform().scale.x, 0.01f, -10.0f, 1280.0f);
				ImGui::SliderAngle("UVTRotate", &sprite->GetTransform().rotate.z);

				ImGui::TreePop();
			}

			if (ImGui::TreeNode("UVTransform")) {

				ImGui::DragFloat2("UVTranslate", &sprite->GetUVTransform().translate.x, 0.01f, -10.0f, 10.0f);
				ImGui::DragFloat2("UVScale", &sprite->GetUVTransform().scale.x, 0.01f, -10.0f, 10.0f);
				ImGui::SliderAngle("UVRotate", &sprite->GetUVTransform().rotate.z);

				ImGui::TreePop();
			}

			ImGui::End();
			ImGui::Render();

#endif // USE_IMGUI

			dxCommon->PreDraw();

			spriteCommon->CommonScreenSettings();
			sprite->SetColor({ materialColorSprite[0],materialColorSprite[1],materialColorSprite[2],materialColorSprite[3] });
			materialDataObj->color = {
				materialColor[0],
				materialColor[1],
				materialColor[2],
				materialColor[3]
			};

			materialDataObj->enableLighting = 1;

			//dxCommon->GetCommandList()->IASetIndexBuffer(&indexBufferViewSprite);
			dxCommon->GetCommandList()->SetGraphicsRootConstantBufferView(0, materialResourceObj->GetGPUVirtualAddress());
			//dxCommon->GetCommandList()->SetGraphicsRootConstantBufferView(1, transformationResource->GetGPUVirtualAddress());
			dxCommon->GetCommandList()->SetGraphicsRootConstantBufferView(3, directionalLight->GetGPUVirtualAddress());




			Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> heaps[] = {
			 dxCommon->GetSRVDescriptorHeap()
			};
			dxCommon->GetCommandList()->SetDescriptorHeaps(1, heaps->GetAddressOf());
			// 実際のcommandListのImGuiの描画コマンドを積む
			dxCommon->GetCommandList()->SetGraphicsRootDescriptorTable(2, textureSrvHandleGPU);



			//--------------------------------------
			// 三角形描画
			//--------------------------------------


			//dxCommon->GetCommandList()->SetGraphicsRootSignature(rootSignature.Get());
			//dxCommon->GetCommandList()->SetPipelineState(graphicsPipelineState.Get());
			//dxCommon->GetCommandList()->IASetVertexBuffers(0, 1, &vertexBufferview);
			//dxCommon->GetCommandList()->SetGraphicsRootConstantBufferView(1, transformationMaterialResourceObj->GetGPUVirtualAddress());

			//materialDataObj->enableLighting = 1;
			//dxCommon->GetCommandList()->DrawInstanced(UINT(modelData.vertices.size()), 1, 0, 0);

			// スプライト用
			/*for (uint32_t i = 0;i < sprites.size();++i) {
				sprites[i]->Draw();
			}*/
			sprite->Draw();
			//--------------------------------------
			// ImGui描画
			//--------------------------------------
#ifdef USE_IMGUI
			ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), dxCommon->GetCommandList());
#endif // USE_IMGUI

			dxCommon->PostDraw();

		}

	}
#ifdef USE_IMGUI
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
#endif




	// 解放処理
	delete input;
	delete winApp;
	/*for (uint32_t i = 0;i < sprites.size();++i) {
		delete sprites[i];
	}*/
	delete sprite;
	delete spriteCommon;
	winApp = nullptr;

	//xAudio2解放
	xAudio2.Reset();

	// 音声データ解放
	SoundUnload(&soundData1);
	winApp->Finalize();
	TextureManager::GetInstance()->Finalize();
	return 0;
}
