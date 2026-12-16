// =============================
// Scenes/Title/TitleScene.h
// =============================
#pragma once
#include "30_Scenes/Base/Scene.h"
#include "10_Core/GameContext.h"

class TitleScene final : public Scene
{
public:
    explicit TitleScene(GameContext* context) : Scene(context) {}
    void Init() override;
    void Update(float deltaTime) override;
    void Render() const override;

#ifndef NDEBUG
	void DrawImGui() override;
#endif 
private:
};
