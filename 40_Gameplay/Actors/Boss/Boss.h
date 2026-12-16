#pragma once
#pragma once

#include "10_Core/Animation/ModelAnimation.h"
#include "40_Gameplay/Actors/Boss/State/Base/BossStateMachine.h"
#include "40_Gameplay/Actors/Base/DrawableObject.h"
#include "40_Gameplay/Actors/Base/Attack/IAttackSkill.h"
#include "10_Core/Math/Vector3.h"
#include "40_Gameplay/Actors/Base/ObjectTransform.h"
#include "40_Gameplay/Actors/Boss/BossAnimType.h"
#include "40_Gameplay/Actors/Base/ActorBase.h"
#include "40_Gameplay/Collision/Collision.h"
#include "10_Core/Consts.h"
#include <memory>
#include <vector>
#include "40_Gameplay/Actors/Boss/BossAttackType.h"
#include "40_Gameplay/Actors/Boss/AI/BossAI.h"
#include "10_Core/Camera/CameraShake/CameraShakeType.h"
#include "10_Core/Motion/Motion.h"

enum class BossPhase
{
	Phase1,
	Phase2
};

class BossClapSkill;
class BossSlamSkill;
class BossTailWhipSkill;
class Player;


class Boss : public ActorBase
{
public:
	static constexpr int MaxHealth = Const::BOSS_MAX_HEALTH;

	Boss();
	~Boss() override;

	void Init() override;
	void Reset()override;
	void Update(float deltaTime)override;
	bool TurnToTarget(const Vec3& targetPosition, float deltaTime);
 void SetAIActive(bool active) { activeAI = active; }
	void Draw() const override;
	
	void SetPlayer(Player& player) { ai_.SetPlayer(player); }
	void ClearActiveSkill() { activeSkill_ = nullptr; }

	void SetMoveDirection(const Vec3& moveDirection, float speed);
	void StopMove();
	IAttackSkill* GetActiveSkill() const { return activeSkill_; }
	ObjectTransform GetTransform() const { return { model_.GetScale(), model_.GetPosition(), model_.GetRotation() }; }
	void SetTransform(const ObjectTransform& transform)
	{
		model_.SetScale(transform.scale);
		model_.SetPosition(transform.position);
		model_.SetRotation(transform.rotation);
	}
	BossStateType GetCurrentState() const { return stateMachine_.GetCurrentType(); }
	ModelObject& GetModelObject() { return model_; }
	const int GetModelHandle() const;
	const ModelObject& GetModelObject() const { return model_; }
	void SetAnimation(
		BossAnimType::Type type,
		bool loop,
		bool playAfterBlend = true,
		float blendSeconds = 0.15f,
		Motion::Easing blendEasing = Motion::Easing::Linear
	);
	float GetAnimTotalTime(BossAnimType::Type type) const;

	bool UpdateHandAttack(float deltaTime, const Vec3& playerPosition, const Vec3& stagePosition);
	void UpdateClapTargetPosition(const Vec3& playerPosition);
	// 毎フレーム Boss::Update 後に呼ぶ。着弾中の初回命中だけ true。
	bool UpdateSlamAttack(const Vec3& playerPosition, const Vec3& stageCenter);
	bool IsSlamHitActive() const;
	// ダウン中の球、または攻撃中のスキル判定とプレイヤーの攻撃球が重なるか調べる。
	bool IsHitByAttackSphere(const Collision::Sphere& sphere, const Collision::Capsule& tailWhipCapsule,
		const Collision::Sphere& downHurtSphere) const;
	int GetHealth() const { return health_; }
    float GetHealthProgress() const { return maxHealth_ > 0 ? static_cast<float>(health_) / maxHealth_ : 0.0f; }
	BossPhase GetPhase() const { return phase_; }
	void TakeDamage(int damage);

