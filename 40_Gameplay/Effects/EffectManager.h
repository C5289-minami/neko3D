#pragma once
#include "10_Core/Math/Vector3.h"
#include <unordered_map>

class EffectManager
{
public:
	void Update(float deltaTime);
	void Draw() const;
	static int PlayEffect(int key, const Vec3& position, float yaw = 0.0f);
	static bool MoveEffect(int handle, const Vec3& position);
	static void StopEffect(int handle);
    static void StopAll();
	void PlayHit(int key, const Vec3& position, float yaw);
private:
};