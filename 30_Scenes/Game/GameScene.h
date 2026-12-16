// =============================
// Scenes/Game/GameScene.h
// =============================
#pragma once
#include "30_Scenes/Base/Scene.h"
#include "30_Scenes/Game/StateMashine/GameStateMachine.h"
#include "40_Gameplay/Collision/ModelCollision.h"
#include "10_Core/Math/Vector3.h"
#include "40_Gameplay/Actors/Base/ObjectTransform.h"
#include <optional>

// shader effects
#include "Shader/Renderer/Model/ModelToonRenderer.h"
#include "Shader/Setting/ShaderEffectController.h"

// camera
#include "10_Core/Camera/Base/Camera.h"
#include "10_Core/Camera/Director/CameraDirector.h"
#include "10_Core/PresentationCamera.h"
#include "10_Core/Motion/Motion.h"
#include <string>

// Tutorial
#include "15_System/Tutorial/TutorialChecklist.h"
#include "15_System/Tutorial/TutorialType.h"

class GameScene final : public Scene
{
public:
	explicit GameScene(GameContext* context);
	void Init() override;
  void Update(float deltaTime) override;
    void UpdateDuringFade(float deltaTime) override;
    void End() override;
	void Render() const override;
	void DrawImGui() override;
    void UpdatePresentationView(float realDeltaTime) override;
    void DrawPresentationControls() override;
    bool CapturesPresentationInput() const override { return presentationCamera_.CapturesInput(); }
    bool ResetPresentationDemo();
	void DrawPlayerShadow()const;
	void ResetForTitle();
	void SaveBattleCheckpoint();
	bool RestoreBattleCheckpoint();
	void SkipTutorial();

	GameStateType GetCurrentGameState() const { return stateMachine_.GetCurrentType(); }
	bool UpdateStateCamera(float deltaTime, const std::string& requestedShot);
	Camera::FreeCamera& GetFreeCamera() { return camera_; }
	Camera::TargetCamera& GetTargetCamera() { return playerTargetCamera_; }
    Camera::TargetCamera& GetBossDieCamera() { return bossDieCamera_; }
    Camera::TargetCamera& GetBossDownCamera() { return bossDownCamera_; }
	Camera::CameraDirector& GetCameraDirector() { return cameraDirector_; }

    // チュートリアルの球体設定
    struct TutorialCollisionSettings
    {
        // Player
        Vec3 playerOffset{ 0.0f, 20.0f, 0.0f };
        float playerRadius = 20.0f;

        // Stage
        Vec3 stageOffset{ 0.0f, 0.0f, 0.0f };
        float stageRadius = 1200.0f;

        // カメラ追従を開始する球体
        float climbRadius = 2500.0f;

        // デバッグ描画
        bool drawSpheres = true;
    };

	// チュートリアル

    TutorialCollisionSettings& GetTutorialCollisionSettings()
    {
        return tutorialCollisionSettings_;
    }
    const TutorialCollisionSettings& GetTutorialCollisionSettings() const
    {
        return tutorialCollisionSettings_;
    }
    TutorialChecklist& GetTutorialChecklist()
    {
        return tutorialChecklist_;
    }
    TutorialTaskManager& GetTutorialTaskManager()
    {
        return taskManager_;
	}

    // 影
	void SetDrawPlayerShadow(bool draw) { drawPlayerShadow_ = draw; }
    void SetBattleEventActive(bool active) { battleEventActive_ = active; }
    bool IsBattleEventActive() const { return battleEventActive_; }
    void StartBattleEventBarsIn()
    {
        battleLetterboxMotion_.Start(0.0f, 1.0f, 0.5f, Motion::Easing::EaseOut);
    }
    void StartBattleEventBarsOut()
    {
        battleLetterboxMotion_.Start(1.0f, 0.0f, 0.5f, Motion::Easing::EaseIn);
    }


private:

    ModelCollision tutorialCollision_;
    ModelToonRenderer modelToonRenderer_{};
    ShaderEffectController shaderEffects_{};
    void DrawScene(bool toonEnabled) const;
    void RenderDepth() const;

    std::string transformInitialStatus_;

	// カメラ
	Camera::FreeCamera camera_;
    Camera::TargetCamera bossDieCamera_;
    Camera::TargetCamera bossDownCamera_;
	Camera::TargetCamera playerTargetCamera_;
	Camera::CameraDirector cameraDirector_{ camera_ }; // カメラの遷移と演出を管理する
	std::string activeCameraShot_{};
    PresentationCamera presentationCamera_;

	GameStateMachine stateMachine_;
	float tutorialSkipHoldTime_{ 0.0f };
	bool tutorialSkipKeyWasDown_{ false };

	struct BattleCheckpoint
	{
		ObjectTransform playerTransform;
		ObjectTransform bossTransform;
		Vec3 bossPosition;
		Vec3 bossRotation;
		Camera::CameraPose cameraPose;
		Camera::TargetCamera targetCamera;
	};
	std::optional<BattleCheckpoint> battleCheckpoint_;

	TutorialCollisionSettings tutorialCollisionSettings_{}; // チュートリアルの球体設定
    void DrawTutorialCollisionSpheres() const;
	TutorialChecklist tutorialChecklist_; // チュートリアルのチェックリストUI
	TutorialTaskManager taskManager_; // チュートリアルの進捗管理

	// Playerの影を描画する
	bool drawPlayerShadow_{ false };
    bool battleEventActive_{ false };
    Motion battleLetterboxMotion_{};

};