	void SetDownGauge(float value) { downGauge_ = (std::max)(0.0f, (std::min)(maxDownGauge_, value)); }
    float GetDownGaugeProgress() const { return maxDownGauge_ > 0.0f ? downGauge_ / maxDownGauge_ : 0.0f; }
    void ResetDownGauge() { downGauge_ = maxDownGauge_; }
	void UpdateDown(float deltaTime);
	// HPを減らさず、怯み用のダウンゲージだけを減らす。
	void ApplyDownGaugeDamage(float damage);

	// camera
	void CameraShakeRequest(
		CameraShakeType type,
		float duration = 0.25f,
		float strength = 20.0f,
		float frequency = 20.0f
	);

	CameraShakeType GetCameraShakeRequest() const;
	float GetCameraShakeDuration() const { return cameraShakeDuration_; }
	float GetCameraShakeStrength() const { return cameraShakeStrength_; }
	float GetCameraShakeFrequency() const { return cameraShakeFrequency_; }

	void ResetCameraShakeRequest();

	void DrawClapAttackDebug() const;
	void DrawSlamAttackDebug() const;
	bool IsAIActive() const
	{
#ifndef NDEBUG
		return activeAI && debugAIEnabled_;
#else
		return activeAI;
#endif
	}

#ifndef NDEBUG
	bool& GetDebugAIEnabled() { return debugAIEnabled_; }
	void ResetForDebug();
#endif

	AnimationHandle GetAnimationHandle(BossAnimType::Type type) const;
	ModelAnimation& GetAnimation() { return animation_; }
	void UpdateAnimation(float deltaTime);

	// Turn
	void StartRotation();
	void StopRotation();
	bool IsRotation() const { return isRotationEnabled_; };

	bool IsDead() const { return health_ <= 0; }
	bool IsDowned() const { return downGauge_ <= 0.0f; }

	// Skill
	bool UseSkill(BossAttackType type);
	bool IsTailWhipActive() const;
	bool IsTailWhipHitActive() const;
	Collision::Capsule GetTailWhipHitCapsule(const Vec3& stageCenter, float stageRadius, float attackHeight) const;
private:
	bool IsSlamSkillActive() const;

	ModelObject model_{};
	Vec3 velocity_{};
	IAttackSkill* activeSkill_{ nullptr };
	BossStateMachine stateMachine_;


	BossPhase phase_{ BossPhase::Phase1 };

	int health_{ MaxHealth };
	int maxHealth_{ MaxHealth };
	float hitScaleTimeRemaining_{};// ダメージを受けたときのスケール変化の残り時間
	float downGauge_{ 0.0f };
	static constexpr float maxDownGauge_ = Const::BOSS_DOWN_GAUGE_MAX;
    bool damageTakenThisFrame_{};

	CameraShakeType cameraShakeRequest_{ CameraShakeType::None };
	float cameraShakeDuration_{ 0.25f };
	float cameraShakeStrength_{ 20.0f };
	float cameraShakeFrequency_{ 20.0f };

	// アニメーション関連
	ModelAnimation animation_;

	BossAnimType::Type currentAnimType_{ BossAnimType::Idle };
	bool currentAnimLoop_{ true };
	AnimationHandle idleAnimHandle_{};
	AnimationHandle tailWhipAnimHandle_{};
	AnimationHandle flinchAnimHandle_{};
	AnimationHandle downAnimHandle_{};
	AnimationHandle atkHitAnimHnadle_{};
	AnimationHandle dieAnimHandle_{};
	AnimationHandle ClapAnimHandle_{};

	// Skill
	std::unique_ptr<BossClapSkill> clapSkill_;
	std::unique_ptr<BossSlamSkill> slamSkill_;
	std::unique_ptr<BossTailWhipSkill> tailWhipSkill_;

	BossAI ai_; // AI
	bool activeAI{ false };
#ifndef NDEBUG
	bool debugAIEnabled_{ true };
#endif
	// Turn
	    bool isRotationEnabled_ = true;

};
