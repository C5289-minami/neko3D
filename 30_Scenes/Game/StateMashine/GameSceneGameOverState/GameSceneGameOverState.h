#pragma once
#include "30_Scenes/Game/StateMashine/GameBaseState.h"

class GameSceneGameOverState : public GameBaseState
{
public:
	GameSceneGameOverState(GameStateMachine& gameStateMachine, GameScene& gameScene);

	void Enter() override;
	void Tick(float deltaTime) override;
	void Exit() override;
private:
	int selectedIndex_{ 0 };
	bool handPrepared_{ false };
	bool handAnimationStarted_{ false };
};
