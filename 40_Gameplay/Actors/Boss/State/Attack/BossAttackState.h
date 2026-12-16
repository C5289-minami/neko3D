#pragma once
#pragma once

#include "40_Gameplay/Actors/Boss/State/Base/BossBaseState.h"
#include "40_Gameplay/Actors/Base/Attack/AttackStateMachine.h"

class BossAttackState : public BossBaseState
{
public:
	BossAttackState(BossStateMachine& stateMachine, Boss& boss);

	void Enter() override;
	void Tick(float deltaTime) override;
	void Exit() override;
private:
	AttackStateMachine attackStateMachine_;
};
