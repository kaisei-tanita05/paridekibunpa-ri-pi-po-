#pragma once
#include "IPlayerState.h"
#include "MapChipField.h"
#include "Math.h"
#include "UpData.h"
#include "enemyBullet.h"
#include <KamataEngine.h>
#include <algorithm>
#include <cassert>
#include <memory>
#include <numbers>

class MapChipField;
class Enemy;
class MoveBlock;

class Player {
public:
	enum class LRDirection {
		kRight,
		kLeft,
	};

	enum Corner { kRightBottom, kLeftBottom, kRightTop, kLeftTop, kNumCorner };

	// マップチップとの当たり判定情報（状態クラスからも利用するためpublic）
	struct CollisionMapInfo {
		bool ceiling = false;
		bool landing = false;
		bool hitWall = false;
		KamataEngine::Vector3 move;
	};

	void Initialize(KamataEngine::Model* model_, KamataEngine::Model* modelAttack, KamataEngine::Camera* camera_, const KamataEngine::Vector3& position);
	void UpDate();
	void Draw();

	// 状態遷移メソッド
	void ChangeState(std::unique_ptr<IPlayerState> newState);

	// 現在の状態に問い合わせ
	bool IsAttack() const { return currentState_ ? currentState_->IsAttack() : false; }

	// 状態クラスから呼び出す移動・衝突・演出ヘルパー
	void InputMove();
	void CheckMapCollision(CollisionMapInfo& info);
	void UpdateOnGround(const CollisionMapInfo& info);
	void UpdateOnWall(const CollisionMapInfo& info);
	void UpdateTurn();
	void SyncAttackTransform();
	void DrawAttackModel() const;

	// 状態クラス用アクセサ
	KamataEngine::WorldTransform& GetWorldTransformMutable() { return worldTransform_; }
	const KamataEngine::WorldTransform& GetWorldTransform() const { return worldTransform_; }
	KamataEngine::Vector3& GetVelocityMutable() { return velocity_; }
	const KamataEngine::Vector3& GetVelocity() const { return velocity_; }
	void SetVelocity(const KamataEngine::Vector3& v) { velocity_ = v; }
	LRDirection GetLRDirection() const { return lrDirection_; }

	void SetMapChipField(MapChipField* mapChipField) { mapChipField_ = mapChipField; }
	KamataEngine::Vector3 GetWorldPosition() const;
	AABB GetAABB();

	void OnCollision(const Enemy* enemy);
	void OnCollision2(const EnemyBullet* enemyBullet_);

	bool IsDead() const { return isDead_; }
	bool IsHit() const { return isHit_; }
	bool IsGoal() const { return isGoal_; }

	void SetPosition(const KamataEngine::Vector3& position) { worldTransform_.translation_ = position; }
	void SetDead() { isDead_ = true; }
	void SetHit() { isHit_ = true; }
	void OnMoveBlockCollision(MoveBlock* block);

private:
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Model* modelAttack_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	UpData* upData = nullptr;

	KamataEngine::Vector3 velocity_ = {};
	static inline const float kAcceleration = 0.1f;
	LRDirection lrDirection_ = LRDirection::kRight;
	static inline const float kAttenuation = 0.05f;
	static inline const float kLimitRunSpeed = 0.3f;

	float turnFirstRotationY_ = 0.0f;
	float turnTimer_ = 0.0f;
	static inline const float kTimeTurn = 0.3f;

	bool onGround_ = true;
	static inline const float kJumpAcceleration = 20.0f;
	static inline const float kGravityAcceleration = 0.98f;
	static inline const float kLimitFallSpeed = 0.5f;

	MapChipField* mapChipField_ = nullptr;
	static inline const float kWidth = 0.8f;
	static inline const float kHeight = 0.8f;
	static inline const float kBlank = 0.04f;
	static inline const float kAttenuationLanding = 0.0f;
	static inline const float kGroundSearchHeight = 0.06f;
	static inline const float kAttenuationWall = 0.2f;

	int jumpCount_ = 0;
	const int maxJumpCount_ = 2;
	bool isWallJumpL_ = false;
	bool isWallJumpR_ = false;

	void CheckMapCollisionUp(CollisionMapInfo& info);
	void CheckMapCollisionDown(CollisionMapInfo& info);
	void CheckMapCollisionRight(CollisionMapInfo& info);
	void CheckMapCollisionLeft(CollisionMapInfo& info);
	KamataEngine::Vector3 CornerPosition(const KamataEngine::Vector3& center, Corner corner);

	bool isDead_ = false;
	bool isHit_ = false;
	bool isGoal_ = false;

	// 現在の行動状態（State Pattern）
	std::unique_ptr<IPlayerState> currentState_;

	KamataEngine::WorldTransform worldTransformAttack_;
	bool isOnGround_ = false;
	int32_t dieCount = 5;

	int bulletHitFrame_ = 0;
	static inline const uint32_t kDieFrame = 20;
	bool isHitByBullet_ = false;

	int32_t hp_ = 3;
	bool isInvincible_ = false;
	int32_t invincibleTimer_ = 0;
	static inline const uint32_t kInvincibleTime = 60;

	bool isKnockBack_ = false;
	int knockBackTimer_ = 0;
	static inline const uint32_t kKnockBackTime = 15;
	KamataEngine::Vector3 knockBackVelocity_ = {};

	KamataEngine::Sprite* hpSprite_ = nullptr;
	uint32_t hpTextureHandle_ = 0;

	uint32_t SEHandle_ = 0;
	uint32_t playSEHandle_ = 0;
	uint32_t dessSEHandle_ = 0;
	uint32_t playDessSEHandle_ = 0;
};