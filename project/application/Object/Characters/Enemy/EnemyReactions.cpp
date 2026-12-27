#define NOMINMAX
#include "EnemyReactions.h"
#include "Function.h"
#include "EnemyManager.h"
#include "Object3d/Object3dCommon.h"
#include "Camera.h"
#include "TextureManager.h"
#include "ParticleManager.h"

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

constexpr char kThunderTexture[] = "Resources/2d/Effect/ThunderEffect.png";
constexpr char kIceFieldTexture[] = "Resources/2d/Effect/ImaginaryIceField.png";
constexpr float kHalfPi = std::numbers::pi_v<float> * 0.5f;
constexpr float kSlowParticleInterval = 0.12f;

enum class ReactionParticle : std::size_t {
	Explosion,
	Burn,
	Slow,
	FireQuantum,
	Spread,
	Melt,
};

struct ReactionParticleSettings {
	const char* group;
	const char* texture;
	unsigned count;
	float size;
	float spawnRadius;
	float lifetime;
	float speed;
};

constexpr std::array<ReactionParticleSettings, 6> kReactionParticles{
    {
     {"EnemyReaction.Explosion", "Resources/2d/Effect/Exprosion.png", 1, 5.0f, 0.0f, 0.35f, 0.0f},
     {"EnemyReaction.Burn", "Resources/2d/Effect/FireEffect.png", 4, 1.1f, 0.45f, 0.45f, 1.0f},
     {"EnemyReaction.Slow", "Resources/2d/Effect/ImaginaryIceEffect.png", 2, 0.9f, 0.35f, 0.18f, 0.45f},
     {"EnemyReaction.FireQuantum", "Resources/2d/Effect/FireQuantum.png", 8, 1.8f, 0.45f, 0.48f, 6.0f},
     {"EnemyReaction.Spread", "Resources/2d/Effect/WingEffect.png", 14, 1.15f, 0.5f, 0.65f, 9.0f},
     {"EnemyReaction.Melt", "Resources/2d/Effect/IceFireEffect.png", 6, 0.65f, 0.20f, 0.75f, 2.0f},
     }
};

