#include "OutlineRenderer.h"

#include "Shader/Setting/OutlineSetting/OutlineSettings.h"

namespace
{
    // ========================================================
    // シェーダー設定
    // ========================================================

    // アウトライン設定を HLSL の定数バッファー b6 に渡す。
    constexpr int OutlineSettingsSlot = 6;

    constexpr const wchar_t* ObjectIdShaderPath =
        L"./Data/Shader/Bin/ObjectIdPS.pso";

    // 深度・法線情報を出力するシェーダー
    constexpr const wchar_t* DepthShaderPath =
        L"./Data/Shader/Bin/DepthPS.pso";

    // 深度・法線から輪郭を検出し、シーン画像に合成するシェーダー
    constexpr const wchar_t* PostProcessShaderPath =
        L"./Data/Shader/Bin/PostProcessPS.pso";
}


// ============================================================
// デストラクタ
// ============================================================

// オブジェクトが破棄されるとき、確保したリソースを解放する。
OutlineRenderer::~OutlineRenderer()
{
    Release();
}


// ============================================================
// Init()
//
// シェーダーや描画用バッファーを作成する。
// ============================================================

bool OutlineRenderer::Init(int width, int height)
{
    // 再初期化にも対応できるよう、以前のリソースを解放する。
    Release();

    // 不正な画面サイズでは初期化しない。
    if (width <= 0 || height <= 0)
    {
        return false;
    }

    width_ = width;
    height_ = height;


    // --------------------------------------------------------
    // ① シェーダーを読み込む
    // --------------------------------------------------------

    depthPixelShader_ = LoadPixelShader(DepthShaderPath);
    postProcessPixelShader_ = LoadPixelShader(PostProcessShaderPath);
	objectIdPixelShader_ = LoadPixelShader(ObjectIdShaderPath);
    

    SetDrawValidFloatTypeGraphCreateFlag(TRUE);
    SetCreateDrawValidGraphChannelNum(4);
    SetCreateGraphChannelBitDepth(32);

    depthBuffer_ = MakeScreen(width_, height_, TRUE);
    objectIdBuffer_ = MakeScreen(width_, height_, TRUE);

    // ここから通常の画面バッファー作成設定へ戻す
    SetDrawValidFloatTypeGraphCreateFlag(FALSE);
    SetCreateDrawValidGraphChannelNum(0);
    SetCreateGraphChannelBitDepth(0);

    sceneBuffer_ = MakeScreen(width_, height_, TRUE);



    // --------------------------------------------------------
    // ④ 深度バッファーを有効にする
    // --------------------------------------------------------

    // 3Dモデルの前後関係を正しく判定できるようにする。
    if (depthBuffer_ >= 0)
        SetUseGraphZBuffer(depthBuffer_, TRUE);

    if (objectIdBuffer_ >= 0)
        SetUseGraphZBuffer(objectIdBuffer_, TRUE);

    if (sceneBuffer_ >= 0)
        SetUseGraphZBuffer(sceneBuffer_, TRUE);


    // --------------------------------------------------------
    // ⑤ アウトライン設定用の定数バッファーを作成する
    // --------------------------------------------------------

    // OutlineSettings のデータをシェーダーへ渡すための領域。
    settingsConstantBuffer_ =
        CreateShaderConstantBuffer(sizeof(OutlineSettingsTableBuffer));


    // 必要なリソースが一つでも作成できなかった場合は失敗。
    if (depthPixelShader_ < 0 ||
        postProcessPixelShader_ < 0 ||
        sceneBuffer_ < 0 ||
        depthBuffer_ < 0 ||
        objectIdPixelShader_ < 0 ||
        objectIdBuffer_ < 0 ||
        settingsConstantBuffer_ < 0)
    {
        Release();
        return false;
    }


    // --------------------------------------------------------
    // ６ 全画面描画用の頂点を作成する
    // --------------------------------------------------------

    CreateFullscreenVertices();

    return true;
}


// ============================================================
// Release()
//
// Init() で確保したリソースを解放する。
// ============================================================

