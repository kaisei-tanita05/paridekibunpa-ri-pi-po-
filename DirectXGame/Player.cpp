#define NOMINMAX
#include "Player.h"
#include "MoveBlock.h"

using namespace KamataEngine;

// =========================================================================
// 派生状態クラス群（通常・攻撃予備・攻撃突進・攻撃余韻）
// =========================================================================
namespace {

class PlayerAttackAnticipationState;
class PlayerAttackDashState;
class PlayerAttackRecoveryState;

// 1. 通常状態
class PlayerRootState : public IPlayerState {
public:
	void Enter(Player* player) override { (void)player; }
	void Update(Player* player) override;
};

// 2. 攻撃予備動作状態
class PlayerAttackAnticipationState : public IPlayerState {
public:
	void Enter(Player* player) override {
		counter_ = 0;
		player->SetVelocity({});
	}
	void Update(Player* player) override;

private:
	uint32_t counter_ = 0;
	static inline const uint32_t kAnticipationTime = 8;
};

// 3. 攻撃突進状態
class PlayerAttackDashState : public IPlayerState {
public:
	void Enter(Player* player) override {
		counter_ = 0;
		(void)player;
	}
	void Update(Player* player) override;
	void Draw(const Player* player) override { player->DrawAttackModel(); }
	bool IsAttack() const override { return true; }

private:
	uint32_t counter_ = 0;
	static inline const uint32_t kActionTime = 5;
};

// 4. 攻撃余韻状態
class PlayerAttackRecoveryState : public IPlayerState {
public:
	void Enter(Player* player) override {
		counter_ = 0;
		(void)player;
	}
	void Update(Player* player) override;
	void Draw(const Player* player) override { player->DrawAttackModel(); }

private:
	uint32_t counter_ = 0;
	static inline const uint32_t kRecoveryTime = 12;
};

// --- 各状態のUpdate実装 ---

void PlayerRootState::Update(Player* player) {
	player->InputMove();

	Player::CollisionMapInfo collisionMapInfo = {};
	collisionMapInfo.move = player->GetVelocity();
	collisionMapInfo.landing = false;
	collisionMapInfo.hitWall = false;

	player->CheckMapCollision(collisionMapInfo);
	player->GetWorldTransformMutable().translation_ += collisionMapInfo.move;

	if (collisionMapInfo.ceiling) {
		player->GetVelocityMutable().y = 0;
	}

	player->UpdateOnWall(collisionMapInfo);
	player->UpdateOnGround(collisionMapInfo);
	player->UpdateTurn();

	// 攻撃キーが押されたら「攻撃予備状態」へ遷移
	if (Input::GetInstance()->TriggerKey(DIK_E)) {
		player->ChangeState(std::make_unique<PlayerAttackAnticipationState>());
	}
}

void PlayerAttackAnticipationState::Update(Player* player) {
	counter_++;
	float t = static_cast<float>(counter_) / kAnticipationTime;
	auto& wt = player->GetWorldTransformMutable();
	wt.scale_.z = EaseOut(1.0f, 0.3f, t);
	wt.scale_.y = EaseOut(1.0f, 1.6f, t);

	Player::CollisionMapInfo collisionMapInfo = {};
	collisionMapInfo.move = {};
	player->CheckMapCollision(collisionMapInfo);
	wt.translation_ += collisionMapInfo.move;

	player->UpdateTurn();
	player->SyncAttackTransform();

	// 予備動作終了で「突進状態」へ遷移
	if (counter_ >= kAnticipationTime) {
		player->ChangeState(std::make_unique<PlayerAttackDashState>());
	}
}

void PlayerAttackDashState::Update(Player* player) {
	counter_++;
	const Vector3 attackVelocity = {0.8f, 0.0f, 0.0f};
	Vector3 velocity = (player->GetLRDirection() == Player::LRDirection::kRight) ? attackVelocity : Vector3{-attackVelocity.x, 0.0f, 0.0f};

	float t = static_cast<float>(counter_) / kActionTime;
	auto& wt = player->GetWorldTransformMutable();
	wt.scale_.z = EaseOut(0.3f, 1.3f, t);
	wt.scale_.y = EaseIn(1.6f, 0.7f, t);

	Player::CollisionMapInfo collisionMapInfo = {};
	collisionMapInfo.move = velocity;
	player->CheckMapCollision(collisionMapInfo);
	wt.translation_ += collisionMapInfo.move;

	player->UpdateTurn();
	player->SyncAttackTransform();

	// 突進終了で「余韻状態」へ遷移
	if (counter_ >= kActionTime) {
		player->ChangeState(std::make_unique<PlayerAttackRecoveryState>());
	}
}

void PlayerAttackRecoveryState::Update(Player* player) {
	counter_++;
	float t = static_cast<float>(counter_) / kRecoveryTime;
	auto& wt = player->GetWorldTransformMutable();
	wt.scale_.z = EaseInOut(1.3f, 1.0f, t);
	wt.scale_.y = EaseInOut(0.7f, 1.0f, t);

	Player::CollisionMapInfo collisionMapInfo = {};
	collisionMapInfo.move = {};
	player->CheckMapCollision(collisionMapInfo);
	wt.translation_ += collisionMapInfo.move;

	player->UpdateTurn();
	player->SyncAttackTransform();

	// 余韻終了で「通常状態」へ戻る
	if (counter_ >= kRecoveryTime) {
		player->ChangeState(std::make_unique<PlayerRootState>());
	}
}

} // namespace

