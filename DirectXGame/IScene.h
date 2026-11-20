#pragma once
#include <memory>

/// <summary>
/// シーンの共通基底クラス
/// </summary>
class IScene {
public:
	virtual ~IScene() = default;

	virtual void Initialize() = 0;
	virtual void Update() = 0;
	virtual void Draw() = 0;

	// 次のシーンを返す（遷移しない場合は nullptr を返す）
	virtual std::unique_ptr<IScene> NextScene() = 0;
};