void OutlineRenderer::Release() noexcept
{
    // アウトライン設定用の定数バッファー
    if (settingsConstantBuffer_ >= 0)
    {
        DeleteShaderConstantBuffer(settingsConstantBuffer_);
        settingsConstantBuffer_ = -1;
    }

    // アウトライン合成用シェーダー
    if (postProcessPixelShader_ >= 0)
    {
        DeleteShader(postProcessPixelShader_);
        postProcessPixelShader_ = -1;
    }

    // 深度・法線出力用シェーダー
    if (depthPixelShader_ >= 0)
    {
        DeleteShader(depthPixelShader_);
        depthPixelShader_ = -1;
    }

    // シーン画像の画面バッファー
    if (sceneBuffer_ >= 0)
    {
        DeleteGraph(sceneBuffer_);
        sceneBuffer_ = -1;
    }

    // 深度・法線の画面バッファー
    if (depthBuffer_ >= 0)
    {
        DeleteGraph(depthBuffer_);
        depthBuffer_ = -1;
    }
    if (objectIdBuffer_ >= 0)
    {
        DeleteGraph(objectIdBuffer_);
        objectIdBuffer_ = -1;
    }

    if (objectIdPixelShader_ >= 0)
    {
        DeleteShader(objectIdPixelShader_);
        objectIdPixelShader_ = -1;
    }

    // 画面サイズも初期状態へ戻す。
    width_ = 0;
    height_ = 0;
}


// ============================================================
// BeginScenePass()
//
// シーンの描画先を sceneBuffer_ に切り替える。
// ============================================================

void OutlineRenderer::BeginScenePass() const
{
    if (sceneBuffer_ < 0)
    {
        return;
    }

    // 以降の描画先をシーン用バッファーにする。
    SetDrawScreen(sceneBuffer_);

    // シーン用バッファーの深度バッファーを使う。
    SetDrawZBuffer(sceneBuffer_);

    // 3D描画で深度テストを有効にする。
    SetUseZBuffer3D(TRUE);

    // 3D描画で深度値を書き込む。
    SetWriteZBuffer3D(TRUE);

    // DxLibの標準シェーダーでモデルを描画する設定にする。
    // 必要な独自シェーダーは、呼び出し側で設定する。
    MV1SetUseOrigShader(TRUE);

    // 前フレームの色と深度を消去する。
    ClearDrawScreen();
    ClearDrawScreenZBuffer();
}


// ============================================================
// EndScenePass()
//
// シーン描画を終了し、描画先やシェーダーの状態を戻す。
// ============================================================

void OutlineRenderer::EndScenePass() const
{
    // 独自シェーダーを解除する。
    SetUsePixelShader(-1);
    SetUseVertexShader(-1);

    // DxLibの標準モデル描画へ戻す。
    MV1SetUseOrigShader(FALSE);

    // 深度テストと深度書き込みを無効にする。
    SetUseZBuffer3D(FALSE);
    SetWriteZBuffer3D(FALSE);

    // 描画先を通常状態に戻す。
    SetDrawZBuffer(-1);
    SetDrawScreen(DX_SCREEN_BACK);
}


// ============================================================
// BeginDepthPass()
//
// 深度・法線情報を取得するための描画を開始する。
// ============================================================

void OutlineRenderer::BeginDepthPass() const
{
    if (depthBuffer_ < 0)
    {
        return;
    }

    // 深度・法線用の画面へ描画先を切り替える。
    SetDrawScreen(depthBuffer_);

    // この画面の深度バッファーを使う。
    SetDrawZBuffer(depthBuffer_);

    SetUseZBuffer3D(TRUE);
    SetWriteZBuffer3D(TRUE);

    // モデルの標準シェーダーを無効にする。
    // 呼び出し側で使用する頂点シェーダーと、
    // この関数で設定する DepthPS を組み合わせて描画する。
    MV1SetUseOrigShader(TRUE);

    // 前回の深度・法線情報と深度値を消去する。
    ClearDrawScreen();
    ClearDrawScreenZBuffer();

    // ピクセルシェーダーを DepthPS に切り替える。
    SetUsePixelShader(depthPixelShader_);
}


// ============================================================
// EndDepthPass()
//
// 深度・法線の描画を終了する。
// ============================================================

void OutlineRenderer::EndDepthPass() const
{
    // 独自シェーダーを解除する。
    SetUsePixelShader(-1);
    SetUseVertexShader(-1);

    MV1SetUseOrigShader(FALSE);

    // 深度テストと深度書き込みを無効にする。
    SetUseZBuffer3D(FALSE);
    SetWriteZBuffer3D(FALSE);

    // 通常の描画先へ戻す。
    SetDrawZBuffer(-1);
    SetDrawScreen(DX_SCREEN_BACK);
}