// =========================================================================
// Player 本体実装
// =========================================================================

void Player::Initialize(Model* model, Model* modelAttack, Camera* camera, const Vector3& position) {
	assert(model);

	model_ = model;
	modelAttack_ = modelAttack;
	camera_ = camera;

	worldTransformAttack_.Initialize();
	worldTransformAttack_.translation_ = position;
	worldTransformAttack_.rotation_.y = std::numbers::pi_v<float> / 2.0f;

	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.rotation_.y = std::numbers::pi_v<float> / 2.0f;

	SEHandle_ = Audio::GetInstance()->LoadWave("sound/SE/jumpSE.mp3");
	dessSEHandle_ = Audio::GetInstance()->LoadWave("sound/SE/playerDessSE.mp3");

	upData = new UpData();

	ChangeState(std::make_unique<PlayerRootState>());
}

void Player::ChangeState(std::unique_ptr<IPlayerState> newState) {
	currentState_ = std::move(newState);
	if (currentState_) {
		currentState_->Enter(this);
	}
}

void Player::UpDate() {
	if (currentState_) {
		currentState_->Update(this);
	}

	upData->WorldTransformUpData(worldTransform_);
	upData->WorldTransformUpData(worldTransformAttack_);

	// --- enemyBullet 接触時間管理 ---
	if (isHitByBullet_) {
		bulletHitFrame_++;
		if (bulletHitFrame_ >= kDieFrame) {
			isDead_ = true;
		}
	} else {
		bulletHitFrame_ = 0;
	}
	isHitByBullet_ = false;

	// ---------- 無敵時間更新 ----------
	if (isInvincible_) {
		invincibleTimer_--;
		if (invincibleTimer_ <= 0) {
			isInvincible_ = false;
		}
	}

	// ---------- ノックバック更新 ----------
	if (isKnockBack_) {
		worldTransform_.translation_ += knockBackVelocity_;
		knockBackTimer_--;
		if (knockBackTimer_ <= 0) {
			isKnockBack_ = false;
			knockBackVelocity_ = {};
		}
	}
}

void Player::UpdateTurn() {
	if (turnTimer_ > 0.0f) {
		turnTimer_ = std::max(turnTimer_ - (1.0f / 60.0f), 0.0f);
		float destinationRotationYTable[] = {std::numbers::pi_v<float> / 2.0f, std::numbers::pi_v<float> * 3.0f / 2.0f};
		float destinationRotationY = destinationRotationYTable[static_cast<uint32_t>(lrDirection_)];
		worldTransform_.rotation_.y = EaseInOut(destinationRotationY, turnFirstRotationY_, turnTimer_ / kTimeTurn);
	}
}

void Player::SyncAttackTransform() {
	worldTransformAttack_.translation_ = worldTransform_.translation_;
	worldTransformAttack_.rotation_ = worldTransform_.rotation_;
}

