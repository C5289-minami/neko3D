#pragma once
#include "40_Gameplay/Actors/Player/State/Base/PlayerBaseState.h"

class PlayerJumpState : public PlayerBaseState
{
public:
    PlayerJumpState(PlayerStateMachine& stateMachine, Player& player);
    void Enter() override;
    void Tick(float deltaTime) override;
    void Exit() override;
};
