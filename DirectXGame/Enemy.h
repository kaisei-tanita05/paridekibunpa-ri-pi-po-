#pragma once
#include "HitEffect.h"
#include "IEnemyState.h"
#include "KamataEngine.h"
#include "MapChipField.h"
#include "Math.h"
#include "UpData.h"
#include <memory>

class Player;
class GameScene;
class EnemyBullet;
class MapChipField;

class Enemy {
public:
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const KamataEngine::Vector3& position);
	void UpDate();
	void Draw();

	void ChangeState(std::unique_ptr<IEnemyState> newState);

	AABB GetAABB();
	KamataEngine::Vector3 GetWorldPosition();
	void OnCollision(const Player* player);
	void OnCollision2(const EnemyBullet* bullet);

	bool IsDead() const { return isDead_; }
	void SetDead(bool flag) { isDead_ = flag; }
	bool IsCollisionDisabled() const { return isCollisionDisabled_; }

	void SetGameScene(GameScene* gameScene) { gameScene_ = gameScene; }
	void SetPosition(const KamataEngine::Vector3& position) { position_ = position; }
	const KamataEngine::Vector3& GetPosition() const { return position_; }
	void SetStop(bool flag) { isStop_ = flag; }

	// 敵の移動範囲を設定
	void SetPatrolRange(float minX, float maxX);

	// MapChipFieldを設定
	void SetMapChipField(MapChipField* mapChipField) { mapChipField_ = mapChipField; }

	// 状態クラスから呼び出される更新処理
	void UpdateWalk();
	void UpdateDefeated(float t);
	void OnDefeatedFinished();

private:
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Model* model_ = nullptr;
	UpData* upData = nullptr;
	KamataEngine::Camera* camera_ = nullptr;

	static inline const float kWalkSpeed = 0.05f;
	KamataEngine::Vector3 velocity_ = {};

	static inline const float kWalkMotionAngleStart = -10.0f;
	static inline const float kWalkMotionAngleEnd = 40.0f;
	static inline const float kWalkMotionTime = 1.0f;
	float walkTimer = 0.0f;

	static inline const float kWidth = 0.8f;
	static inline const float kHeight = 0.8f;

	KamataEngine::Vector3 position_;
	bool isDead_ = false;
	bool isCollisionDisabled_ = false;
	GameScene* gameScene_ = nullptr;

	MapChipField* mapChipField_ = nullptr;

	// 敵の移動範囲
	float patrolMinX_ = 0.0f;
	float patrolMaxX_ = 0.0f;

	// 移動方向
	float moveDirection_ = -1.0f;

	static inline const float kShootInterval = 2.0f;
	float shootTimer_ = 0.0f;
	bool isStop_ = false;

	static inline const float kDefeatedMotionAngleStart = 0.0f;
	static inline const float kDefeatedMotionAngleEnd = -60.0f;

	uint32_t enemyDessSEHandle_ = 0;
	uint32_t playEnemyDessSEHandle_ = 0;

	std::unique_ptr<IEnemyState> currentState_;
};