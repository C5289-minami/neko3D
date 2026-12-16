#pragma once
#include "40_Gameplay/Actors/Boss/State/Base/BossBaseState.h"
#include "10_Core/Motion/Motion.h"
#include "10_Core/Math/Vector3.h"

class BossDieState : public BossBaseState
{
public:
    BossDieState(BossStateMachine& stateMachine, Boss& boss);

    void Enter() override;
    void Tick(float deltaTime) override;
    void Exit() override;
private:
    Motion dieMotion_;
    Vec3 startPosition_;
    float startAlpha_{};
};
