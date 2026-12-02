#pragma once

#include "Mesh/Primitive/Primitive.h"
#include "Object/Characters/Base/Attribute.h"
#include "Transform.h"
#include "Vector3.h"

#include <array>
#include <cstddef>
#include <memory>
#include <vector>

class BaseEnemy;
class Camera;
class EnemyManager;

class EnemyReactions {
public:
	void ApplyPlayerHit(EnemyManager& manager, BaseEnemy& enemy, int damage, Attribute applied, bool critical, int reactionDamage, const Vector3& attackerPosition);

	void Resolve(EnemyManager& manager);
	void Update(EnemyManager& manager, float deltaTime);
	void Draw(Camera* camera);
	void Clear();
	void DiscardPending();

private:
	struct PendingReaction {
		BaseEnemy* source;
		Vector3 position;
		Vector3 attackerPosition;
		float groundY;
		Attribute previous;
		Attribute applied;
		int damage;
	};

	struct SlowField {
		Vector3 center{};
		std::unique_ptr<Primitive> visual;
	};

	struct LightningVisual {
		float seconds = 0.0f;
		Transform transform{};
		std::unique_ptr<Primitive> visual;
	};

	void PlaceSlowField(const Vector3& center);
	void ShowLightning(const Transform& transform);
	void DealReactionDamage(EnemyManager& manager, BaseEnemy& target, int damage, Attribute applied, Attribute previous = Attribute::None);

	std::vector<PendingReaction> pendingReactions_;
	std::array<SlowField, 5> slowFields_{};
	std::size_t nextSlowField_ = 0;
	std::vector<LightningVisual> lightningVisuals_;
};