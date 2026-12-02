#include "GameScene.h"
#include "GameClear.h"
#include "GameOver.h"
#include "TitleScene.h"

using namespace KamataEngine;

// =========================================================================
// GameScene 内部フェーズ状態クラス群
// =========================================================================
namespace {

class GameFadeInPhase;
class GamePlayPhase;
class GameDeathPhase;
class GameFadeOutPhase;
class GameClearPhase;

// 1. フェードインフェーズ
class GameFadeInPhase : public IGamePhaseState {
public:
	void Enter(GameScene* scene) override { scene->StartFadeIn(1.0f); }
	void Update(GameScene* scene) override;
};

// 2. ゲームプレイフェーズ
class GamePlayPhase : public IGamePhaseState {
public:
	void Enter(GameScene* scene) override { (void)scene; }
	void Update(GameScene* scene) override;
};

// 3. デス演出フェーズ
class GameDeathPhase : public IGamePhaseState {
public:
	void Enter(GameScene* scene) override { scene->StartDeathParticles(); }
	void Update(GameScene* scene) override;
};

// 4. フェードアウトフェーズ（ゲームオーバーへ）
class GameFadeOutPhase : public IGamePhaseState {
public:
	void Enter(GameScene* scene) override { (void)scene; }
	void Update(GameScene* scene) override;
};

// 5. クリア演出フェーズ
class GameClearPhase : public IGamePhaseState {
public:
	void Enter(GameScene* scene) override { scene->StartFadeOut(1.0f); }
	void Update(GameScene* scene) override;
	bool IsClear() const override { return true; }
};

// --- 各フェーズのUpdate実装 ---

void GameFadeInPhase::Update(GameScene* scene) {
	bool fadeFinished = scene->UpdateFadeAndCheckFinished();
	scene->UpdatePlayPhaseObjects();
	scene->UpdateCameraAndBlocks();

	if (fadeFinished) {
		scene->StartFadeOut(1.0f);
		scene->ChangePhase(std::make_unique<GamePlayPhase>());
	}
}

void GamePlayPhase::Update(GameScene* scene) {
	if (scene->AreAllEnemiesDefeated()) {
		scene->ChangePhase(std::make_unique<GameClearPhase>());
		return;
	}

	if (scene->GetPlayer()->IsDead()) {
		scene->ChangePhase(std::make_unique<GameDeathPhase>());
		return;
	}

	scene->UpdatePlayPhaseObjects();

	if (scene->GetPlayer()->GetWorldPosition().y < -6.0f) {
		scene->GetPlayer()->SetDead();
		scene->ChangePhase(std::make_unique<GameDeathPhase>());
		return;
	}

	scene->UpdateCameraAndBlocks();
	scene->CheckAllCollisions();

	if (Input::GetInstance()->TriggerKey(DIK_C)) {
		scene->SetFinished(true);
		scene->ChangePhase(std::make_unique<GameClearPhase>());
	}
}

void GameDeathPhase::Update(GameScene* scene) {
	if (scene->UpdateDeathParticlesAndCheckFinished()) {
		scene->ChangePhase(std::make_unique<GameFadeOutPhase>());
		return;
	}
	scene->UpdateDeathAndFadeOutObjects();
}

void GameFadeOutPhase::Update(GameScene* scene) {
	if (scene->UpdateFadeAndCheckFinished()) {
		scene->SetFinished(true);
	}
	scene->UpdateDeathAndFadeOutObjects();
	scene->StopBGM();
}

void GameClearPhase::Update(GameScene* scene) {
	if (scene->UpdateFadeAndCheckFinished()) {
		scene->SetFinished(true);
	}
	scene->StopBGM();
}

} // namespace

// =========================================================================
// GameScene 本体実装
// =========================================================================

void GameScene::CreateHitEffect(const Vector3& position) {
	HitEffect* newHitEffect = HitEffect::Create(position);
	hitEffects_.push_back(newHitEffect);
}

