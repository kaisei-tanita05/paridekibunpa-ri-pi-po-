// TitleScene.h
#pragma once
#include "Fade.h"
#include "IScene.h"
#include "KamataEngine.h"
#include "Player.h"
#include "UpData.h"
#include <memory>

class TitleScene : public IScene {
public:
	enum class Phase {
		kFadeIn,
		kMain,
		kFadeOut,
	};

	~TitleScene() override;

	void Initialize() override;
	void Update() override;
	void Draw() override;
	std::unique_ptr<IScene> NextScene() override;

	bool IsFinished() const { return finished_; }

private:
	static inline const float kTimeTitleMove = 2.0f;

	KamataEngine::Camera camera_;
	KamataEngine::WorldTransform worldTransformTitle_;
	KamataEngine::WorldTransform worldTransformPlayer_;

	KamataEngine::Model* modelPlayer_ = nullptr;
	KamataEngine::Model* modelTitle_ = nullptr;

	float counter_ = 0.0f;
	bool finished_ = false;

	Fade* fade_ = nullptr;
	Phase phase_ = Phase::kFadeIn;
	UpData* upData = nullptr;
	Player player_;
	KamataEngine::Model* modelEnemy_ = nullptr;
};