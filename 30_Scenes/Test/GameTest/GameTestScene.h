
#pragma once

#include "30_Scenes/Base/Scene.h"
#include "Shader/Renderer/Model/ModelToonRenderer.h"
#include "Shader/Setting/ShaderEffectController.h"
#include "10_Core/Camera/Base/Camera.h"
#include "40_Gameplay/Collision/Collision.h"
#include "10_Core/Camera/Director/CameraDirector.h"
#include "10_Core/PresentationCamera.h"

class Boss;
class Player;

class GameTestScene final : public Scene
{
public:
    explicit GameTestScene(GameContext* context) : Scene(context) {}

    void Init() override;
    void Update(float deltaTime) override;
    void Render() const override;
    void DrawImGui() override;
    void UpdatePresentationView(float realDeltaTime) override;
    void DrawPresentationControls() override;
    bool CapturesPresentationInput() const override { return presentationCamera_.CapturesInput(); }
    void End() override;

	void UpdateTailWhipGimmick();

private:
    // Camera
    Camera::TargetCamera playerCamera_;
	Camera::TargetCamera bossDownCamera_;
    Camera::CameraDirector cameraDirector_{ playerCamera_ };
    PresentationCamera presentationCamera_;

    // Shader
    ModelToonRenderer modelToonRenderer_{};
    ShaderEffectController shaderEffects_{};

    // 尻尾攻撃のデバッグ描画と本判定で共有するカプセル。
    Collision::Capsule tailWhipHitCapsule_{};

    // Debug
    bool rightMouseWasDown_{};
    float attackSphereDebugRemaining_{};
    bool debugActorsPaused_{};
    bool showBossBodyCapsule_{ true };
#ifdef _DEBUG
    bool enableDebugDash_{};
#endif
    // 前フレームの接触状態。触れ始めた瞬間だけ復帰させる。
    bool wasTouchingBossBody_{};

    // Rendering
    void DrawScene(bool toonEnabled) const;
    void RenderDepth() const;
    void DrawAttackSphereDebug() const;

	bool wasTailWhipActive_{ false }; // 前フレームで尻尾攻撃が有効だったかどうか

   void UpdateCameraShake(Boss& boss, Player& player);
};
