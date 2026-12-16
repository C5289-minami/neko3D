// ================================
// Gameplay/Collision/Collision.cpp
// ================================

#include "40_Gameplay/Collision/Collision.h"
#include "40_Gameplay/Collision/ModelCollision.h"
#include "40_Gameplay/Actors/Base/DrawableObject.h"

#include "10_Core/Math/DxConv.h"
#include "DxPlus/Debug.h"
#include "DxLib.h"

#include "40_Gameplay/Actors/Player/Player.h"
#include "40_Gameplay/Actors/Boss/Boss.h"
#include "10_Core/Consts.h"

#include <cmath>
#include <vector>
#include <algorithm>

// =====================================
// 半透明モデル管理
// =====================================
namespace
{
    struct TransparentModelData
    {
        ModelObject* model{};
        float originalAlpha{ 1.0f };
    };

    std::vector<TransparentModelData> transparentModels;
}

// =====================================
// Collision
// =====================================
namespace Collision
{
    bool IsHitSphereSphere(
        const Vec3& centerA,
        float radiusA,
        const Vec3& centerB,
        float radiusB)
    {
        // 2つの球の中心の差を求める
        Vec3 diff = centerB - centerA;

        // 2つの球の半径を足す
        float radiusSum = radiusA + radiusB;

        // 中心間距離が半径の合計以下なら当たっている
        return diff.LengthSq() <= radiusSum * radiusSum;
    }

    bool IsHitSphereSphere(const Sphere& sphereA, const Sphere& sphereB)
    {
        // Sphereの中心座標と半径を使って判定する
        return IsHitSphereSphere(
            sphereA.center, sphereA.radius,
            sphereB.center, sphereB.radius);
    }

    bool IsHitCapsuleSphere(const Capsule& capsule, const Sphere& sphere)
    {
        // 球の中心をカプセルの線分に投影する
        const Vec3 segment = capsule.end - capsule.start;
        const float segmentLengthSq = segment.LengthSq();

        float t = 0.0f;

        if (segmentLengthSq > 0.0f)
        {
            t = Vec3::Dot(
                sphere.center - capsule.start,
                segment) / segmentLengthSq;

            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
        }

        // 線分上の最近点
        const Vec3 closestPoint = capsule.start + segment * t;

        const float radiusSum = capsule.radius + sphere.radius;

        return (sphere.center - closestPoint).LengthSq()
            <= radiusSum * radiusSum;
    }

    bool IsHitEllipsoidEllipsoid(
        const Ellipsoid& a,
        const Ellipsoid& b)
    {
        // 半径が0以下だったら判定しない
        if (a.radii.x <= 0.0f || a.radii.y <= 0.0f || a.radii.z <= 0.0f ||
            b.radii.x <= 0.0f || b.radii.y <= 0.0f || b.radii.z <= 0.0f)
        {
            return false;
        }

        const Vec3 difference = b.center - a.center;
        const Vec3 radiiSum = a.radii + b.radii;

        const Vec3 normalized{
            difference.x / radiiSum.x,
            difference.y / radiiSum.y,
            difference.z / radiiSum.z
        };

        return normalized.LengthSq() <= 1.0f;
    }
}

// =====================================
// Debug用の内部処理
// =====================================
#ifdef _DEBUG

namespace
{
    struct DebugCanWatchEntry
    {
        const void* owner{};

        Collision::DebugSphereProvider sphereA;
        Collision::DebugSphereProvider sphereB;

        const Player* player{ nullptr };
        const Boss* boss{ nullptr };

        Collision::DebugCanWatchState state{};
        Collision::Sphere drawSphere{};

        bool hasUpdated{ false };

        const wchar_t* nameA{ L"A" };
        const wchar_t* nameB{ L"B" };
    };

    std::vector<DebugCanWatchEntry>& DebugCanWatchEntries()
    {
        static std::vector<DebugCanWatchEntry> contacts;
        return contacts;
    }

    DebugCanWatchEntry* FindDebugCanWatch(const void* owner)
    {
        std::vector<DebugCanWatchEntry>& contacts = DebugCanWatchEntries();

        for (std::size_t i = 0; i < contacts.size(); i++)
        {
            if (contacts[i].owner == owner)
            {
                return &contacts[i];
            }
        }

        return nullptr;
    }

    Collision::Sphere GetPlayerDebugSphere(const Player& player)
    {
        Collision::Sphere sphere;

        sphere.center = player.GetPosition();
        sphere.center.y += Const::PLAYER_HEIGHT * 0.5f;
        sphere.radius = Const::PLAYER_RADIUS;

        return sphere;
    }