void Player::DrawAttackModel() const { modelAttack_->Draw(worldTransformAttack_, *camera_); }

void Player::InputMove() {
	if (isKnockBack_) {
		return;
	}

	// --- 横移動処理 ---
	if (onGround_) {
		if (Input::GetInstance()->PushKey(DIK_D) || Input::GetInstance()->PushKey(DIK_A)) {
			Vector3 acceleration = {};
			if (Input::GetInstance()->PushKey(DIK_D)) {
				if (velocity_.x < 0.0f)
					velocity_.x *= (1.0f - kAttenuation);
				acceleration.x += kAcceleration / 60.0f;
				if (lrDirection_ != LRDirection::kRight) {
					lrDirection_ = LRDirection::kRight;
					turnFirstRotationY_ = worldTransform_.rotation_.y;
					turnTimer_ = kTimeTurn;
				}
			} else if (Input::GetInstance()->PushKey(DIK_A)) {
				if (velocity_.x > 0.0f)
					velocity_.x *= (1.0f - kAttenuation);
				acceleration.x -= kAcceleration / 60.0f;
				if (lrDirection_ != LRDirection::kLeft) {
					lrDirection_ = LRDirection::kLeft;
					turnFirstRotationY_ = worldTransform_.rotation_.y;
					turnTimer_ = kTimeTurn;
				}
			}
			velocity_ = Add(velocity_, acceleration);
			velocity_.x = std::clamp(velocity_.x, -kLimitRunSpeed, kLimitRunSpeed);
		} else {
			velocity_.x *= (1.0f - kAcceleration);
		}

		if (std::abs(velocity_.x) <= 0.0001f)
			velocity_.x = 0.0f;
	}

	// --- ジャンプ処理 ---
	if (Input::GetInstance()->TriggerKey(DIK_W)) {
		if (jumpCount_ < maxJumpCount_) {
			velocity_.y = 0.35f;
			onGround_ = false;
			jumpCount_++;
			playSEHandle_ = Audio::GetInstance()->PlayWave(SEHandle_, false, 10.0f);
		}
	}

	// --- 壁ジャンプ（右壁） ---
	if (isWallJumpR_ && Input::GetInstance()->TriggerKey(DIK_W)) {
		jumpCount_ = 1;
		velocity_.y = 0.35f;
		velocity_.x = -0.1f;
		onGround_ = false;
		isWallJumpR_ = false;
	}

	// --- 壁ジャンプ（左壁） ---
	if (isWallJumpL_ && Input::GetInstance()->TriggerKey(DIK_W)) {
		jumpCount_ = 1;
		velocity_.y = 0.35f;
		velocity_.x = 0.1f;
		onGround_ = false;
		isWallJumpL_ = false;
	}

	// --- 重力処理 ---
	if (!onGround_) {
		velocity_ = Add(Vector3(0, -kGravityAcceleration / 60.0f, 0), velocity_);
		velocity_.y = std::max(velocity_.y, -kLimitFallSpeed);
	}

	// --- 地上での減衰処理 ---
	if (onGround_) {
		velocity_.x *= (1.0f - kAttenuationLanding);
	}
}

void Player::CheckMapCollision(CollisionMapInfo& info) {
	CheckMapCollisionUp(info);
	CheckMapCollisionDown(info);
	CheckMapCollisionRight(info);
	CheckMapCollisionLeft(info);
}

void Player::CheckMapCollisionUp(CollisionMapInfo& info) {
	if (info.move.y <= 0) {
		return;
	}
	std::array<Vector3, kNumCorner> positionsNew;
	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;
	bool hit = false;

	MapChipField::IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex + 1);
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	if (mapChipType == MapChipType::kTrap2 && mapChipTypeNext != MapChipType::kTrap2) {
		hit = true;
	}

	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex + 1);
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	if (mapChipType == MapChipType::kTrap2 && mapChipTypeNext != MapChipType::kTrap2) {
		hit = true;
	}

	if (hit) {
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(0, +kHeight / 2.0f, 0));
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(0, +kHeight / 2.0f, 0));
		if (indexSetNow.yIndex != indexSet.yIndex) {
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.y = std::max(0.0f, rect.bottom - worldTransform_.translation_.y - (kHeight / 2.0f + kBlank));
			info.ceiling = true;
		}
	}
}

