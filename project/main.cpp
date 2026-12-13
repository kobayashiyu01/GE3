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
#include "Object3dCommon.h"
#include "Object3d.h"
#include "ModelCommon.h"
#include "Model.h"
#include "ModelManager.h"
#include "TextureManager.h"
#include "PipeLineManager.h"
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
#pragma region 基盤システムの初期化
	WinApp* winApp = nullptr;
	DirectXCommon* dxCommon = nullptr;
	SpriteCommon* spriteCommon = nullptr;
	Object3dCommon* object3dCommon = nullptr;
	PipelineManager* pipelineManager = nullptr;

	winApp = new WinApp();
	dxCommon = new DirectXCommon();
	spriteCommon = new SpriteCommon();
	object3dCommon = new Object3dCommon();
	pipelineManager = new PipelineManager();

	winApp->Initialize();
	dxCommon->Initialize(winApp);
	TextureManager::GetInstance()->Initialize(dxCommon);
	ModelManager::GetInstance()->Initialize(dxCommon);
	pipelineManager->Initialize(dxCommon);
	spriteCommon->Initialize(dxCommon, pipelineManager);
	object3dCommon->Initialize(dxCommon, pipelineManager);


#pragma endregion 基盤システムの初期化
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

	Input* input = nullptr;
	input = new Input();
	input->Initialize(winApp);

	///////////////////////////////////////////////////////////////////////////////////

	// 1枚目のテクスチャを読み込む
	TextureManager::GetInstance()->LoadTexture("resources/uvChecker.png");

	// 2枚目のテクスチャを読み込む
	TextureManager::GetInstance()->LoadTexture("resources/monsterBall.png");

	Sprite* sprite = nullptr;
	sprite = new Sprite();
	sprite->Initialize(spriteCommon, "resources/uvChecker.png");

	ModelManager::GetInstance()->LoadModel("plane.obj");

	Object3d* object3d = nullptr;
	object3d = new Object3d();
	object3d->Initialize(object3dCommon);
	object3d->SetModel("plane.obj");
	object3d->SetTranslate({ -1.5f, 0.0f, 0.0f });

	Object3d* object3d2 = nullptr;
	object3d2 = new Object3d();
	object3d2->Initialize(object3dCommon);
	object3d2->SetModel("plane.obj");
	object3d->SetTranslate({ 1.5f, 0.0f, 0.0f });


	MSG msg{};

	Transforms cameraTransform{ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-5.0f } };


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


			Matrix4x4 viewMatrix = debugCamera->GetViewMatrix();
			Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(
				0.45f, float(WinApp::kClientWidth) / float(WinApp::kClientHeight), 0.1f, 100.0f);

			object3d->Update(viewMatrix, projectionMatrix);
			object3d2->Update(viewMatrix, projectionMatrix);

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

			if (ImGui::TreeNode("Sprite")) {

				Vector4 color = sprite->GetColor();
				ImGui::ColorEdit4("SpriteColor", materialColorSprite);

				Vector2 position = sprite->GetPosition();
				ImGui::DragFloat2("spritePosition", &position.x, 1.0f, 0.0f, 1280.0f);
				sprite->SetPosition(position);
				float rotation = sprite->GetRotation();
				ImGui::SliderAngle("spriteRotation", &rotation);
				sprite->SetRotation(rotation);
				Vector2 size = sprite->GetSize();
				ImGui::DragFloat2("spriteSize", &size.x, 1.0f, 0.0f, 1280.0f);
				sprite->SetSize(size);


				if (ImGui::TreeNode("UVTransform")) {

					ImGui::DragFloat2("UVTranslate", &sprite->GetUVTransform().translate.x, 0.01f, -10.0f, 10.0f);
					ImGui::DragFloat2("UVScale", &sprite->GetUVTransform().scale.x, 0.01f, -10.0f, 10.0f);
					ImGui::SliderAngle("UVRotate", &sprite->GetUVTransform().rotate.z);

					ImGui::TreePop();
				}
				ImGui::TreePop();
			}

			if (ImGui::TreeNode("Obj")) {

				ImGui::ColorEdit4("OBJColor", materialColor);
				Vector3 rotate = object3d->GetRotate();
				ImGui::SliderAngle("objRotateX", &rotate.x);
				ImGui::SliderAngle("objRotateY", &rotate.y);
				ImGui::SliderAngle("objRotateZ", &rotate.z);
				object3d->SetRotate(rotate);

				if (ImGui::TreeNode("Ligthing")) {

					float lightIntensity = object3d->GetLightIntensity();
					ImGui::DragFloat("LightIntensity", &lightIntensity, 0.01f, 0.0f, 10.0f);
					object3d->SetLightIntensity(lightIntensity);

					ImGui::TreePop();
				}
				ImGui::TreePop();
			}

			ImGui::End();
			ImGui::Render();

#endif // USE_IMGUI

			dxCommon->PreDraw();

			// ---- 3D ----
			object3dCommon->CommonScreenSettings();
			object3d->Draw();
			object3d2->Draw();

			// ---- 2D ----
			spriteCommon->CommonScreenSettings();
			sprite->SetColor({ materialColorSprite[0], materialColorSprite[1],
							   materialColorSprite[2], materialColorSprite[3] });
			sprite->Draw();

#ifdef USE_IMGUI
			ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), dxCommon->GetCommandList());
#endif
			dxCommon->PostDraw();

		}

	}

	// 解放処理
#ifdef USE_IMGUI
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
#endif


	// 音声データ解放
	SoundUnload(&soundData1);
	//xAudio2解放
	xAudio2.Reset();

	delete object3d2;
	delete object3d;
	delete sprite;
	delete object3dCommon;
	delete spriteCommon;
	pipelineManager->Finalize();
	delete pipelineManager;
	delete debugCamera;
	delete input;


	ModelManager::GetInstance()->Finalize();
	TextureManager::GetInstance()->Finalize();
	delete dxCommon;
	winApp->Finalize();
	delete winApp;
	winApp = nullptr;

	CoUninitialize();

	return 0;
}
