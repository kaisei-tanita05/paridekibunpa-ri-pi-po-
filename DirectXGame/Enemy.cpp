#define NOMINMAX
#include "Enemy.h"
#include "GameScene.h"
#include "MapChipField.h"
#include "Math.h"
#include "UpData.h"
#include <algorithm>
#include <cassert>
#include <numbers>

using namespace KamataEngine;

namespace {

// 歩行状態クラス
class EnemyWalkState : public IEnemyState {
public:
	void Enter(Enemy* enemy) override { (void)enemy; }
	void Update(Enemy* enemy) override { enemy->UpdateWalk(); }
};

// やられ状態クラス
class EnemyDefeatedState : public IEnemyState {
public:
	void Enter(Enemy* enemy) override {
		counter_ = 0.0f;
		(void)enemy;
	}
	void Update(Enemy* enemy) override {
		counter_ += 1.0f / 60.0f;
		enemy->UpdateDefeated(counter_ / kDefeatedTime);

		if (counter_ >= kDefeatedTime) {
			enemy->OnDefeatedFinished();
		}
	}
	bool IsDefeated() const override { return true; }

private:
	float counter_ = 0.0f;
	static inline const float kDefeatedTime = 0.6f;
};

} // namespace

void Enemy::Initialize(Model* model, Camera* camera, const Vector3& position) {
	assert(model);

	model_ = model;
	camera_ = camera;
	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.rotation_.y = std::numbers::pi_v<float> * 0.5f;

	velocity_ = {-kWalkSpeed, 0, 0};
	walkTimer = 0.0f;
	isDead_ = false;

	upData = new UpData();
	enemyDessSEHandle_ = Audio::GetInstance()->LoadWave("sound/SE/enemyDessSE.mp3");

	ChangeState(std::make_unique<EnemyWalkState>());
}

void Enemy::ChangeState(std::unique_ptr<IEnemyState> newState) {
	currentState_ = std::move(newState);
	if (currentState_) {
		currentState_->Enter(this);
	}
}

void Enemy::UpDate() {
	if (currentState_) {
		currentState_->Update(this);
	}
}

void Enemy::UpdateWalk() {
	if (!isStop_) {
		worldTransform_.translation_ += velocity_;
	}

	walkTimer += 1.0f / 60.0f;

	float param = std::sin(std::numbers::pi_v<float> * 2.0f * walkTimer / kWalkMotionTime);
	float degree = kWalkMotionAngleStart + kWalkMotionAngleEnd * (param + 1.0f) / 2.0f;
	worldTransform_.rotation_.x = degree * (std::numbers::pi_v<float> / 180.0f);

	// 弾発射タイマー更新
	shootTimer_ += 1.0f / 60.0f;
	if (shootTimer_ >= kShootInterval) {
		shootTimer_ = 0.0f;
		if (gameScene_) {
			Vector3 bulletPos = GetWorldPosition();
			Vector3 bulletSpeed = {-0.2f, 0.0f, 0.0f};
			gameScene_->CreateEnemyBullet(bulletPos, bulletSpeed);
		}
	}

	upData->WorldTransformUpData(worldTransform_);
}

void Enemy::UpdateDefeated(float t) {
	worldTransform_.rotation_.y += 0.9f;
	worldTransform_.rotation_.x = EaseOut(ToRadians(kDefeatedMotionAngleStart), ToRadians(kDefeatedMotionAngleEnd), t);
	upData->WorldTransformUpData(worldTransform_);
}

void Enemy::OnDefeatedFinished() {
	isDead_ = true;
	playEnemyDessSEHandle_ = Audio::GetInstance()->PlayWave(enemyDessSEHandle_, false, 10.0f);
}

void Enemy::Draw() { model_->Draw(worldTransform_, *camera_); }

AABB Enemy::GetAABB() {
	Vector3 worldPos = GetWorldPosition();
	AABB aabb;
	aabb.min = {worldPos.x - kWidth / 2.0f, worldPos.y - kHeight / 2.0f, worldPos.z - kWidth / 2.0f};
	aabb.max = {worldPos.x + kWidth / 2.0f, worldPos.y + kHeight / 2.0f, worldPos.z + kWidth / 2.0f};
	return aabb;
}

Vector3 Enemy::GetWorldPosition() {
	Vector3 worldPos;
	worldPos.x = worldTransform_.matWorld_.m[3][0];
	worldPos.y = worldTransform_.matWorld_.m[3][1];
	worldPos.z = worldTransform_.matWorld_.m[3][2];
	return worldPos;
}

void Enemy::OnCollision(const Player* player) {
	if (currentState_ && currentState_->IsDefeated()) {
		return;
	}

	if (player->IsAttack()) {
		if (gameScene_) {
			Vector3 pos = player->GetWorldPosition();
			ChangeState(std::make_unique<EnemyDefeatedState>());

			Vector3 effectPos;
			effectPos.x = (GetWorldPosition() + pos).x / 2.0f;
			effectPos.y = (GetWorldPosition() + pos).y / 2.0f;
			effectPos.z = (GetWorldPosition() + pos).z / 2.0f;
			gameScene_->CreateHitEffect(effectPos);
		}
		isCollisionDisabled_ = true;
	}
}

void Enemy::OnCollision2(const EnemyBullet* bullet) {
	if (currentState_ && currentState_->IsDefeated()) {
		return;
	}
	ChangeState(std::make_unique<EnemyDefeatedState>());
	isCollisionDisabled_ = true;
	(void)bullet;
}