#pragma once

class Player;

/// <summary>
/// プレイヤー行動状態の基底クラス
/// </summary> 
class IPlayerState {
public:
	virtual ~IPlayerState() = default;

	virtual void Enter(Player* player) = 0;
	virtual void Update(Player* player) = 0;
	virtual void Draw(const Player* player) { (void)player; }

	// 攻撃判定が有効な状態かどうか
	virtual bool IsAttack() const { return false; }
};