GameScene::~GameScene() {
	delete sprite_;
	delete debugCamera_;
	delete model_;
	delete blockModel_;

	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
		for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
			delete worldTransformBlock;
		}
	}
	worldTransformBlocks_.clear();

	delete skydome_;
	delete modelSkydome_;
	delete mapChipField_;

	for (Enemy* enemy : enemies_) {
		delete enemy;
	}

	delete deathParticles_;
	delete deathParticle_model_;

	for (HitEffect* hitEffect : hitEffects_) {
		delete hitEffect;
	}

	delete pauseMenuBackGround_;
	delete pauseMenu_;
	delete pauseMenuRetryButton1_;
	delete pauseMenuRetryButton2_;
	delete pauseMenuTitleButton1_;
	delete pauseMenuTitleButton2_;
	delete pauseMenuBackGame_;
	delete pauseMenuBackGame2_;
	delete chooseTexture_;
}

void GameScene::Initialize() {
	sprite_ = Sprite::Create(textureHandle_, {100, 50});
	model_ = Model::Create();
	worldTransform_.Initialize();

	camera_.Initialize();
	blockModel_ = Model::CreateFromOBJ("block2");
	debugCamera_ = new DebugCamera(WinApp::kWindowWidth, WinApp::kWindowHeight);
	camera_.farZ = 1000.0f;

	skydome_ = new Skydome();
	modelSkydome_ = Model::CreateFromOBJ("skyDome", true);
	skydome_->Initialize(modelSkydome_, &camera_);

	enemy_model_ = Model::CreateFromOBJ("idiotFace");
	enemyBulletModel_ = Model::CreateFromOBJ("enemyBullet");

	mapChipField_ = new MapChipField;
	mapChipField_->LoadMapChipCsv("Resources/blocks.csv");
	GenerateBlocks();

	player_ = new Player();
	modelPlayer_ = Model::CreateFromOBJ("player2", true);
	modelAttack_ = Model::CreateFromOBJ("attack_effect", true);
	deathParticle_model_ = Model::CreateFromOBJ("deathParticle");
	particle_model_ = Model::CreateFromOBJ("particle");

	Vector3 playerPosition = mapChipField_->GetMapChipPositionByIndex(2, 18);
	player_->SetMapChipField(mapChipField_);
	player_->Initialize(modelPlayer_, modelAttack_, &camera_, playerPosition);

	CController_ = new CameraController();
	CController_->Initialize(&camera_);
	CController_->SetTarget(player_);
	CController_->Reset();

	CameraController::Rect cameraArea = {12.0f, 100 - 12.0f, 6.0f, 6.0f};
	CController_->SetMovableArea(cameraArea);

	enemy_model_ = Model::CreateFromOBJ("idiotFace");
	enemyBulletModel_ = Model::CreateFromOBJ("enemyBullet");

	//for (int32_t i = 0; i < 3; ++i) {
	//	Enemy* newEnemy = new Enemy();

	//	Vector3 enemyPosition = mapChipField_->GetMapChipPositionByIndex(50 + i * 6, 18);

	//	// EnemyにMapChipFieldを設定
	//	newEnemy->SetMapChipField(mapChipField_);

	//	// Enemyの初期化
	//	newEnemy->Initialize(enemy_model_, &camera_, enemyPosition);

	//	newEnemy->SetGameScene(this);

	//	enemies_.push_back(newEnemy);
	//}

	fade_ = new Fade();
	fade_->Initialize();

	// 初期フェーズ（フェードイン）を設定
	ChangePhase(std::make_unique<GameFadeInPhase>());

	HitEffect::SetModel(particle_model_);
	HitEffect::SetCamera(&camera_);

	upData = new UpData();

#pragma region ポーズメニュー
	pauseMenuBackgroundHandle_ = TextureManager::Load("Texture/backGround.png");
	pauseMenuRestartButton1Handle_ = TextureManager::Load("Texture/Retry.png");
	pauseMenuRestartButton2Handle_ = TextureManager::Load("Texture/Retry2.png");
	pauseMenuTitleButton1Handle_ = TextureManager::Load("Texture/backTitle.png");
	pauseMenuTitleButton2Handle_ = TextureManager::Load("Texture/backTitle2.png");
	pauseMenuHandle_ = TextureManager::Load("Texture/pause_Menu.png");
	pauseMenuBackGameHandle_ = TextureManager::Load("Texture/backGame.png");
	pauseMenuBackGame2Handle_ = TextureManager::Load("Texture/backGame2.png");
	chooseTextureHandle_ = TextureManager::Load("Texture/choose.png");

	pauseMenuBackGround_ = Sprite::Create(pauseMenuBackgroundHandle_, {0, 0});

	pauseMenuRetryButton1_ = Sprite::Create(pauseMenuRestartButton1Handle_, {420, 250});
	pauseMenuRetryButton1_->SetSize({373, 208});

	pauseMenuRetryButton2_ = Sprite::Create(pauseMenuRestartButton2Handle_, {420, 250});
	pauseMenuRetryButton2_->SetSize({373, 208});

	pauseMenuTitleButton1_ = Sprite::Create(pauseMenuTitleButton1Handle_, {420, 350});
	pauseMenuTitleButton1_->SetSize({373, 208});

	pauseMenuTitleButton2_ = Sprite::Create(pauseMenuTitleButton2Handle_, {420, 350});
	pauseMenuTitleButton2_->SetSize({373, 208});

	pauseMenu_ = Sprite::Create(pauseMenuHandle_, {320, -15});
	pauseMenu_->SetSize({666, 208});

	pauseMenuBackGame_ = Sprite::Create(pauseMenuBackGameHandle_, {420, 450});
	pauseMenuBackGame_->SetSize({373, 208});

	pauseMenuBackGame2_ = Sprite::Create(pauseMenuBackGame2Handle_, {420, 450});
	pauseMenuBackGame2_->SetSize({373, 208});

	chooseTexture_ = Sprite::Create(chooseTextureHandle_, {200, 300});
	chooseTexture_->SetSize({373, 208});
#pragma endregion

#pragma region サウンド
	BGMHandle_ = Audio::GetInstance()->LoadWave("sound/BGM/GameSceneBGM2.mp3");
	voiceHandle_ = Audio::GetInstance()->PlayWave(BGMHandle_, true, 1.0f);
	pariSEHandle_ = Audio::GetInstance()->LoadWave("sound/SE/pariSE.mp3");
#pragma endregion
}

