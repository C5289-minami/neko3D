#pragma once
#pragma once
#include "30_Scenes/Base/Scene.h"
#include "SSPlayer/SS6Player.h"
#include "10_Core/Animation/SSAnimation.h"

class TestScene final : public Scene
{
public:
    explicit TestScene(GameContext* context) : Scene(context) {}
    void Init() override;
    void Update(float deltaTime) override;
    void Render() const override;

private:
    int flipTestMode = 0;
};

