#include "IScene.h"
#include "TitleScene.h"
#include <KamataEngine.h>
#include <Windows.h>
#include <memory>

using namespace KamataEngine;

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	KamataEngine::Initialize();

	DirectXCommon* dxCommon = DirectXCommon::GetInstance();

	// 初期シーンを基底クラスポインタで保持
	std::unique_ptr<IScene> currentScene = std::make_unique<TitleScene>();
	currentScene->Initialize();

	// メインループ
	while (true) {

		if (KamataEngine::Update()) {
			break;
		}

		// ポリモーフィズムによる更新
		currentScene->Update();

		// 遷移先が返されたらシーンを切り替え
		if (auto nextScene = currentScene->NextScene()) {
			currentScene = std::move(nextScene);
		}

		// 描画更新
		dxCommon->PreDraw();

		// ポリモーフィズムによる描画
		currentScene->Draw();

		// 描画終了
		dxCommon->PostDraw();
	}

	// unique_ptr により自動的に解放される
	currentScene.reset();

	KamataEngine::Finalize();

	return 0;
}