void GameScene::ChangePhase(std::unique_ptr<IGamePhaseState> newPhase) {
	currentPhase_ = std::move(newPhase);
	if (currentPhase_) {
		currentPhase_->Enter(this);
	}
}

std::unique_ptr<IScene> GameScene::NextScene() {
	if (!finished_) {
		return nullptr;
	}

	std::unique_ptr<IScene> next = nullptr;

	if (pauseMenuActive_) {
		if (pauseSelection_ == 0) {
			next = std::make_unique<GameScene>();
		} else if (pauseSelection_ == 1) {
			next = std::make_unique<TitleScene>();
		}
	} else {
		if (player_->IsDead()) {
			next = std::make_unique<GameOver>();
		} else if (IsClear()) {
			next = std::make_unique<GameClear>();
		}
	}

	if (next) {
		next->Initialize();
	}
	return next;
}

Vector3 GameScene::GetWorldPosition() const {
	Vector3 worldPos;
	worldPos.x = worldTransform_.matWorld_.m[3][0];
	worldPos.y = worldTransform_.matWorld_.m[3][1];
	worldPos.z = worldTransform_.matWorld_.m[3][2];
	return worldPos;
}

AABB GameScene::GetAABB() {
	Vector3 worldPos = GetWorldPosition();
	AABB aabb;
	aabb.min = {worldPos.x - kWidth / 2.0f, worldPos.y - kHeight / 2.0f, worldPos.z - kWidth / 2.0f};
	aabb.max = {worldPos.x + kWidth / 2.0f, worldPos.y + kHeight / 2.0f, worldPos.z + kWidth / 2.0f};
	return aabb;
}

