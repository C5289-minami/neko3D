#pragma once
#include "40_Gameplay/Actors/Base/Attack/AttackStateType.h"
#include "10_Core/StateMachine/State.h"

class AttackStateMachine;

class AttackBaseState : public State
{
 public:
	AttackBaseState(AttackStateMachine& stateMachine, AttackStateType type);

	void Enter() override;
	void Tick(float deltaTime) override;
	void Exit() override;

	private:
	AttackStateMachine& stateMachine_;
	AttackStateType type_;
};