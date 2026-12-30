#pragma once

#include "Mesh/Primitive/Primitive.h"
#include "Object/Characters/Base/Attribute.h"
#include "Transform.h"
#include "Vector3.h"
#include "EnemySlowEffect.h"
#include <array>
#include <cstddef>
#include <memory>
#include <unordered_map>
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
	enum class VisualKind {
		GroundPulse,
		LightningStrike,
		LightningLine,
		SlowField,
	};

	using CameraVisuals = std::unordered_map<Camera*, std::unique_ptr<Primitive>>;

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
		bool active = false;
		CameraVisuals visuals;
	};

	struct TimedVisual {
		TimedVisual();

		TimedVisual(const TimedVisual&) = delete;
		TimedVisual& operator=(const TimedVisual&) = delete;

		TimedVisual(TimedVisual&&);
		TimedVisual& operator=(TimedVisual&&);

		float seconds = 0.0f;
		VisualKind kind{};
		Transform transform{};
		Vector4 color{};
		CameraVisuals visuals;
	};
	void PlaceSlowField(const Vector3& center);
	void ShowVisual(VisualKind kind, const Transform& transform, const Vector4& color);
	void ShowGroundPulse(const Vector3& ground, float radius, const Vector4& color);
	void ShowLightningStrike(const Vector3& ground);
	void DrawVisual(CameraVisuals& visuals, VisualKind kind, Camera* camera, const Transform& transform, const Vector4& color);
	void DealReactionDamage(EnemyManager& manager, BaseEnemy& target, int damage, Attribute applied, Attribute previous = Attribute::None);

	std::vector<PendingReaction> pendingReactions_;
	std::array<SlowField, 5> slowFields_{};
	EnemySlowEffect slowEffect_;
	std::size_t nextSlowField_ = 0;
	std::vector<TimedVisual> timedVisuals_;
	float slowParticleTimer_ = 0.0f;
};