#pragma once

#include <string>

#include "40_Gameplay/Actors/Boss/Boss.h"
#include "30_Scenes/Base/Scene.h"
#include "10_Core/GameContext.h"
#include "40_Gameplay/Actors/Base/DrawableObject.h"
#include "10_Core/Math/Vector3.h"
#include "40_Gameplay/Actors/Stage/Stage.h"
#include "40_Gameplay/Actors/Player/Player.h"
#include "Shader/Renderer/Model/ModelToonRenderer.h"
#include "Shader/Setting/ShaderEffectController.h"
#include "10_Core/Camera/Base/Camera.h"

class ShaderTest final : public Scene
{
public:
    explicit ShaderTest(class GameContext* context)
        : Scene(context)
    {
    }

    void Init() override;
    void Update(float deltaTime) override;
    void Render() const override;
	void DrawImGui() override;

private:
  
    // Debug
    Camera::FreeCamera camera_{};
    bool debugActorsPaused_{};
    std::string transformInitialStatus_;


    // モデルのトゥーン描画を管理する
    ModelToonRenderer modelToonRenderer_{};
    // 共通のスクリーン空間アウトライン描画
    ShaderEffectController shaderEffects_{};
    void DrawScene(bool toonEnabled) const;
    void RenderDepth() const;

};