    Collision::Sphere GetBossDebugSphere(const Boss& boss)
    {
        Collision::Ellipsoid body = boss.GetModelObject().GetHitEllipsoid();

        Collision::Sphere sphere;
        sphere.center = body.center;
        sphere.radius = body.radii.x;

        // x、y、zの中で一番大きい半径を使う
        if (body.radii.y > sphere.radius)
        {
            sphere.radius = body.radii.y;
        }

        if (body.radii.z > sphere.radius)
        {
            sphere.radius = body.radii.z;
        }

        return sphere;
    }

    Vec3 GetDebugSpherePoint(
        const Collision::Sphere& sphere,
        float latitude,
        float longitude)
    {
        Vec3 point;

        point.x = std::sin(latitude) * std::cos(longitude);
        point.y = std::cos(latitude);
        point.z = std::sin(latitude) * std::sin(longitude);

        point = point * sphere.radius;
        point = point + sphere.center;

        return point;
    }
}

// =====================================
// Debug用の公開関数
// =====================================

void Collision::RegisterDebugCanWatch(
    const void* owner,
    DebugSphereProvider sphereA,
    DebugSphereProvider sphereB)
{
    // 同じownerで登録し直したときは前の登録を消す
    UnregisterDebugCanWatch(owner);

    if (owner == nullptr) return;
    if (!sphereA) return;
    if (!sphereB) return;

    DebugCanWatchEntry entry;

    entry.owner = owner;
    entry.sphereA = sphereA;
    entry.sphereB = sphereB;

    DebugCanWatchEntries().push_back(entry);
}

void Collision::RegisterDebugCanWatch(
    const void* owner,
    const Player& player,
    const Boss& boss)
{
    UnregisterDebugCanWatch(owner);

    if (owner == nullptr) return;

    // PlayerとBossを登録する
    DebugCanWatchEntry entry;

    entry.owner = owner;
    entry.player = &player;
    entry.boss = &boss;

    entry.nameA = L"Player";
    entry.nameB = L"Boss";

    DebugCanWatchEntries().push_back(entry);
}

void Collision::UnregisterDebugCanWatch(const void* owner)
{
    std::vector<DebugCanWatchEntry>& contacts = DebugCanWatchEntries();

    for (std::size_t i = 0; i < contacts.size(); i++)
    {
        if (contacts[i].owner == owner)
        {
            contacts.erase(contacts.begin() + i);
            return;
        }
    }
}

Collision::DebugCanWatchState Collision::GetDebugCanWatchState(
    const void* owner)
{
    DebugCanWatchEntry* entry = FindDebugCanWatch(owner);

    if (entry != nullptr)
    {
        return entry->state;
    }

    DebugCanWatchState emptyState;
    return emptyState;
}

void Collision::ClearDebugCanWatch()
{
    DebugCanWatchEntries().clear();
}

void Collision::UpdateDebug()
{
    std::vector<DebugCanWatchEntry>& contacts = DebugCanWatchEntries();

    for (std::size_t i = 0; i < contacts.size(); i++)
    {
        DebugCanWatchEntry& entry = contacts[i];

        Sphere a;
        Sphere b;

        if (entry.player != nullptr)
        {
            a = GetPlayerDebugSphere(*entry.player);
        }
        else
        {
            a = entry.sphereA();
        }

        if (entry.boss != nullptr)
        {
            b = GetBossDebugSphere(*entry.boss);
        }
        else
        {
            b = entry.sphereB();
        }

        // 半径が有効な球だけ判定する
        bool touching = false;

        if (a.radius > 0.0f && b.radius > 0.0f)
        {
            touching = IsHitSphereSphere(a, b);
        }

        entry.state.touchingA = touching;
        entry.state.touchingB = touching;

        entry.drawSphere = a;
        entry.hasUpdated = true;
    }
}

void Collision::DrawDebug()
{
    std::vector<DebugCanWatchEntry>& contacts = DebugCanWatchEntries();

    for (std::size_t i = 0; i < contacts.size(); i++)
    {
        const DebugCanWatchEntry& entry = contacts[i];

        if (!entry.hasUpdated) continue;

        unsigned int color = DxLib::GetColor(80, 220, 255);

        if (entry.state.touchingA)
        {
            color = DxLib::GetColor(255, 220, 60);
        }

        DrawDebugSphere(entry.drawSphere, color);

        const wchar_t* textA = L"false";
        const wchar_t* textB = L"false";

        if (entry.state.touchingA) textA = L"true";
        if (entry.state.touchingB) textB = L"true";

        DxPlus::Debug::SetFormatString(
            L"接触 %s: %s / %s: %s",
            entry.nameA, textA,
            entry.nameB, textB);
    }
}

