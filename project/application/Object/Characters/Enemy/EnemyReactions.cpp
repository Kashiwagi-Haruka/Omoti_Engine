#define NOMINMAX
#include "EnemyReactions.h"
#include "Function.h"
#include "EnemyManager.h"
#include "Object3d/Object3dCommon.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <unordered_map>

namespace {
constexpr float kAreaRadius = 8.0f;
constexpr float kKnockbackRadius = 6.0f;
constexpr float kSlowRadius = 3.0f;
constexpr float kSlowRate = 0.5f;
constexpr float kLineLength = 12.0f;
constexpr float kLineHalfWidth = 0.55f;
constexpr float kLightningSeconds = 0.35f;
constexpr float kMeltMultiplier = 1.5f;
constexpr char kWhiteTexture[] = "Resources/2d/white2x2.png";

enum class AreaEffect : unsigned {
    Spread,
    QuantumThunder,
    Knockback,
    FireBurst,
    IceThunder,
    ImaginaryThunder,
    ImaginaryQuantum,
};
bool IsPair(Attribute first, Attribute second, Attribute a, Attribute b) { return (first == a && second == b) || (first == b && second == a); }

bool IsLiving(const BaseEnemy& enemy) { return enemy.GetIsAlive() && !enemy.IsDying() && enemy.GetHP() > 0; }

bool WithinRadius(const Vector3& position, const Vector3& center, float radius) {
	const float dx = position.x - center.x;
	const float dz = position.z - center.z;
	return dx * dx + dz * dz <= radius * radius;
}

Vector3 HorizontalDirection(const Vector3& from, const Vector3& to) {
	const float dx = to.x - from.x;
	const float dz = to.z - from.z;
	const float length = std::sqrt(dx * dx + dz * dz);

	if (length < 0.001f) {
		return {0.0f, 0.0f, 1.0f};
	}
	return {dx / length, 0.0f, dz / length};
}

bool HitsLightningLine(const BaseEnemy& enemy, const Vector3& origin, const Vector3& direction) {
	const Vector3 offset = enemy.GetPosition() - origin;
	const Vector3 scale = enemy.GetScale();
	const float along = offset.x * direction.x + offset.z * direction.z;
	const float sideways = offset.x * direction.z - offset.z * direction.x;
	const float alongExtent = 0.5f * (std::abs(direction.x) * scale.x + std::abs(direction.z) * scale.z);
	const float sideExtent = 0.5f * (std::abs(direction.z) * scale.x + std::abs(direction.x) * scale.z);

	return along >= -alongExtent && along <= kLineLength + alongExtent && std::abs(sideways) <= kLineHalfWidth + sideExtent && std::abs(offset.y) <= 0.5f * scale.y + kLineHalfWidth;
}

std::unique_ptr<Primitive> MakeVisual(Primitive::PrimitiveName shape, const Vector4& color) {
	auto visual = std::make_unique<Primitive>();
	visual->Initialize(shape, kWhiteTexture);
	visual->SetEnableLighting(false);
	visual->SetColor(color);
	return visual;
}

void DrawVisual(Primitive& visual, Camera* camera, const Transform& transform) {
	visual.SetCamera(camera);
	visual.SetTransform(transform);
	visual.Update();
	visual.Draw();
}
} // namespace

void EnemyReactions::ApplyPlayerHit(EnemyManager& manager, BaseEnemy& enemy, int damage, Attribute applied, bool critical, int reactionDamage, const Vector3& attackerPosition) {
	if (!IsLiving(enemy)) {
		return;
	}

	Attribute damagePreviousAttribute = Attribute::None;
	if (enemy.AddAdhesionAttribute(applied)) {
		const Attribute previous = enemy.GetLastReactionPreviousAttribute();
		const Vector3 position = enemy.GetPosition();
		const float groundY = position.y - enemy.GetScale().y * 0.5f;

		if (IsPair(previous, applied, Attribute::Fire, Attribute::Ice)) {
			damage = static_cast<int>(std::round(damage * kMeltMultiplier));
			damagePreviousAttribute = previous;

			ShowGroundPulse({position.x, groundY, position.z}, 1.25f, {1.0f, 0.70f, 0.28f, 0.60f});
		} else {
			pendingReactions_.push_back({
			    &enemy,
			    position,
			    attackerPosition,
			    groundY,
			    previous,
			    applied,
			    reactionDamage,
			});
		}
	}

	enemy.SetHPSubtract(damage);
	manager.OnEnemyDamaged(&enemy, damage, applied, critical, damagePreviousAttribute);
}

void EnemyReactions::DealReactionDamage(EnemyManager& manager, BaseEnemy& target, int damage, Attribute applied, Attribute previous) {
	if (!IsLiving(target) || damage <= 0) {
		return;
	}

	target.SetHPSubtract(damage);
	manager.OnEnemyDamaged(&target, damage, applied, false, previous);
}

