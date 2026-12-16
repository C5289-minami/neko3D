#pragma once
#include "40_Gameplay/Actors/Boss/State/Base/BossBaseState.h"
#include "10_Core/Motion/Motion.h"

class BossIdleState : public BossBaseState
{
public:
    BossIdleState(BossStateMachine& stateMachine, Boss& boss);

    void Enter() override;
    void Tick(float deltaTime) override;
    void Exit() override;
private:
};