void GameScene::GenerateBlocks() {

	uint32_t numBlockVirtical = mapChipField_->GetNumBlockVirtical();
	uint32_t numBlockHorizontal = mapChipField_->GetNumBlockHorizontal();

	worldTransformBlocks_.resize(numBlockVirtical);
	blockTypes_.resize(numBlockVirtical);
	trap2Visibility_.resize(numBlockVirtical);

	for (uint32_t y = 0; y < numBlockVirtical; ++y) {

		worldTransformBlocks_[y].resize(numBlockHorizontal);
		blockTypes_[y].resize(numBlockHorizontal, MapChipType::kBlank);
		trap2Visibility_[y].resize(numBlockHorizontal, false);
	}

	for (uint32_t y = 0; y < numBlockVirtical; ++y) {

		for (uint32_t x = 0; x < numBlockHorizontal; ++x) {

			MapChipType type = mapChipField_->GetMapChipTypeByIndex(x, y);

			if (type == MapChipType::kBlank) {
				continue;
			}

			// 移動ブロック
			if (type == MapChipType::kMove) {

				MoveBlock* block = new MoveBlock();

				block->Initialize(blockModel_, &camera_, mapChipField_->GetMapChipPositionByIndex(x, y));

				moveBlocks_.push_back(block);

				continue;
			}

			Vector3 blockPosition = mapChipField_->GetMapChipPositionByIndex(x, y);

			// kTrap2の足場
			if (type == MapChipType::kTrap2) {

				// 左隣もkTrap2なら、敵の生成はしない
				bool isStart = (x == 0 || mapChipField_->GetMapChipTypeByIndex(x - 1, y) != MapChipType::kTrap2);

				if (isStart) {

					// 足場の右端を調べる
					uint32_t endX = x;

					while (endX + 1 < numBlockHorizontal && mapChipField_->GetMapChipTypeByIndex(endX + 1, y) == MapChipType::kTrap2) {

						endX++;
					}

					// 足場の長さ
					uint32_t blockCount = endX - x + 1;

					// 4マス以上なら2体、それ未満なら1体
					int enemyCount = (blockCount >= 4) ? 2 : 1;

					float minX = mapChipField_->GetMapChipPositionByIndex(x, y).x - MapChipField::kBlockWidth / 2.0f;

					float maxX = mapChipField_->GetMapChipPositionByIndex(endX, y).x + MapChipField::kBlockWidth / 2.0f;

					for (int i = 0; i < enemyCount; ++i) {

						// 敵の初期位置
						float spawnX = minX + (maxX - minX) * (i + 1) / (enemyCount + 1);

						Vector3 enemyPosition = blockPosition;
						enemyPosition.x = spawnX;

						Enemy* newEnemy = new Enemy();

						newEnemy->SetMapChipField(mapChipField_);

						newEnemy->Initialize(enemy_model_, &camera_, enemyPosition);

						// 移動範囲を設定
						newEnemy->SetPatrolRange(minX, maxX);

						newEnemy->SetGameScene(this);

						enemies_.push_back(newEnemy);
					}
				}
			}

			// ブロック生成
			WorldTransform* worldTransform = new WorldTransform();

			worldTransform->Initialize();

			worldTransform->translation_ = blockPosition;

			worldTransformBlocks_[y][x] = worldTransform;

			blockTypes_[y][x] = type;
		}
	}
}

void GameScene::Update() {
	// =========================
	// ポーズ処理
	// =========================
	if (Input::GetInstance()->TriggerKey(DIK_ESCAPE)) {
		pauseMenuActive_ = !pauseMenuActive_;
	}

	if (pauseMenuActive_) {
		if (Input::GetInstance()->TriggerKey(DIK_UP)) {
			pauseSelection_ = (pauseSelection_ + 2) % 3;
		}
		if (Input::GetInstance()->TriggerKey(DIK_DOWN)) {
			pauseSelection_ = (pauseSelection_ + 1) % 3;
		}
		if (Input::GetInstance()->TriggerKey(DIK_RETURN)) {
			switch (pauseSelection_) {
			case 0: // リトライ
				finished_ = true;
				StopBGM();
				break;
			case 1: // タイトル
				finished_ = true;
				player_->SetDead();
				StopBGM();
				break;
			case 2: // 続行
				pauseMenuActive_ = false;
				break;
			}
		}
		return;
	}

	hitEffects_.remove_if([](HitEffect* hitEffect) {
		if (hitEffect->IsDead()) {
			delete hitEffect;
			return true;
		}
		return false;
	});

	enemies_.remove_if([](Enemy* enemy) {
		if (enemy->IsDead()) {
			delete enemy;
			return true;
		}
		return false;
	});

	// 現在のフェーズ状態クラスに更新処理を委譲
	if (currentPhase_) {
		currentPhase_->Update(this);
	}
}

void GameScene::StartFadeIn(float duration) { fade_->Start(Fade::Status::FadeIn, duration); }

