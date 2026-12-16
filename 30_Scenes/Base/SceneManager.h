// =============================
// Scenes/Base/SceneManager.h
// =============================
#pragma once
#include "30_Scenes/Base/Scene.h"
#include "10_Core/PresentationClock.h"
#include "10_Core/GameContext.h"
#include "AboutDebug/DebugUI.h"
#include "10_Core/Consts.h"
#include "./SSPlayer/SS6Player.h"

#include "30_Scenes/Title/TitleScene.h"
#include "30_Scenes/Game/GameScene.h"
#include "30_Scenes/Result/ResultScene.h"
#ifndef NDEBUG
#include "30_Scenes/Test/Shader/ShaderTestScene.h"
#include "30_Scenes/Test/SpriteStudio/DebugScene.h"
#include "30_Scenes/Test/RoomTest/RoomTestScene.h"
#include "30_Scenes/Test/Status/StatusTestScene.h"
#include "30_Scenes/Test/ModelConfig/ModelConfigScene.h"
#include "30_Scenes/Test/GameTest/GameTestScene.h"
#include "30_Scenes/CatViewerScene.h"
#endif

enum class SceneID { 
    Title,
    Game,
    Result,
#ifndef NDEBUG
    ShaderTest,
    SsFlipTest,
	NekoMotionTest,
    StatusTest,
    ModelConfig,
    GameTest,
    CatViewer,
#endif
};

class SceneManager
{
public:
    static SceneManager& GetInstance()
    {
        static SceneManager instance;
        return instance;
    }

    void Init();
    void Shutdown();
    void Run();
    void SetScene(Scene* newScene);
    Scene* GetScene(SceneID id);
	Scene* GetCurrentScene() { return scene; }
    SceneID GetCurrentSceneID() const {
        if (scene == &titleScene) return SceneID::Title;
        if (scene == &gameScene) return SceneID::Game;
        if (scene == &resultScene) return SceneID::Result;
#ifndef NDEBUG
        if (scene == &shaderTestScene) return SceneID::ShaderTest;
        if (scene == &ssFlipTestScene) return SceneID::SsFlipTest;
		if (scene == &roomTestScene) return SceneID::NekoMotionTest;
		if (scene == &statusTestScene) return SceneID::StatusTest;
        if (scene == &modelConfigScene) return SceneID::ModelConfig;
	    if (scene == &gameTestScene) return SceneID::GameTest;
        if (scene == &catViewerScene) return SceneID::CatViewer;
#endif
        return SceneID::Title; // デフォルトはタイトルシーン
	}

    // ImGui commands are applied before the next simulation update.
    bool IsPresentationMode() const { return runConfig.presentationMode; }
    void RequestPresentationScene(SceneID id) { pendingScene = GetScene(id); }
    void AdvancePresentation(int direction);
    void RequestBattleTestCat(int index);
    int GetPresentationBattleCat() const { return presentationBattleCat; }
    void DrawPresentationControls();
    void RequestPresentationReset() { pendingReset = true; }
    bool SuppressPresentationInput() const;
    bool IsPresentationPaused() const { return runConfig.presentationMode && presentationClock.IsPaused(); }
    PresentationClock& GetPresentationClock() { return presentationClock; }

    GameContext& GetGameState() { return gameContext; }

    // コピー禁止
    SceneManager(const SceneManager&) = delete;
    SceneManager& operator=(const SceneManager&) = delete;

    struct RunConfig
    {
        bool presentationMode = true;
        bool windowed = true;           // Releaseでも切替可
        bool enableDebugUI = true;      // Debug専用にしたいなら main で false にする
        int fpsCap = Const::FPS_CAP;
    };
    void SetRunConfig(const RunConfig& cfg) { runConfig = cfg; }

private:
    SceneManager() = default;
    ~SceneManager() = default;

    GameContext gameContext;
    TitleScene  titleScene{ &gameContext };
    GameScene   gameScene{ &gameContext };
    ResultScene resultScene{ &gameContext };
#ifndef NDEBUG
    ShaderTest shaderTestScene{ &gameContext };
    TestScene ssFlipTestScene{ &gameContext };
    RoomTestScene roomTestScene{ &gameContext };
	StatusTest statusTestScene{ &gameContext };
    ModelConfigScene modelConfigScene{ &gameContext };
    GameTestScene gameTestScene{ &gameContext };
    CatViewerScene catViewerScene{ &gameContext };
#endif
    Scene* scene = nullptr; // 現在のシーン
    void SwitchSceneImmediate(Scene* target);
    Scene* pendingScene = nullptr;
    bool wasF11Down = false;
    int presentationBattleCat = 0;
    PresentationClock presentationClock;
    bool wasPauseDown = false;
    bool wasStepDown = false;
    bool suppressPauseChord = false;
    bool wasMDown = false;
    bool wasF10Down = false;
    bool wasResetDown = false;
    bool wasCollisionDown = false;
    bool pendingReset = false;
    bool showDeveloperUI = false;
    bool showPresentationUI = true;

    RunConfig runConfig{};
    DebugUI debugUI;
};
inline SceneManager& SM() { return SceneManager::GetInstance(); } // ショートカット
