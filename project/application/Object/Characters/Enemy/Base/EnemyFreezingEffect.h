#pragma once

#include <array>
#include <memory>

class Camera;
class Primitive;
struct Vector3;

class EnemyFreezingEffect {
public:
	EnemyFreezingEffect();
	~EnemyFreezingEffect();

	void Draw(Camera* camera, const Vector3& origin, float elapsedSeconds);

private:
	static constexpr int kParticleCount = 5;
	std::array<std::unique_ptr<Primitive>, kParticleCount> particles_;
};