void GameScene::StartFadeOut(float duration) { fade_->Start(Fade::Status::FadeOut, duration); }

bool GameScene::UpdateFadeAndCheckFinished() {
	fade_->Update();
	return fade_->IsFinished();
}

void GameScene::StopBGM() { Audio::GetInstance()->StopWave(voiceHandle_); }

void GameScene::StartDeathParticles() {
	const Vector3& deathParticlesPosition = player_->GetWorldPosition();
	deathParticles_ = new DeathParticles;
	deathParticles_->Initialize(deathParticle_model_, &camera_, deathParticlesPosition);
}

bool GameScene::UpdateDeathParticlesAndCheckFinished() {
	if (deathParticles_) {
		deathParticles_->Update();
		return deathParticles_->IsFinished();
	}
	return false;
}

void GameScene::UpdatePlayPhaseObjects() {
	skydome_->Update();
	CController_->Updata();
	player_->UpDate();

	for (MoveBlock* block : moveBlocks_) {
		block->Update();
	}
	for (Enemy* enemy : enemies_) {
		enemy->UpDate();
	}
	for (EnemyBullet* bullet : enemyBullets_) {
		bullet->UpDate();
	}
	enemyBullets_.remove_if([](EnemyBullet* bullet) {
		if (!bullet->IsDead()) {
			return false;
		}
		delete bullet;
		return true;
	});
	for (HitEffect* hitEffect : hitEffects_) {
		hitEffect->Update();
	}
}

void GameScene::UpdateDeathAndFadeOutObjects() {
	skydome_->Update();
	CController_->Updata();
	for (Enemy* enemy : enemies_) {
		enemy->UpDate();
	}
	for (EnemyBullet* bullet : enemyBullets_) {
		bullet->UpDate();
	}
	for (HitEffect* hitEffect : hitEffects_) {
		hitEffect->Update();
	}
}

void GameScene::UpdateCameraAndBlocks() {
#ifdef _DEBUG
	if (Input::GetInstance()->TriggerKey(DIK_RETURN)) {
		isDebugCameraActive_ = !isDebugCameraActive_;
	}
#endif

	if (isDebugCameraActive_) {
		debugCamera_->Update();
		camera_.matView = debugCamera_->GetCamera().matView;
		camera_.matProjection = debugCamera_->GetCamera().matProjection;
		camera_.TransferMatrix();
	} else {
		camera_.UpdateMatrix();
	}

	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
		for (WorldTransform*& worldTransformBlock : worldTransformBlockLine) {
			if (!worldTransformBlock) {
				continue;
			}
			upData->WorldTransformUpData(*worldTransformBlock);
		}
	}
}

void GameScene::CreateEnemyBullet(const Vector3& position, const Vector3& speed) {
	EnemyBullet* newBullet = new EnemyBullet();
	newBullet->Initialize(enemyBulletModel_, &camera_, const_cast<Vector3&>(position));
	newBullet->SetSpeed(speed);
	newBullet->SetGameScene(this);
	enemyBullets_.push_back(newBullet);
}

void GameScene::Draw() {
	DirectXCommon* dxCommon = DirectXCommon::GetInstance();

	Model::PreDraw(dxCommon->GetCommandList());

	if (!player_->IsDead()) {
		player_->Draw();
	}

	skydome_->Draw();

	for (uint32_t y = 0; y < worldTransformBlocks_.size(); ++y) {
		for (uint32_t x = 0; x < worldTransformBlocks_[y].size(); ++x) {
			WorldTransform* worldTransform = worldTransformBlocks_[y][x];
			if (!worldTransform) {
				continue;
			}

			MapChipType type = blockTypes_[y][x];

			switch (type) {
			case MapChipType::kBlock:
			case MapChipType::kTrap2: 
				blockModel_->Draw(*worldTransform, camera_);
				break;
			}
		}
	}

	for (MoveBlock* block : moveBlocks_) {
		block->Draw();
	}

	for (Enemy* enemy : enemies_) {
		enemy->Draw();
	}

	for (EnemyBullet* bullet : enemyBullets_) {
		if (!bullet->IsDead()) {
			bullet->Draw();
		}
	}

	if (player_->IsDead()) {
		if (deathParticles_) {
			deathParticles_->Draw();
		}
	}

	for (HitEffect* hitEffect : hitEffects_) {
		hitEffect->Draw();
	}

	Model::PostDraw();

	Sprite::PreDraw(dxCommon->GetCommandList());

	if (pauseMenuActive_) {
		pauseMenuBackGround_->Draw();
		pauseMenu_->Draw();

		switch (pauseSelection_) {
		case 0:
			pauseMenuRetryButton2_->Draw();
			pauseMenuTitleButton1_->Draw();
			pauseMenuBackGame_->Draw();
			chooseTexture_->Draw();
			break;
		case 1:
			pauseMenuRetryButton1_->Draw();
			pauseMenuTitleButton2_->Draw();
			pauseMenuBackGame_->Draw();
			chooseTexture_->Draw();
			break;
		case 2:
			pauseMenuRetryButton1_->Draw();
			pauseMenuTitleButton1_->Draw();
			pauseMenuBackGame2_->Draw();
			chooseTexture_->Draw();
			break;
		}
	}

	Sprite::PostDraw();

	fade_->Draw();
}