void Player::CheckMapCollisionDown(CollisionMapInfo& info) {
	if (info.move.y >= 0) {
		return;
	}

	std::array<Vector3, kNumCorner> positionsNew;
	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;
	bool hit = false;

	MapChipField::IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex - 1);
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	if (mapChipType == MapChipType::kTrap2 && mapChipTypeNext != MapChipType::kTrap2) {
		hit = true;
	}

	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex - 1);
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	if (mapChipType == MapChipType::kTrap2 && mapChipTypeNext != MapChipType::kTrap2) {
		hit = true;
	}

	if (hit) {
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(0, -kHeight / 2.0f, 0));
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(0, -kHeight / 2.0f, 0));
		if (indexSetNow.yIndex != indexSet.yIndex) {
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.y = std::min(0.0f, rect.top - worldTransform_.translation_.y + (kHeight / 2.0f + kBlank));
			info.landing = true;
		}
	}
}

void Player::UpdateOnGround(const CollisionMapInfo& info) {
	if (onGround_) {
		if (velocity_.y > 0.0f) {
			onGround_ = false;
		} else {
			std::array<Vector3, kNumCorner> positionsNew;
			for (uint32_t i = 0; i < positionsNew.size(); ++i) {
				positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
			}
			MapChipType mapChipType;
			bool hit = false;

			MapChipField::IndexSet indexSet;
			indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom] + Vector3(0.0f, -kGroundSearchHeight, 0.0f));
			mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
			if (mapChipType == MapChipType::kBlock || mapChipType == MapChipType::kTrap2) {
				hit = true;
			}

			indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom] + Vector3(0.0f, -kGroundSearchHeight, 0.0f));
			mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
			if (mapChipType == MapChipType::kBlock || mapChipType == MapChipType::kTrap2) {
				hit = true;
			}

			if (!hit) {
				onGround_ = false;
			}
		}
	} else {
		if (info.landing) {
			onGround_ = true;
			velocity_.x *= (1.0f - kAttenuationLanding);
			velocity_.y = 0.0f;
			jumpCount_ = 0;
		} else {
			onGround_ = false;
		}
	}
}

void Player::UpdateOnWall(const CollisionMapInfo& info) {
	if (info.hitWall) {
		velocity_.x *= (1.0f - kAttenuationWall);
	}
}

void Player::CheckMapCollisionRight(CollisionMapInfo& info) {
	if (info.move.x <= 0) {
		return;
	}

	std::array<Vector3, kNumCorner> positionsNew;
	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;
	bool hit = false;

	MapChipField::IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex - 1, indexSet.yIndex);
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	if (mapChipType == MapChipType::kTrap2 && mapChipTypeNext != MapChipType::kTrap2) {
		hit = true;
	}

	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex - 1, indexSet.yIndex);
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	if (mapChipType == MapChipType::kTrap2 && mapChipTypeNext != MapChipType::kTrap2) {
		hit = true;
	}

	if (hit) {
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(+kWidth / 2.0f, 0, 0));
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(+kWidth / 2.0f, 0, 0));
		if (indexSetNow.xIndex != indexSet.xIndex) {
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.x = std::max(0.0f, rect.left - worldTransform_.translation_.x - (kWidth / 2.0f + kBlank));
			info.hitWall = true;
		}
		isWallJumpR_ = true;
	} else {
		isWallJumpR_ = false;
	}
}

void Player::CheckMapCollisionLeft(CollisionMapInfo& info) {
	if (info.move.x >= 0) {
		return;
	}

	std::array<Vector3, kNumCorner> positionsNew;
	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;
	bool hit = false;

	MapChipField::IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex + 1, indexSet.yIndex);
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	if (mapChipType == MapChipType::kTrap2 && mapChipTypeNext != MapChipType::kTrap2) {
		hit = true;
	}

	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex + 1, indexSet.yIndex);
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	if (mapChipType == MapChipType::kTrap2 && mapChipTypeNext != MapChipType::kTrap2) {
		hit = true;
	}

	if (hit) {
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(-kWidth / 2.0f, 0, 0));
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(-kWidth / 2.0f, 0, 0));
		if (indexSetNow.xIndex != indexSet.xIndex) {
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.x = std::max(0.0f, rect.right - worldTransform_.translation_.x - (kWidth / 2.0f + kBlank));
			info.hitWall = true;
		}
		isWallJumpL_ = true;
	} else {
		isWallJumpL_ = false;
	}
}

