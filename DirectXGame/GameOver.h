// GameOver.h
#pragma once
#include "Fade.h"
#include "IScene.h"
#include "KamataEngine.h"
#include "UpData.h"
#include <memory>

class GameOver : public IScene {
public:
	enum class Phase {
		kFadeIn,
		kMain,
		kFadeOut,
	};

	enum class LookState { kIdle, kLookStart, kLooking, kLookEnd };

	~GameOver() override;

	void Initialize() override;
	void Update() override;
	void Draw() override;
	std::unique_ptr<IScene> NextScene() override;

	bool IsFinished() const { return finished_; }

private:
	static inline const float kTimeGameOverMove = 2.0f;

	KamataEngine::Camera camera_;
	KamataEngine::WorldTransform worldTransformGameOver_;
	KamataEngine::WorldTransform worldTransformPlayer_;
	KamataEngine::WorldTransform worldTransformIdiotFace_;

	KamataEngine::Model* modelPlayer_ = nullptr;
	KamataEngine::Model* modelGameOver_ = nullptr;
	KamataEngine::Model* modelIdiotFace_ = nullptr;

	float counter_ = 0.0f;
	bool finished_ = false;
	Fade* fade_ = nullptr;
	Phase phase_ = Phase::kFadeIn;
	UpData* upData = nullptr;
	bool isApproaching_ = true;
	LookState lookState_ = LookState::kIdle;

	float lookTimer_ = 0.0f;
	static inline const float kLookCycle = 2.0f;
	static inline const float kMaxLookAngle = 0.4f;
	static inline const float kLookAngle = 0.8f;
	static inline const float kLookStartTime = 0.2f;
	static inline const float kLookingTime = 0.5f;
	static inline const float kLookEndTime = 0.3f;
	static inline const float kIdleCooldownMin = 1.5f;
	static inline const float kIdleCooldownMax = 3.5f;
	float idleCooldown_ = 0.0f;
};