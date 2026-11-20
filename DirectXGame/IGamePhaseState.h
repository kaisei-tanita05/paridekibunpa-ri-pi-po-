#pragma once

class GameScene;

class IGamePhaseState {
public:
	virtual ~IGamePhaseState() = default;
	virtual void Enter(GameScene* scene) = 0;
	virtual void Update(GameScene* scene) = 0;
	virtual bool IsClear() const { return false; }
};