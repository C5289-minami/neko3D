#pragma once
#include "30_Scenes/Base/Scene.h"
#include "40_Gameplay/Debug/Grid.h"
#include "Shader/Renderer/Model/ModelToonRenderer.h"
#include "Shader/Setting/ShaderEffectController.h"

#include "10_Core/Camera/Base/Camera.h"
#include "10_Core/Camera/Director/CameraDirector.h"

#include <string>

class RoomTestScene final: public Scene
{
public:
	explicit RoomTestScene(class GameContext* context) : Scene(context) {}
	void Init() override;
	void Update(float deltaTime) override;
	void Render() const override;
	void DrawImGui() override;


private:
	// モデルのトゥーン描画を管理する
	ModelToonRenderer modelToonRenderer_{};
	// 共通のスクリーン空間アウトライン描画
	ShaderEffectController shaderEffects_{};
	void DrawScene(bool toonEnabled) const;
	void RenderDepth() const;


	Camera::FreeCamera camera_;
	Camera::TargetCamera targetCamera_;
	Camera::CameraDirector cameraDirector_{ camera_ }; // カメラの遷移と演出を管理する
	char savedCameraName_[128]{ "Camera" };
	std::string cameraStatus_;

};

