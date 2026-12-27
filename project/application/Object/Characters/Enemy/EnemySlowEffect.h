#pragma once
#include "Mesh/Primitive/Primitive.h"
#include "Transform.h"
#include "Vector3.h"
#include <memory>
#include <unordered_map>
#include <vector>

class Camera;

class EnemySlowEffect {
public:
	void BeginUpdate(float deltaTime);
	void AddEnemy(const Vector3& position, const Vector3& scale);
	void Draw(Camera* camera);
	void Clear();

private:
	struct EffectData {
		Transform transform{};
		std::unordered_map<Camera*, std::unique_ptr<Primitive>> primitives;
	};

	std::vector<std::unique_ptr<EffectData>> effects_;

	std::size_t activeCount_ = 0;

	float angle_ = 0.0f;
};