void Collision::DrawDebugSphere(
    const Sphere& sphere,
    unsigned int color)
{
    if (sphere.radius <= 0.0f) return;

    constexpr int meridians = 6;
    constexpr int arcSegments = 16;
    constexpr int equatorSegments = 32;
    constexpr float pi = 3.14159265358979323846f;

    // 6本の縦線を描く
    for (int line = 0; line < meridians; ++line)
    {
        const float longitude = 2.0f * pi * line / meridians;

        Vec3 previous = GetDebugSpherePoint(
            sphere, 0.0f, longitude);

        for (int segment = 1; segment <= arcSegments; ++segment)
        {
            const Vec3 next = GetDebugSpherePoint(
                sphere,
                pi * segment / arcSegments,
                longitude);

            DxLib::DrawLine3D(
                DxConv::ToVECTOR(previous),
                DxConv::ToVECTOR(next),
                color);

            previous = next;
        }
    }

    // 赤道部分を描く
    Vec3 previous = GetDebugSpherePoint(
        sphere, pi * 0.5f, 0.0f);

    for (int segment = 1; segment <= equatorSegments; ++segment)
    {
        const Vec3 next = GetDebugSpherePoint(
            sphere,
            pi * 0.5f,
            2.0f * pi * segment / equatorSegments);

        DxLib::DrawLine3D(
            DxConv::ToVECTOR(previous),
            DxConv::ToVECTOR(next),
            color);

        previous = next;
    }
}
// カプセルの側面と両端の半球をワイヤーフレームで描画する。
// start・end・radiusを使い、実際のカプセル判定形状を可視化する。
void Collision::DrawDebugCapsule(const Capsule& capsule, unsigned int color)
{
    if (capsule.radius <= 0.0f) return;

    // 当たり判定と同じ両端・半径のカプセルを半透明で塗り、輪郭線も重ねて見やすくする。
    DxLib::SetDrawBlendMode(DX_BLENDMODE_ALPHA, 96);
    DxLib::DrawCapsule3D(
        DxConv::ToVECTOR(capsule.start),
        DxConv::ToVECTOR(capsule.end),
        capsule.radius,
        16,
        color,
        color,
        TRUE);
    DxLib::SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	const Vec3 axis = capsule.end - capsule.start;// カプセルの軸方向ベクトル

	if (axis.LengthSq() <= Const::EPS)// 軸の長さがほぼ0なら、球として描画する
    {
        DrawDebugSphere({ capsule.start, capsule.radius }, color);
        return;
    }

    const Vec3 direction = axis.Normalized();
    const Vec3 reference = std::fabs(direction.y) < 0.95f ? Vec3::Up() : Vec3{ 1.0f, 0.0f, 0.0f };
    const Vec3 tangent = Vec3::Cross(direction, reference).Normalized();
    const Vec3 bitangent = Vec3::Cross(direction, tangent).Normalized();
    constexpr int ringSegments = 12;
    constexpr float pi = 3.14159265358979323846f;

    for (int i = 0; i < ringSegments; ++i)
    {
        const float angle = 2.0f * pi * i / ringSegments;
        const float nextAngle = 2.0f * pi * (i + 1) / ringSegments;
        const Vec3 radial = (tangent * std::cos(angle) + bitangent * std::sin(angle)) * capsule.radius;
        const Vec3 nextRadial = (tangent * std::cos(nextAngle) + bitangent * std::sin(nextAngle)) * capsule.radius;
        DxLib::DrawLine3D(DxConv::ToVECTOR(capsule.start + radial), DxConv::ToVECTOR(capsule.end + radial), color);
        DxLib::DrawLine3D(DxConv::ToVECTOR(capsule.start + radial), DxConv::ToVECTOR(capsule.start + nextRadial), color);
        DxLib::DrawLine3D(DxConv::ToVECTOR(capsule.end + radial), DxConv::ToVECTOR(capsule.end + nextRadial), color);
    }

    DrawDebugSphere({ capsule.start, capsule.radius }, color);
    DrawDebugSphere({ capsule.end, capsule.radius }, color);
}

#endif // _DEBUG

// =====================================
// モデル半透明化
// =====================================

void Collision::ResetTransparentModels()
{
    for (TransparentModelData& data : transparentModels)
    {
        if (data.model != nullptr)
        {
            data.model->SetAlpha(data.originalAlpha);
        }
    }
    transparentModels.clear();
}   

void Collision::SetModelsBetweenTransparent(
    const Vec3& start,
    const Vec3& end,
    const ModelCollision& collision,
    const float alpha
)
{
    // 今回Rayに当たったモデルを取得
    auto hitModels = collision.GetModelsHitByRay(start, end);


    // 新しく対象になったモデルを半透明にする
    for (ModelObject* model : hitModels)
    {
        if (model == nullptr) continue;

        const auto it = std::find_if(
            transparentModels.begin(),
            transparentModels.end(),
            [model](const TransparentModelData& data)
            {
                return data.model == model;
            });

        if (it != transparentModels.end()) continue;

        transparentModels.push_back({
            model,
            model->GetAlpha()
            });

        model->SetAlpha(alpha);
    }
}
