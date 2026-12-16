#pragma once
#include "10_Core/StateMachine/StateMachine.h"
#include "40_Gameplay/Actors/Player/State/Base/PlayerStateType.h"
#include "40_Gameplay/Actors/Player/PlayerActionEvent.h"
#include <functional>

// State
#include "40_Gameplay/Actors/Player/State/Idle/PlayerIdleState.h"
#include "40_Gameplay/Actors/Player/State/Walk/PlayerWalkState.h"
#include "40_Gameplay/Actors/Player/State/Grooming/PlayerGroomingState.h"
#include "40_Gameplay/Actors/Player/State/Jump/PlayerJumpState.h"
#include "40_Gameplay/Actors/Player/State/DoubleJump/PlayerDoubleJumpState.h"
#include "40_Gameplay/Actors/Player/State/Attack/PlayerAttackState.h"
#include "40_Gameplay/Actors/Player/State/UltimateAttack/PlayerUltimateAttackState.h"
#include "40_Gameplay/Actors/Player/State/Damaging/PlayerDamagingState.h"
#include "40_Gameplay/Actors/Player/State/Die/PlayerDieState.h"
#include "40_Gameplay/Actors/Player/State/Climbing/PlayerClimbingState.h"
#include "40_Gameplay/Actors/Player/State/WallJump/PlayerWallJump.h"


class Player;

class PlayerStateMachine : public StateMachine
{
public:
	explicit PlayerStateMachine(Player& player);

	void Initialize();

	void ChangeState(PlayerStateType type);
	void Draw() const;
	bool IsAttackBallActive() const;
	const Collision::Sphere& GetAttackBallSphere() const;
	bool TryRegisterAttackBallHit();
	float GetAvoidTime() const;

	PlayerStateType GetCurrentType() const { return currentType_; };


	// 通知先を登録
	void SetEventCallback(
		std::function<void(PlayerActionEvent)> callback);
	// イベントを通知
	void NotifyEvent(PlayerActionEvent event);
private:
	State* FindState(PlayerStateType type);

	Player& player_;
	
	PlayerStateType currentType_{ PlayerStateType::Idle };
	bool initialized_{ false };

	std::function<void(PlayerActionEvent)> eventCallback_;

	PlayerIdleState idleState_;
	PlayerWalkState walkState_;
	PlayerGroomingState groomingState_;
	PlayerJumpState jumpState_;
	PlayerDoubleJumpState doubleJumpState_;
	PlayerAttackState attackState_;
	PlayerUltimateAttackState ultimateAttackState_;
	PlayerDamagingState damagingState_;
	PlayerDieState dieState_;
	PlayerClimbingState climbingState_;
	PlayerWallJump wallJumpState_;
	// 他をここに追加
};