void EnemyReactions::Resolve(EnemyManager& manager) {
	using A = Attribute;
	using EffectMasks = std::unordered_map<BaseEnemy*, unsigned>;

	EffectMasks sourceEffects;
	EffectMasks targetEffects;
	const auto claimEffect = [](EffectMasks& effects, BaseEnemy& enemy, AreaEffect effect) {
		const unsigned bit = 1u << static_cast<unsigned>(effect);
		unsigned& mask = effects[&enemy];
		const bool first = (mask & bit) == 0;
		mask |= bit;
		return first;
	};

	for (const PendingReaction& reaction : pendingReactions_) {
		BaseEnemy& source = *reaction.source;
		const A previous = reaction.previous;
		const A applied = reaction.applied;
		const Vector3& origin = reaction.position;
		const Vector3 ground{origin.x, reaction.groundY, origin.z};

		if (IsPair(previous, applied, A::Fire, A::Imaginary)) {
			if (IsLiving(source)) {
				source.StartReactionBurn(reaction.damage);
			}
			continue;
		}
		if (IsPair(previous, applied, A::Quantum, A::Ice)) {
			source.FreezeFromReaction();
			continue;
		}
		if (IsPair(previous, applied, A::Imaginary, A::Ice)) {
			PlaceSlowField({ground.x, ground.y + 0.04f, ground.z});
			continue;
		}
		if (IsPair(previous, applied, A::Imaginary, A::Thunder)) {
			if (claimEffect(sourceEffects, source, AreaEffect::ImaginaryThunder)) {
				Transform strike{};
				strike.scale = {0.35f, 8.0f, 0.35f};
				strike.translate = {ground.x, ground.y + 4.0f, ground.z};
				ShowVisual(Primitive::Cylinder, strike, {0.77f, 0.84f, 1.0f, 0.95f});
				DealReactionDamage(manager, source, reaction.damage, A::Thunder, A::Imaginary);
			}
			continue;
		}
		if (IsPair(previous, applied, A::Imaginary, A::Quantum)) {
			if (claimEffect(sourceEffects, source, AreaEffect::ImaginaryQuantum)) {
				DealReactionDamage(manager, source, reaction.damage, applied, previous);
			}
			continue;
		}
		if (IsPair(previous, applied, A::Ice, A::Thunder)) {
			if (!claimEffect(sourceEffects, source, AreaEffect::IceThunder)) {
				continue;
			}

			const Vector3 direction = HorizontalDirection(reaction.attackerPosition, origin);
			Transform bolt{};
			bolt.scale = {2.0f * kLineHalfWidth, 2.0f * kLineHalfWidth, kLineLength};
			bolt.rotate.y = std::atan2(direction.x, direction.z);
			bolt.translate = origin + direction * (kLineLength * 0.5f);
			ShowVisual(Primitive::Box, bolt, {0.60f, 0.90f, 1.0f, 0.85f});

			for (const auto& ownedEnemy : manager.GetEnemies()) {
				BaseEnemy& target = *ownedEnemy;
				if (IsLiving(target) && HitsLightningLine(target, origin, direction) && claimEffect(targetEffects, target, AreaEffect::IceThunder)) {
					DealReactionDamage(manager, target, reaction.damage, A::Thunder, A::Ice);
				}
			}
			continue;
		}

		AreaEffect effect;
		float radius = kAreaRadius;
		Vector4 color{};
		if (previous == A::Wind || applied == A::Wind) {
			effect = AreaEffect::Spread;
			color = {0.45f, 1.0f, 0.70f, 0.38f};
		} else if (IsPair(previous, applied, A::Quantum, A::Thunder)) {
			effect = AreaEffect::QuantumThunder;
			color = {0.68f, 0.40f, 1.0f, 0.48f};
		} else if (IsPair(previous, applied, A::Fire, A::Quantum)) {
			effect = AreaEffect::Knockback;
			radius = kKnockbackRadius;
			color = {1.0f, 0.60f, 0.25f, 0.48f};
		} else if (IsPair(previous, applied, A::Fire, A::Thunder)) {
			effect = AreaEffect::FireBurst;
			color = {1.0f, 0.32f, 0.10f, 0.48f};
		} else {
			continue;
		}

		if (!claimEffect(sourceEffects, source, effect)) {
			continue;
		}
		ShowGroundPulse(ground, radius, color);

		for (const auto& ownedEnemy : manager.GetEnemies()) {
			BaseEnemy& target = *ownedEnemy;
			if (&target == &source || !IsLiving(target) || !WithinRadius(target.GetPosition(), origin, radius) || !claimEffect(targetEffects, target, effect)) {
				continue;
			}

			switch (effect) {
			case AreaEffect::Spread:
				target.SetSpreadAttribute(previous == A::Wind ? applied : previous);
				break;
			case AreaEffect::QuantumThunder:
				DealReactionDamage(manager, target, reaction.damage, applied, previous);
				break;
			case AreaEffect::Knockback:
				target.ApplyReactionKnockback(origin);
				break;
			case AreaEffect::FireBurst:
				DealReactionDamage(manager, target, reaction.damage, A::Fire);
				break;
			default:
				break;
			}
		}
	}

	DiscardPending();
}