// ============================================================
// オブジェクトID描画開始
// ============================================================
void OutlineRenderer::BeginObjectIdPass() const
{
    if (objectIdBuffer_ < 0 || objectIdPixelShader_ < 0 ||
        depthBuffer_ < 0)
    {
        return;
    }

    // IDの描画先に切り替える
    SetDrawScreen(objectIdBuffer_);

    // 重要：共有Zバッファーを設定する前に、
    // IDバッファーの色だけをクリアする
    SetDrawZBuffer(-1);
    ClearDrawScreen();

    // 深度・法線パスで作ったZバッファーを共有する
    // ここで ClearDrawScreenZBuffer() は呼ばない
    SetDrawZBuffer(depthBuffer_);

    MV1SetUseOrigShader(TRUE);
    SetUsePixelShader(objectIdPixelShader_);
}

// ============================================================
// オブジェクトID描画終了
// ============================================================
void OutlineRenderer::EndObjectIdPass() const
{
    SetUsePixelShader(-1);
    SetUseVertexShader(-1);

    MV1SetUseOrigShader(FALSE);

    SetDrawZBuffer(-1);
    SetDrawScreen(DX_SCREEN_BACK);
}

// ============================================================
// RenderPostProcess()
//
// 有効になっているエフェクトを適用して、最終画像を表示する。
// ============================================================

void OutlineRenderer::RenderPostProcess() const
{
	// sceneBuffer_ が無効なら描画しない。
    if (sceneBuffer_ < 0)
    {
        return;
    }



    if (outlineEnabled_)
    {
        // アウトラインを適用する。
        if (depthBuffer_ < 0 ||
            objectIdBuffer_ < 0 ||
            postProcessPixelShader_ < 0 ||
            settingsConstantBuffer_ < 0)
        {
            return;
        }

        RenderOutlinePass(sceneBuffer_, DX_SCREEN_BACK);
    }
    else
    {
		// アウトラインを適用しない場合は、sceneBuffer_ をそのまま描画する。
        SetDrawScreen(DX_SCREEN_BACK);
        SetDrawZBuffer(-1);
        DrawGraph(0, 0, sceneBuffer_, FALSE);
    }
}

// OutlineRenderer.cpp にメンバ関数を追加:
void OutlineRenderer::ClearObjectOutlineSettings() const noexcept
{
    const float nearClip = GetCameraNear();
    const float farClip = GetCameraFar();

    for (int i = 0; i <= MAX_OUTLINE_OBJECTS; ++i)
    {
        g_outlineSettingsTable.table[i] = g_outlineSettings;
        g_outlineSettingsTable.table[i].cameraNear = nearClip;
        g_outlineSettingsTable.table[i].cameraFar = farClip;
    }
}

void OutlineRenderer::SetObjectOutlineSettings(
    int objectId,
    const OutlineSettings& settings) const noexcept
{
    if (objectId < 0 || objectId > MAX_OUTLINE_OBJECTS)
        return;

    g_outlineSettingsTable.table[objectId] = settings;
    g_outlineSettingsTable.table[objectId].cameraNear = GetCameraNear();
    g_outlineSettingsTable.table[objectId].cameraFar = GetCameraFar();
}


// ============================================================
// RenderOutlinePass()
//
// sourceTexture の画像に輪郭を合成し、指定画面へ出力する。
// ============================================================

