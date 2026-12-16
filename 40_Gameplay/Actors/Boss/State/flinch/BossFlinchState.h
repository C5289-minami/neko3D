#pragma once
#include "40_Gameplay/Actors/Boss/State/Base/BossBaseState.h"

class BossFlinchState : public BossBaseState
{
public:
    BossFlinchState(BossStateMachine& stateMachine, Boss& boss);

    void Enter() override;
    void Tick(float deltaTime) override;
    void Exit() override;
};
