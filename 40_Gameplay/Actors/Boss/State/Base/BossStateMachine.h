#pragma once
#include "10_Core/StateMachine/StateMachine.h"
#include "40_Gameplay/Actors/Boss/State/Base/BossStateType.h"

#include "40_Gameplay/Actors/Boss/State/Idle/BossIdleState.h"
#include "40_Gameplay/Actors/Boss/State/Walk/BossWalkState.h"
#include "40_Gameplay/Actors/Boss/State/Attack/BossAttackState.h"
#include "40_Gameplay/Actors/Boss/State/flinch/BossFlinchState.h"
#include "40_Gameplay/Actors/Boss/State/Down/BossDownState.h"
#include "40_Gameplay/Actors/Boss/State/Die/BossDieState.h"

class Boss;

class BossStateMachine : public StateMachine
{
public:
    explicit BossStateMachine(Boss& boss);

    void Initialize();
    void ChangeState(BossStateType type);
    BossStateType GetCurrentType() const { return currentType_; }

private:
    State* FindState(BossStateType type);

    Boss& boss_;
    BossStateType currentType_{ BossStateType::None };
    BossIdleState idleState_;
    BossWalkState moveState_;
	BossAttackState attackState_;
	BossFlinchState flinchState_;
 BossDownState downState_;
	BossDieState dieState_;
};
