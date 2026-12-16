// =============================
// Scenes/Result/ResultScene.h
// =============================
#pragma once
#include "30_Scenes/Base/Scene.h"

class ResultScene final : public Scene
{
public:
    explicit ResultScene(class GameContext* context) : Scene(context) {}
    void Init() override;
    void Update(float deltaTime) override;
    void Render() const override;

private:
    int fontHandle{ -1 };
};
