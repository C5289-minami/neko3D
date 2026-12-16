#pragma once
#include "40_Gameplay/Actors/Boss/State/Base/BossBaseState.h"
#include "10_Core/Motion/Motion.h"

class BossWalkState : public BossBaseState
{
public:
    BossWalkState(BossStateMachine& stateMachine, Boss& boss);

    void Enter() override;
    void Tick(float deltaTime) override;
    void Exit() override;
private:    
	Motion walkMotion_;
};
