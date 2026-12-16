#include "PlayerIdleState.h"
#include "DxPlus/DxPlus.h"
#include "40_Gameplay/Actors/Player/Player.h"
#include "40_Gameplay/Actors/Player/PlayerInput.h"
#include "10_Core/Consts.h"

PlayerIdleState::PlayerIdleState(PlayerStateMachine& stateMachine, Player& player)
	: PlayerBaseState(stateMachine, player)
{

}

void PlayerIdleState::Enter()
{
	player_.StopMove();
 	player_.SetAnimation(PlayerAnimType::Idle, true);

	DxPlus::Debug::SetFormatString(L"PlayerIdleState::Enter");
}

void PlayerIdleState::Tick(float deltaTime)
{
 	player_.UpdateAnimation(deltaTime);

	const PlayerInput& move = player_.GetInput();
    // ゲージ100で右クリックすると必殺技
    if (move.ultimatePressed && player_.CanUseUltimate())
    {
        stateMachine_.ChangeState(PlayerStateType::UltimateAttack);
        return;
    }
    // 左クリックで通常攻撃
    if (move.attackPressed)
    {
        stateMachine_.ChangeState(PlayerStateType::Attack);
        return;
    }
    if (move.jumpPressed && player_.TryJump())
    {
        return;
    }
	if (move.groomingPressed)
	{
		stateMachine_.ChangeState(PlayerStateType::Grooming);
		return;
	}
	if(move.isMoving)
	{
		stateMachine_.ChangeState(PlayerStateType::Walk);
		return;
	}


	DxPlus::Debug::SetFormatString(L"state:idle");
}

void PlayerIdleState::Exit()
{
	DxPlus::Debug::SetFormatString(L"PlayerIdleState::Exit");
}
