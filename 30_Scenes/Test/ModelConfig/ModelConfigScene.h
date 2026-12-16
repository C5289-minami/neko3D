#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "10_Core/Camera/Base/Camera.h"
#include "40_Gameplay/Actors/Base/DrawableObject.h"
#include "30_Scenes/Base/Scene.h"

#include <string>
#include "Shader/Renderer/Model/ModelToonRenderer.h"
#include "Shader/Setting/ShaderEffectController.h"

class ActorBase;

class ModelConfigScene final : public Scene
{
public:
    explicit ModelConfigScene(GameContext* context) : Scene(context) {}
    void Init() override;
    void Update(float deltaTime) override;
    void Render() const override;
    void DrawImGui() override;

private:
	Camera::FreeCamera camera_; // カメラ
	ModelObject* selected_{};   // 選択中のオブジェクト
    ActorBase* selectedActor_{};
	std::string status_;        // ImGuiのステータス表示用

    // モデルのトゥーン描画を管理する
    ModelToonRenderer modelToonRenderer_{};
    // 共通のスクリーン空間アウトライン描画
    ShaderEffectController shaderEffects_{};
    void DrawScene(bool toonEnabled) const;
    void RenderDepth() const;
};
