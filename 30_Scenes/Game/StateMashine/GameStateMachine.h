#pragma once
#pragma once
#include "10_Core/StateMachine/StateMachine.h"
#include "30_Scenes/Game/StateMashine/GameStateType.h"

// State
#include "30_Scenes/Game/StateMashine/GameSceneTitleState/GameSceneTitleState.h"
#include "30_Scenes/Game/StateMashine/GameSceneSelectState/GameSceneSelectState.h"
#include "30_Scenes/Game/StateMashine/GameSceneTutorialState/GameSceneTutorialState.h"
#include "30_Scenes/Game/StateMashine/GameSceneBattleState/GameSceneBattleState.h"
#include "30_Scenes/Game/StateMashine/GameSceneClearState/GameSceneClearState.h"
#include "30_Scenes/Game/StateMashine/GameSceneGameOverState/GameSceneGameOverState.h"

class GameScene;

class GameStateMachine : public StateMachine
{
public:
	explicit GameStateMachine(GameScene& gameScene);

	void Initialize();
	void End();

	void ChangeState(GameStateType type);
	void StartBattleWithoutIntro();

	GameStateType GetCurrentType() const { return currentType_; };

private:
	State* FindState(GameStateType type);

	GameScene& gameScene_;

	GameStateType currentType_{ GameStateType::Title };
	bool initialized_{ false };

	GameSceneTitleState titleState_;
	GameSceneSelectState selectState_;
	GameSceneTutorialState tutorialState_;
	GameSceneBattleState battleState_;
	GameSceneClearState clearState_;
	GameSceneGameOverState gameOverState_;
};
