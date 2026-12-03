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

		if (IsPair(previous, applied, Attribute::Fire, Attribute::Ice)) {
			damage = static_cast<int>(std::round(damage * kMeltMultiplier));
			damagePreviousAttribute = previous;
		} else {
			pendingReactions_.push_back({
			    &enemy,
			    position,
			    attackerPosition,
			    position.y - enemy.GetScale().y * 0.5f,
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
	std::unordered_map<BaseEnemy*, unsigned> appliedEffects;
	auto claimEffect = [&appliedEffects](BaseEnemy& target, AreaEffect effect) {
		const unsigned bit = 1u << static_cast<unsigned>(effect);
		unsigned& mask = appliedEffects[&target];

		if ((mask & bit) != 0) {
			return false;
		}
		mask |= bit;
		return true;
	};

	for (const PendingReaction& reaction : pendingReactions_) {
		using A = Attribute;
		const A previous = reaction.previous;
		const A applied = reaction.applied;
		const Vector3& origin = reaction.position;
		BaseEnemy& source = *reaction.source;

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
			PlaceSlowField({origin.x, reaction.groundY + 0.04f, origin.z});
			continue;
		}
		if (IsPair(previous, applied, A::Imaginary, A::Thunder)) {
			if (claimEffect(source, AreaEffect::ImaginaryThunder)) {
				Transform strike{};
				strike.scale = {0.35f, 8.0f, 0.35f};
				strike.translate = {origin.x, reaction.groundY + 4.0f, origin.z};
				ShowLightning(strike);
				DealReactionDamage(manager, source, reaction.damage, A::Thunder, A::Imaginary);
			}
			continue;
		}
		if (IsPair(previous, applied, A::Imaginary, A::Quantum)) {
			DealReactionDamage(manager, source, reaction.damage, applied, previous);
			continue;
		}

		const Vector3 direction = HorizontalDirection(reaction.attackerPosition, origin);
		const bool line = IsPair(previous, applied, A::Ice, A::Thunder);
		if (line) {
			Transform bolt{};
			bolt.scale = {2.0f * kLineHalfWidth, 2.0f * kLineHalfWidth, kLineLength};
			bolt.rotate.y = std::atan2(direction.x, direction.z);
			bolt.translate = origin + direction * (kLineLength * 0.5f);
			ShowLightning(bolt);
		}

		for (const auto& ownedEnemy : manager.GetEnemies()) {
			BaseEnemy& target = *ownedEnemy;
			if (!IsLiving(target)) {
				continue;
			}

			if (line) {
				if (HitsLightningLine(target, origin, direction) && claimEffect(target, AreaEffect::IceThunder)) {
					DealReactionDamage(manager, target, reaction.damage, A::Thunder, A::Ice);
				}
				continue;
			}

			if (&target == &source || !WithinRadius(target.GetPosition(), origin, kAreaRadius)) {
				continue;
			}

			if (previous == A::Wind || applied == A::Wind) {
				if (claimEffect(target, AreaEffect::Spread)) {
					target.SetSpreadAttribute(previous == A::Wind ? applied : previous);
				}
			} else if (IsPair(previous, applied, A::Quantum, A::Thunder)) {
				if (claimEffect(target, AreaEffect::QuantumThunder)) {
					DealReactionDamage(manager, target, reaction.damage, applied, previous);
				}
			} else if (IsPair(previous, applied, A::Fire, A::Quantum)) {
				if (WithinRadius(target.GetPosition(), origin, kKnockbackRadius) && claimEffect(target, AreaEffect::Knockback)) {
					target.ApplyReactionKnockback(origin);
				}
			} else if (IsPair(previous, applied, A::Fire, A::Thunder)) {
				if (claimEffect(target, AreaEffect::FireBurst)) {
					DealReactionDamage(manager, target, reaction.damage, A::Fire);
				}
			}
		}
	}

	DiscardPending();
}

void EnemyReactions::PlaceSlowField(const Vector3& center) {
	for (const auto& field : slowFields_) {
		if (field.visual && WithinRadius(field.center, center, 0.1f)) {
			return;
		}
	}

	SlowField& field = slowFields_[nextSlowField_];
	if (!field.visual) {
		field.visual = MakeVisual(Primitive::Circle, {0.55f, 0.35f, 1.0f, 0.35f});
	}
	field.center = center;
	nextSlowField_ = (nextSlowField_ + 1) % slowFields_.size();
}

void EnemyReactions::ShowLightning(const Transform& transform) {
	auto available = std::find_if(lightningVisuals_.begin(), lightningVisuals_.end(), [](const LightningVisual& bolt) { return bolt.seconds <= 0.0f; });

	if (available == lightningVisuals_.end()) {
		lightningVisuals_.push_back({});
		available = lightningVisuals_.end() - 1;
		available->visual = MakeVisual(Primitive::Box, {0.73f, 0.85f, 1.0f, 0.9f});
	}

	available->seconds = kLightningSeconds;
	available->transform = transform;
}

void EnemyReactions::Update(EnemyManager& manager, float deltaTime) {
	for (auto& bolt : lightningVisuals_) {
		bolt.seconds = std::max(0.0f, bolt.seconds - deltaTime);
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
		transform.scale = {2.0f * kSlowRadius, 2.0f * kSlowRadius, 1.0f};
		transform.rotate.x = std::numbers::pi_v<float> * 0.5f;
		transform.translate = field.center;
		DrawVisual(*field.visual, camera, transform);
	}

	for (const auto& bolt : lightningVisuals_) {
		if (bolt.seconds > 0.0f) {
			DrawVisual(*bolt.visual, camera, bolt.transform);
		}
	}

	common->SetBlendMode(previousBlendMode);
	common->DrawCommon();
}

void EnemyReactions::Clear() {
	DiscardPending();
	slowFields_ = {};
	nextSlowField_ = 0;
	lightningVisuals_.clear();
}

void EnemyReactions::DiscardPending() { pendingReactions_.clear(); }