Vector3 Player::CornerPosition(const Vector3& center, Corner corner) {
	Vector3 offsetTable[] = {
	    {+kWidth / 2.0f, -kHeight / 2.0f, 0},
        {-kWidth / 2.0f, -kHeight / 2.0f, 0},
        {+kWidth / 2.0f, +kHeight / 2.0f, 0},
        {-kWidth / 2.0f, +kHeight / 2.0f, 0}
    };
	return center + offsetTable[static_cast<uint32_t>(corner)];
}

void Player::OnMoveBlockCollision(MoveBlock* block) {
	AABB player = GetAABB();
	AABB move = block->GetAABB();

	float left = player.max.x - move.min.x;
	float right = move.max.x - player.min.x;
	float top = move.max.y - player.min.y;
	float bottom = player.max.y - move.min.y;

	float minOverlap = left;
	int dir = 0;

	if (right < minOverlap) {
		minOverlap = right;
		dir = 1;
	}
	if (top < minOverlap) {
		minOverlap = top;
		dir = 2;
	}
	if (bottom < minOverlap) {
		minOverlap = bottom;
		dir = 3;
	}

	switch (dir) {
	case 0:
		worldTransform_.translation_.x = move.min.x - kWidth / 2.0f;
		velocity_.x = 0;
		break;
	case 1:
		worldTransform_.translation_.x = move.max.x + kWidth / 2.0f;
		velocity_.x = 0;
		break;
	case 2:
		worldTransform_.translation_.y = move.max.y + kHeight / 2.0f;
		velocity_.y = 0;
		onGround_ = true;
		worldTransform_.translation_.x += block->GetMove().x;
		break;
	case 3:
		worldTransform_.translation_.y = move.min.y - kHeight / 2.0f;
		velocity_.y = 0;
		break;
	}
}

void Player::Draw() {
	model_->Draw(worldTransform_, *camera_);
	if (currentState_) {
		currentState_->Draw(this);
	}
}

Vector3 Player::GetWorldPosition() const {
	Vector3 worldPos;
	worldPos.x = worldTransform_.matWorld_.m[3][0];
	worldPos.y = worldTransform_.matWorld_.m[3][1];
	worldPos.z = worldTransform_.matWorld_.m[3][2];
	return worldPos;
}

AABB Player::GetAABB() {
	Vector3 worldPos = GetWorldPosition();
	AABB aabb;
	aabb.min = {worldPos.x - kWidth / 2.0f, worldPos.y - kHeight / 2.0f, worldPos.z - kWidth / 2.0f};
	aabb.max = {worldPos.x + kWidth / 2.0f, worldPos.y + kHeight / 2.0f, worldPos.z + kWidth / 2.0f};
	return aabb;
}

void Player::OnCollision(const Enemy* enemy) {
	if (IsAttack()) {
		return;
	}
	(void)enemy;
	isDead_ = true;
}

void Player::OnCollision2(const EnemyBullet* enemyBullet_) {
	if (IsAttack()) {
		return;
	}
	if (isInvincible_) {
		return;
	}

	hp_--;

	isKnockBack_ = true;
	knockBackTimer_ = kKnockBackTime;

	const float knockPowerX = 0.2f;
	const float knockPowerY = 0.25f;

	if (lrDirection_ == LRDirection::kRight) {
		knockBackVelocity_ = {-knockPowerX, knockPowerY, 0.0f};
	} else {
		knockBackVelocity_ = {knockPowerX, knockPowerY, 0.0f};
	}

	isInvincible_ = true;
	invincibleTimer_ = kInvincibleTime;

	if (hp_ <= 0) {
		isDead_ = true;
		playDessSEHandle_ = Audio::GetInstance()->PlayWave(dessSEHandle_, false, 10.0f);
	}

	(void)enemyBullet_;
	isHitByBullet_ = true;
}