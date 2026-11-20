#pragma once
#include "CameraController.h"
#include "DeathParticles.h"
#include "Enemy.h"
#include "Fade.h"
#include "HitEffect.h"
#include "IGamePhaseState.h"
#include "IScene.h"
#include "MapChipField.h"
#include "MoveBlock.h"
#include "Player.h"
#include "Skydome.h"
#include "UpData.h"
#include "enemyBullet.h"
#include <KamataEngine.h>
#include <list>
#include <memory>

class GameScene : public IScene {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override;
	std::unique_ptr<IScene> NextScene() override;
	~GameScene() override;

	void ChangePhase(std::unique_ptr<IGamePhaseState> newPhase);

	void GenerateBlocks();
	void CheckAllCollisions();

	bool IsFinished() const { return finished_; }
	void SetFinished(bool flag) { finished_ = flag; }
	bool IsBounce() const { return isBounce; }

	void CreateHitEffect(const KamataEngine::Vector3& position);
	KamataEngine::Vector3 GetWorldPosition() const;
	AABB GetAABB();

	Player* GetPlayer() const { return player_; }
	bool IsPauseActive() const { return pauseMenuActive_; }
	int GetPauseSelection() const { return pauseSelection_; }
	void CreateEnemyBullet(const KamataEngine::Vector3& position, const KamataEngine::Vector3& speed);
	bool IsClear() const { return currentPhase_ ? currentPhase_->IsClear() : false; }

	// フェーズ状態クラスから呼び出される各種更新処理
	void StartFadeIn(float duration);
	void StartFadeOut(float duration);
	bool UpdateFadeAndCheckFinished();
	void StopBGM();

	void UpdateCameraAndBlocks();
	void UpdatePlayPhaseObjects();
	void UpdateDeathAndFadeOutObjects();
	void StartDeathParticles();
	bool UpdateDeathParticlesAndCheckFinished();
	bool AreAllEnemiesDefeated() const { return enemies_.empty(); }

private:
	// 現在のゲーム内フェーズ（State Pattern）
	std::unique_ptr<IGamePhaseState> currentPhase_;

	uint32_t textureHandle_ = 0;
	KamataEngine::Sprite* sprite_ = nullptr;
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Model* blockModel_ = nullptr;
	KamataEngine::Model* goalModel_ = nullptr;
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Camera camera_;

	std::vector<std::vector<KamataEngine::WorldTransform*>> worldTransformBlocks_;
	std::vector<std::vector<MapChipType>> blockTypes_;
	std::vector<std::vector<bool>> trap2Visibility_;

	KamataEngine::DebugCamera* debugCamera_ = nullptr;
	Player* player_ = nullptr;
	Enemy* enemy_ = nullptr;
	bool isDebugCameraActive_ = false;

	Skydome* skydome_ = nullptr;
	KamataEngine::Model* modelSkydome_ = nullptr;
	KamataEngine::Model* modelPlayer_ = nullptr;
	KamataEngine::Model* modelAttack_ = nullptr;
	KamataEngine::Model* enemy_model_ = nullptr;
	KamataEngine::Model* modelGoal_ = nullptr;
	KamataEngine::Model* modelArrow_ = nullptr;
	KamataEngine::WorldTransform worldTransformArrow_;

	MapChipField* mapChipField_ = nullptr;
	CameraController* CController_ = nullptr;
	std::list<Enemy*> enemies_;
	std::list<EnemyBullet*> enemyBullets_;
	bool isBounce = false;
	KamataEngine::Model* enemyBulletModel_ = nullptr;

	DeathParticles* deathParticles_ = nullptr;
	KamataEngine::Model* deathParticle_model_ = nullptr;

	bool finished_ = false;
	Fade* fade_ = nullptr;
	UpData* upData = nullptr;

	std::list<HitEffect*> hitEffects_;
	KamataEngine::Model* particle_model_ = nullptr;

	static inline const float kWidth = 0.8f;
	static inline const float kHeight = 0.8f;

	bool pauseMenuActive_ = false;
	int pauseSelection_ = 0;

	KamataEngine::Sprite* pauseMenuBackGround_ = nullptr;
	KamataEngine::Sprite* pauseMenu_ = nullptr;
	KamataEngine::Sprite* pauseMenuRetryButton1_ = nullptr;
	KamataEngine::Sprite* pauseMenuRetryButton2_ = nullptr;
	KamataEngine::Sprite* pauseMenuTitleButton1_ = nullptr;
	KamataEngine::Sprite* pauseMenuTitleButton2_ = nullptr;
	KamataEngine::Sprite* pauseMenuBackGame_ = nullptr;
	KamataEngine::Sprite* pauseMenuBackGame2_ = nullptr;
	KamataEngine::Sprite* chooseTexture_ = nullptr;

	int32_t pauseMenuBackgroundHandle_ = 0;
	int32_t pauseMenuHandle_ = 0;
	int32_t pauseMenuRestartButton1Handle_ = 0;
	int32_t pauseMenuRestartButton2Handle_ = 0;
	int32_t pauseMenuTitleButton1Handle_ = 0;
	int32_t pauseMenuTitleButton2Handle_ = 0;
	int32_t pauseMenuBackGameHandle_ = 0;
	int32_t pauseMenuBackGame2Handle_ = 0;
	int32_t chooseTextureHandle_ = 0;

	int32_t dieCount_ = 60;
	uint32_t BGMHandle_ = 0;
	uint32_t voiceHandle_ = 0;
	uint32_t SEHandle_ = 0;
	uint32_t pariSEHandle_ = 0;
	uint32_t playpariSEHandle_ = 0;

	std::list<MoveBlock*> moveBlocks_;
};