void OutlineRenderer::RenderOutlinePass(
    int sourceTexture,
    int destinationScreen
) const
{
    // 入力画像が無効なら処理しない。
    // 出力先は DX_SCREEN_BACK、または有効な画面ハンドルを指定する。
    if (sourceTexture < 0 ||
        (destinationScreen < 0 &&
            destinationScreen != DX_SCREEN_BACK))
    {
        return;
    }


      // --------------------------------------------------------
      // ① アウトライン設定を定数バッファーへ反映する
      // --------------------------------------------------------

    auto* bufferData = static_cast<OutlineSettingsTableBuffer*>(
        GetBufferShaderConstantBuffer(settingsConstantBuffer_)
        );

    if (bufferData == nullptr)
    {
        return;
    }

    const float nearClip = GetCameraNear();
    const float farClip = GetCameraFar();

    // 0番（デフォルト）には常に最新のグローバル設定を入れておく
    g_outlineSettingsTable.table[0] = g_outlineSettings;

    for (int i = 0; i <= MAX_OUTLINE_OBJECTS; ++i)
    {
        g_outlineSettingsTable.table[i].cameraNear = nearClip;
        g_outlineSettingsTable.table[i].cameraFar = farClip;
    }

    // テーブル全体をコピーして更新
    *bufferData = g_outlineSettingsTable;
    UpdateShaderConstantBuffer(settingsConstantBuffer_);


    // --------------------------------------------------------
    // ② 描画先と入力テクスチャーを設定する
    // --------------------------------------------------------

    SetDrawScreen(destinationScreen);

    // 全画面の2D描画で、3D用の深度バッファーを使用しない。
    SetDrawZBuffer(-1);

    // アウトライン設定をピクセルシェーダーの b6 に渡す。
    SetShaderConstantBuffer(
        settingsConstantBuffer_,
        DX_SHADERTYPE_PIXEL,
        OutlineSettingsSlot
    );

    // t0：輪郭を付ける元画像
    SetUseTextureToShader(0, sourceTexture);

    // t1：深度・法線情報
    SetUseTextureToShader(1, depthBuffer_);

    SetUseTextureToShader(2, objectIdBuffer_);

    // 輪郭検出・合成用シェーダーを使用する。
    SetUsePixelShader(postProcessPixelShader_);


    // --------------------------------------------------------
    // ③ 画面全体にシェーダーを実行する
    // --------------------------------------------------------

    // 全画面を覆う三角形を描画し、
    // ピクセルごとに PostProcessPS を実行する。
    DrawPrimitive2DToShader(
        const_cast<VERTEX2DSHADER*>(fullscreenVertices_),
        6,
        DX_PRIMTYPE_TRIANGLELIST
    );


    // --------------------------------------------------------
    // ④ 使用したシェーダーとテクスチャーを解除する
    // --------------------------------------------------------

    SetUsePixelShader(-1);

    SetUseTextureToShader(0, -1);
    SetUseTextureToShader(1, -1);
    SetUseTextureToShader(2, -1);

    // 次の描画に備えてバックバッファーへ戻す。
    SetDrawScreen(DX_SCREEN_BACK);
}



// ============================================================
// CreateFullscreenVertices()
//
// 画面全体を覆う2枚の三角形を作る。
// 全画面シェーダーを画面の隅々まで実行するために使用する。
// ============================================================

void OutlineRenderer::CreateFullscreenVertices()
{
    const float width = static_cast<float>(width_);
    const float height = static_cast<float>(height_);


    // 画面左上を (0, 0)、右下を (width, height) とする。
    // 6頂点で四角形を2枚の三角形として構成する。
    const VECTOR positions[6] =
    {
        VGet(0.0f, 0.0f, 0.0f),
        VGet(width, 0.0f, 0.0f),
        VGet(0.0f, height, 0.0f),

        VGet(width, height, 0.0f),
        VGet(0.0f, height, 0.0f),
        VGet(width, 0.0f, 0.0f)
    };


    // 画面左上が (0, 0)、右下が (1, 1) になるUV。
    // 画面画像をテクスチャーとして全面に貼る。
    const float uvs[6][2] =
    {
        { 0.0f, 0.0f },
        { 1.0f, 0.0f },
        { 0.0f, 1.0f },

        { 1.0f, 1.0f },
        { 0.0f, 1.0f },
        { 1.0f, 0.0f }
    };


    // 6頂点分の位置・色・UVを初期化する。
    for (int i = 0; i < 6; ++i)
    {
        // 頂点の画面座標
        fullscreenVertices_[i].pos = positions[i];

        // 2D描画用の補正値
        fullscreenVertices_[i].rhw = 1.0f;

        // エフェクト用のテクスチャーを白く描画する。
        // 入力画像そのものの色をシェーダーで扱うため、
        // 頂点色によって色を変えない設定。
        fullscreenVertices_[i].dif =
            GetColorU8(255, 255, 255, 255);

        // スペキュラ色は使わない。
        fullscreenVertices_[i].spc =
            GetColorU8(0, 0, 0, 0);

        // テクスチャー座標
        fullscreenVertices_[i].u = uvs[i][0];
        fullscreenVertices_[i].v = uvs[i][1];

        // サブテクスチャー座標も同じ値にする。
        fullscreenVertices_[i].su = uvs[i][0];
        fullscreenVertices_[i].sv = uvs[i][1];
    }
}
