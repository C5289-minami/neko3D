#pragma once
#include "30_Scenes/Base/Scene.h"
#include "40_Gameplay/Actors/Player/Character/CharSettings.h"
#include "10_Core/Camera/Base/Camera.h"
#include "Shader/Renderer/Model/ModelToonRenderer.h"
#include "Shader/Setting/ShaderEffectController.h"

#include "40_Gameplay/Actors/Base/DrawableObject.h"
#include "40_Gameplay/Debug/Grid.h"
#include "40_Gameplay/Actors/Player/Player.h"

// =============================
// キャラの作成、アニメーションの確認、
// モーションのテストなどを行うシーン
// サンドバックやBossで確認も
// =============================

class StatusTest final :  public Scene
{
public:
	explicit StatusTest(class GameContext* context)
		: Scene(context)
	{
	}
	void Init() override;
	void Update(float deltaTime) override;
    void Render() const override;
	void DrawImGui() override;
private:
	CharSettingsManager charSettings_;

	Camera::TargetCamera camera_;
	Camera::FreeCamera freeCamera_;
	Camera::Camera* activeCamera_{ nullptr };
		
	// モデルのトゥーン描画を管理する
	ModelToonRenderer modelToonRenderer_{};
	// 共通のスクリーン空間アウトライン描画
	ShaderEffectController shaderEffects_{};
	void DrawScene(bool toonEnabled) const;
	void RenderDepth() const;

	ModelObject testModel_{};
};