void EnemyReactions::PlaceSlowField(const Vector3& center) {
	for (const auto& field : slowFields_) {
		if (field.visual && std::abs(field.center.y - center.y) <= 0.1f && WithinRadius(field.center, center, 0.1f)) {
			return;
		}
	}

	SlowField& field = slowFields_[nextSlowField_];
	if (!field.visual) {
		field.visual = MakeVisual(Primitive::Cylinder, {0.55f, 0.35f, 1.0f, 0.35f});
	}
	field.center = center;
	nextSlowField_ = (nextSlowField_ + 1) % slowFields_.size();
}

void EnemyReactions::ShowVisual(Primitive::PrimitiveName shape, const Transform& transform, const Vector4& color) {
	auto available = std::find_if(timedVisuals_.begin(), timedVisuals_.end(), [shape](const TimedVisual& entry) { return entry.seconds <= 0.0f && entry.shape == shape; });

	if (available == timedVisuals_.end()) {
		timedVisuals_.emplace_back();
		available = timedVisuals_.end() - 1;
		available->shape = shape;
		available->visual = MakeVisual(shape, color);
	}

	available->seconds = kLightningSeconds;
	available->transform = transform;
	available->color = color;
}

void EnemyReactions::ShowGroundPulse(const Vector3& ground, float radius, const Vector4& color) {
	Transform pulse{};
	pulse.scale = {2.0f * radius, 2.0f * radius, 1.0f};
	pulse.rotate.x = std::numbers::pi_v<float> * 0.5f;
	pulse.translate = {ground.x, ground.y + 0.08f, ground.z};
	ShowVisual(Primitive::Circle, pulse, color);
}

void EnemyReactions::Update(EnemyManager& manager, float deltaTime) {
	for (auto& entry : timedVisuals_) {
		entry.seconds = std::max(0.0f, entry.seconds - deltaTime);
	}

	for (const auto& ownedEnemy : manager.GetEnemies()) {
		BaseEnemy& enemy = *ownedEnemy;
		if (!IsLiving(enemy)) {
			continue;
		}

		const Vector3 position = enemy.GetPosition();
		const float feetY = position.y - enemy.GetScale().y * 0.5f;
		const bool inField = std::any_of(slowFields_.begin(), slowFields_.end(), [&](const SlowField& field) {
			return field.visual && std::abs(feetY - field.center.y) <= 1.0f && WithinRadius(position, field.center, kSlowRadius);
		});
		enemy.SetReactionMoveRate(inField ? kSlowRate : 1.0f);

		const int ticks = enemy.AdvanceReactionBurn(deltaTime);
		for (int tick = 0; tick < ticks && IsLiving(enemy); ++tick) {
			DealReactionDamage(manager, enemy, enemy.GetReactionBurnDamage(), Attribute::Fire, Attribute::Imaginary);
		}
		if (ticks > 0) {
			ShowGroundPulse({position.x, feetY, position.z}, 0.9f, {1.0f, 0.40f, 0.12f, 0.62f});
		}
	}
}

void EnemyReactions::Draw(Camera* camera) {
	if (!camera) {
		return;
	}

	auto* common = Object3dCommon::GetInstance();
	const BlendMode previousBlendMode = common->GetBlendMode();
	common->SetBlendMode(BlendMode::kBlendModeAlpha);
	common->DrawCommon(Object3dCommon::DrawCommonType::NoCullDepth);

	for (const auto& field : slowFields_) {
		if (!field.visual) {
			continue;
		}

		Transform transform{};
		transform.scale = {2.0f * kSlowRadius, 0.06f, 2.0f * kSlowRadius};
		transform.translate = field.center;
		DrawVisual(*field.visual, camera, transform);
	}

	for (const auto& entry : timedVisuals_) {
		if (entry.seconds <= 0.0f) {
			continue;
		}

		const float remaining = entry.seconds / kLightningSeconds;
		Vector4 color = entry.color;
		color.w *= remaining;

		Transform transform = entry.transform;
		if (entry.shape == Primitive::Circle) {
			const float expansion = 1.0f - 0.30f * remaining;
			transform.scale.x *= expansion;
			transform.scale.y *= expansion;
		}

		entry.visual->SetColor(color);
		DrawVisual(*entry.visual, camera, transform);
	}

	common->SetBlendMode(previousBlendMode);
	common->DrawCommon();
}

void EnemyReactions::Clear() {
	DiscardPending();
	slowFields_ = {};
	nextSlowField_ = 0;
	timedVisuals_.clear();
}

void EnemyReactions::DiscardPending() { pendingReactions_.clear(); }