void GameScene::CheckAllCollisions() {
	AABB aabb1 = player_->GetAABB(), aabb2, aabb3;

	for (MoveBlock* block : moveBlocks_) {
		AABB blockAABB = block->GetAABB();
		if (IsCollision(aabb1, blockAABB)) {
			player_->OnMoveBlockCollision(block);
			aabb1 = player_->GetAABB();
		}
	}

	{
		aabb1 = player_->GetAABB();

		for (uint32_t y = 0; y < blockTypes_.size(); ++y) {
			for (uint32_t x = 0; x < blockTypes_[y].size(); ++x) {
				if (blockTypes_[y][x] != MapChipType::kTrap2)
					continue;

				WorldTransform* wt = worldTransformBlocks_[y][x];
				if (!wt)
					continue;

				aabb3.min = {wt->translation_.x - MapChipField::kBlockWidth / 2.0f, wt->translation_.y - MapChipField::kBlockHeight / 2.0f, wt->translation_.z - MapChipField::kBlockWidth / 2.0f};
				aabb3.max = {wt->translation_.x + MapChipField::kBlockWidth / 2.0f, wt->translation_.y + MapChipField::kBlockHeight / 2.0f, wt->translation_.z + MapChipField::kBlockWidth / 2.0f};

				if (IsCollision(aabb1, aabb3)) {
					trap2Visibility_[y][x] = true;
				}
			}
		}
	}

#pragma region 自キャラと敵キャラの当たり判定
	{
		for (Enemy* enemy : enemies_) {
			if (enemy->IsCollisionDisabled())
				continue;

			aabb2 = enemy->GetAABB();

			if (IsCollision(aabb1, aabb2)) {
				player_->OnCollision(enemy);
				enemy->OnCollision(player_);
				enemy->SetStop(true);
			}
		}

		for (EnemyBullet* bullet : enemyBullets_) {
			if (!bullet || bullet->IsDead()) {
				continue;
			}
			aabb3 = bullet->GetAABB();

			if (IsCollision(aabb1, aabb3)) {
				Vector3 curV = bullet->GetVelocity();
				if (!player_->IsDead() && Input::GetInstance()->PushKey(DIK_SPACE)) {
					bullet->SetVelocity({-curV.x, -curV.y, -curV.z});
					bullet->SetReflected(true);
					IsBounce();
					playpariSEHandle_ = Audio::GetInstance()->PlayWave(pariSEHandle_, false, 10.0f);
				} else {
					player_->OnCollision2(bullet);
					bullet->SetDead();
				}
				break;
			}
		}

		for (EnemyBullet* bullet : enemyBullets_) {
			if (!bullet || bullet->IsDead()) {
				continue;
			}
			if (!bullet->IsReflected()) {
				continue;
			}

			AABB bulletAABB = bullet->GetAABB();

			for (Enemy* enemy : enemies_) {
				if (enemy->IsDead()) {
					continue;
				}

				AABB enemyAABB = enemy->GetAABB();

				if (IsCollision(bulletAABB, enemyAABB)) {
					enemy->OnCollision2(bullet);
					bullet->SetDead();
					break;
				}
			}
		}
	}
#pragma endregion
}