void EmitReactionParticle(ReactionParticle kind, const Vector3& position) {
	constexpr float kSizeMultiplier = 2.0f;
	constexpr float kMinimumRiseSpeed = 0.75f;
	constexpr float kRiseSpeedRatio = 0.5f;

	const auto& effect = kReactionParticles[static_cast<std::size_t>(kind)];
	auto* particles = ParticleManager::GetInstance();
	TextureManager::GetInstance()->LoadTextureName(effect.texture);
	particles->CreateParticleGroupIfMissing(effect.group, effect.texture);

	const float size = effect.size * kSizeMultiplier;
	Transform transform{};
	transform.translate = position;
	transform.scale = {size, size, 1.0f};

	const float radius = effect.spawnRadius;
	const AABB area{
	    {-radius, -radius, -radius},
        {radius,  radius,  radius }
    };

	const float riseSpeed = std::max(kMinimumRiseSpeed, effect.speed * kRiseSpeedRatio);
	particles->Emit(
	    effect.group, transform, effect.count, {0.0f, 0.0f, 0.0f}, area, effect.lifetime, {1.0f, 1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 0.0f}, 2.0f * std::numbers::pi_v<float>, effect.speed,
	    riseSpeed);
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

			constexpr float kMeltSpawnHeight = 0.25f;
			const Vector3 meltOrigin{position.x, groundY + kMeltSpawnHeight, position.z};
			EmitReactionParticle(ReactionParticle::Melt, meltOrigin);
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
				ShowLightningStrike(ground);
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
			bolt.scale = {2.0f * kLineHalfWidth, kLineLength, 1.0f};
			bolt.rotate = {-kHalfPi, std::atan2(direction.x, direction.z), 0.0f};
			bolt.translate = origin + direction * (kLineLength * 0.5f);
			ShowVisual(VisualKind::LightningLine, bolt, {1.0f, 1.0f, 1.0f, 1.0f});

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
		if (previous == A::Wind || applied == A::Wind) {
			effect = AreaEffect::Spread;
		} else if (IsPair(previous, applied, A::Quantum, A::Thunder)) {
			effect = AreaEffect::QuantumThunder;
		} else if (IsPair(previous, applied, A::Fire, A::Quantum)) {
			effect = AreaEffect::Knockback;
			radius = kKnockbackRadius;
		} else if (IsPair(previous, applied, A::Fire, A::Thunder)) {
			effect = AreaEffect::FireBurst;
		} else {
			continue;
		}

		if (!claimEffect(sourceEffects, source, effect)) {
			continue;
		}

		switch (effect) {
		case AreaEffect::Spread:
			EmitReactionParticle(ReactionParticle::Spread, origin);
			break;
		case AreaEffect::QuantumThunder:
			ShowLightningStrike(ground);
			break;
		case AreaEffect::Knockback:
			EmitReactionParticle(ReactionParticle::FireQuantum, origin);
			break;
		case AreaEffect::FireBurst:
			EmitReactionParticle(ReactionParticle::Explosion, origin);
			break;
		default:
			break;
		}

		for (const auto& ownedEnemy : manager.GetEnemies()) {
			BaseEnemy& target = *ownedEnemy;
			if (&target == &source || !IsLiving(target) || !WithinRadius(target.GetPosition(), origin, radius) || !claimEffect(targetEffects, target, effect)) {
				continue;
			}

			switch (effect) {
			case AreaEffect::Spread:
				target.SetSpreadAttribute(previous == A::Wind ? applied : previous);
				break;
			case AreaEffect::QuantumThunder: {
				Vector3 targetGround = target.GetPosition();
				targetGround.y -= target.GetScale().y * 0.5f;
				ShowLightningStrike(targetGround);
				DealReactionDamage(manager, target, reaction.damage, applied, previous);
				break;
			}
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
		if (field.active && std::abs(field.center.y - center.y) <= 0.1f && WithinRadius(field.center, center, 0.1f)) {
			return;
		}
	}

	SlowField& field = slowFields_[nextSlowField_];
	field.center = center;
	field.active = true;
	nextSlowField_ = (nextSlowField_ + 1) % slowFields_.size();
}
EnemyReactions::TimedVisual::TimedVisual() = default;

EnemyReactions::TimedVisual::TimedVisual(EnemyReactions::TimedVisual&&) = default;

EnemyReactions::TimedVisual& EnemyReactions::TimedVisual::operator=(EnemyReactions::TimedVisual&&) = default;
void EnemyReactions::ShowVisual(VisualKind kind, const Transform& transform, const Vector4& color) {
	auto available = std::find_if(timedVisuals_.begin(), timedVisuals_.end(), [kind](const TimedVisual& entry) { return entry.seconds <= 0.0f && entry.kind == kind; });

	if (available == timedVisuals_.end()) {
		timedVisuals_.emplace_back();
		available = timedVisuals_.end() - 1;
		available->kind = kind;
	}

	available->seconds = kLightningSeconds;
	available->transform = transform;
	available->color = color;
}

void EnemyReactions::ShowGroundPulse(const Vector3& ground, float radius, const Vector4& color) {
	Transform pulse{};
	pulse.scale = {2.0f * radius, 2.0f * radius, 1.0f};
	pulse.rotate.x = kHalfPi;
	pulse.translate = {ground.x, ground.y + 0.08f, ground.z};
	ShowVisual(VisualKind::GroundPulse, pulse, color);
}

void EnemyReactions::ShowLightningStrike(const Vector3& ground) {
	Transform strike{};
	strike.scale = {3.2f, 8.0f, 1.0f};
	strike.translate = {ground.x, ground.y + 4.0f, ground.z};
	ShowVisual(VisualKind::LightningStrike, strike, {1.0f, 1.0f, 1.0f, 1.0f});
}

void EnemyReactions::DrawVisual(CameraVisuals& visuals, VisualKind kind, Camera* camera, const Transform& transform, const Vector4& color) {
	constexpr float kSizeMultiplier = 2.0f;

	auto& primitive = visuals[camera];
	if (!primitive) {
		auto shape = Primitive::Plane;
		const char* texture = kThunderTexture;

		if (kind == VisualKind::SlowField) {
			texture = kIceFieldTexture;
		} else if (kind == VisualKind::GroundPulse) {
			shape = Primitive::Circle;
			texture = kWhiteTexture;
		}

		primitive = std::make_unique<Primitive>();
		primitive->Initialize(shape, texture);
		primitive->SetEnableLighting(false);
	}

	Transform visualTransform = transform;
	visualTransform.scale.x *= kSizeMultiplier;
	visualTransform.scale.y *= kSizeMultiplier;

	const float halfLengthIncrease = (visualTransform.scale.y - transform.scale.y) * 0.5f;
	if (kind == VisualKind::LightningStrike) {
		visualTransform.translate.y += halfLengthIncrease;
	} else if (kind == VisualKind::LightningLine) {
		visualTransform.translate.x += std::sin(transform.rotate.y) * halfLengthIncrease;
		visualTransform.translate.z += std::cos(transform.rotate.y) * halfLengthIncrease;
	}

	primitive->SetCamera(camera);
	primitive->SetTransform(visualTransform);
	primitive->SetColor(color);
	primitive->Update();
	primitive->Draw();
}

void EnemyReactions::Update(EnemyManager& manager, float deltaTime) {
	slowEffect_.BeginUpdate(deltaTime);
	for (auto& entry : timedVisuals_) {
		entry.seconds = std::max(0.0f, entry.seconds - deltaTime);
	}

	slowParticleTimer_ -= deltaTime;
	const bool emitSlowParticles = slowParticleTimer_ <= 0.0f;
	if (emitSlowParticles) {
		slowParticleTimer_ = kSlowParticleInterval;
	}

	for (const auto& ownedEnemy : manager.GetEnemies()) {
		BaseEnemy& enemy = *ownedEnemy;
		if (!IsLiving(enemy)) {
			continue;
		}

		const Vector3 position = enemy.GetPosition();
		const float feetY = position.y - enemy.GetScale().y * 0.5f;
		const bool inField = std::any_of(slowFields_.begin(), slowFields_.end(), [&](const SlowField& field) {
			return field.active && std::abs(feetY - field.center.y) <= 1.0f && WithinRadius(position, field.center, kSlowRadius);
		});

		enemy.SetReactionMoveRate(inField ? kSlowRate : 1.0f);

		// 減速エフェクト
		if (inField) {
			slowEffect_.AddEnemy(position, enemy.GetScale());
		}

		if (inField && emitSlowParticles) {
			const Vector3 effectPosition{position.x, (position.y + feetY) * 0.5f, position.z};

			EmitReactionParticle(ReactionParticle::Slow, effectPosition);
		}

		const int ticks = enemy.AdvanceReactionBurn(deltaTime);
		for (int tick = 0; tick < ticks && IsLiving(enemy); ++tick) {
			DealReactionDamage(manager, enemy, enemy.GetReactionBurnDamage(), Attribute::Fire, Attribute::Imaginary);
		}

		if (ticks > 0) {
			EmitReactionParticle(ReactionParticle::Burn, position);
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

	for (auto& field : slowFields_) {
		if (!field.active) {
			continue;
		}

		Transform transform{};
		transform.scale = {2.0f * kSlowRadius, 2.0f * kSlowRadius, 1.0f};
		transform.rotate.x = kHalfPi;
		transform.translate = field.center;
		DrawVisual(field.visuals, VisualKind::SlowField, camera, transform, {1.0f, 1.0f, 1.0f, 0.85f});
	}

	const Matrix4x4 cameraWorld = Function::Inverse(camera->GetViewMatrix());
	for (auto& entry : timedVisuals_) {
		if (entry.seconds <= 0.0f) {
			continue;
		}

		const float remaining = entry.seconds / kLightningSeconds;
		Vector4 color = entry.color;
		color.w *= remaining;

		Transform transform = entry.transform;
		if (entry.kind == VisualKind::GroundPulse) {
			const float expansion = 1.0f - 0.30f * remaining;
			transform.scale.x *= expansion;
			transform.scale.y *= expansion;
		} else if (entry.kind == VisualKind::LightningStrike) {
			transform.rotate.y = std::atan2(-cameraWorld.m[0][2], cameraWorld.m[0][0]);
		}

		DrawVisual(entry.visuals, entry.kind, camera, transform, color);
	}

	auto* particles = ParticleManager::GetInstance();
	for (const auto& effect : kReactionParticles) {
		particles->Draw(effect.group, camera);
	}

	common->SetBlendMode(BlendMode::kBlendModeAlpha);
	common->DrawCommon(Object3dCommon::DrawCommonType::NoCullDepth);

	// 減速エフェクト
	slowEffect_.Draw(camera);

	common->SetBlendMode(previousBlendMode);
	common->DrawCommon();
}

void EnemyReactions::Clear() {
	DiscardPending();
	slowFields_ = {};
	nextSlowField_ = 0;
	timedVisuals_.clear();
	slowParticleTimer_ = 0.0f;
	slowEffect_.Clear();
}

void EnemyReactions::DiscardPending() { pendingReactions_.clear(); }