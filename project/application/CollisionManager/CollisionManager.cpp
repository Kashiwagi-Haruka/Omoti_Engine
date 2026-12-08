#define NOMINMAX
#include "CollisionManager.h"
#include "Function.h"
#include "Object/Boss/Boss.h"
#include "Object/Characters/Base/Attribute.h"
#include "Object/Characters/Enemy/EnemyManager.h"
#include "Object/Damage/DamageMath.h"
#include "Object/House/House.h"
#include "Object/Player/Player.h"
#include "Object/SpecialGaugeBall/SpecialGaugeBallManager.h"
#include "RigidBody.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {
bool IsNormalAttackComboStep(int comboStep) { return comboStep >= 1 && comboStep <= 4; }

int CalculateAttributeReactionDamage(const Parameter& playerParameter) {
	const float reactionDamage = playerParameter.AttributeAffinity * 0.1f * playerParameter.Attack;
	return std::max(1, static_cast<int>(std::round(reactionDamage)));
}

void ApplyEnemyHit(BaseEnemy& enemy, EnemyManager& enemyManager, Player& player, Attribute attribute, int damage, bool isCritical) {
	const int reactionDamage = CalculateAttributeReactionDamage(player.GetCurrentCombatParameter());

	enemyManager.ApplyPlayerHit(enemy, damage, attribute, isCritical, reactionDamage, player.GetPosition());
}

bool ApplyBossHit(Boss& boss, EnemyManager& enemyManager, Attribute attribute) {
	if (!boss.GetIsAlive()) {
		return false;
	}

	constexpr int kBossHitDamage = 1;
	Vector3 textPosition = boss.GetPosition();
	textPosition.y += boss.GetScale().y * 0.75f;

	boss.SetHPSubtract(kBossHitDamage);
	enemyManager.ShowDamageAt(textPosition, kBossHitDamage, attribute);
	return true;
}
} // namespace

bool CollisionManager::HandleGameSceneCollisions(
    Player& player, EnemyManager& enemyManager, House& house, Boss* boss, SpecialGaugeBallManager* specialGaugeBallManager, Vector3* outHitEnemyPos, bool* outDidPlayerAttackHitEnemy,
    BaseEnemy** outNormalAttackHitEnemy) {
	bool didNormalAttackHitEnemy = false;
	struct NormalAttackHit {
		BaseEnemy* enemy;
		Vector3 position;
	};
	std::vector<NormalAttackHit> normalAttackHits;
	bool didPlayerAttackHitEnemy = false;

	auto tryEnemyFlinch = [](BaseEnemy* target) {
		if (!target->IsAttacking()) {
			target->Stun();
		}
	};

	for (auto& enemy : enemyManager.GetEnemies()) {
		if (!enemy->GetIsAlive() || enemy->IsDying() || enemy->GetHP() <= 0) {
			continue;
		}

		Vector3 enemyPos = enemy->GetPosition();
		AABB enemyAabb = enemy->GetEnemyAabb();
		bool hitPlayerBody = player.GetIsAlive() && RigidBody::isCollision(enemyAabb, player.GetPlayerAabb());

		if (hitPlayerBody) {
			Vector3 toEnemy = enemyPos - player.GetPosition();
			toEnemy.y = 0.0f;
			if (Function::LengthSquared(toEnemy) < 0.0001f) {
				toEnemy = {1.0f, 0.0f, 0.0f};
			}
			Vector3 pushDir = Function::Normalize(toEnemy);
			Vector3 playerScale = player.GetScale();
			Vector3 enemyScale = enemy->GetScale();
			float playerRadius = std::max(playerScale.x, playerScale.z);
			float enemyRadius = std::max(enemyScale.x, enemyScale.z);
			float minDistance = playerRadius + enemyRadius;
			Vector3 correctedPos = player.GetPosition() + pushDir * minDistance;
			correctedPos.y = enemyPos.y;
			enemy->SetPosition(correctedPos);
			enemyPos = correctedPos;
			enemyAabb = RigidBody::MakeAABB(enemyPos, enemy->GetScale() * 0.5f);
		}

		bool hitHouseBody = RigidBody::isCollision(enemyAabb, house.GetHouseAabb());
		if (hitHouseBody) {
			Vector3 toEnemy = enemyPos - house.GetPosition();
			toEnemy.y = 0.0f;
			if (Function::LengthSquared(toEnemy) < 0.0001f) {
				toEnemy = {1.0f, 0.0f, 0.0f};
			}
			Vector3 pushDir = Function::Normalize(toEnemy);
			Vector3 houseScale = house.GetScale();
			Vector3 enemyScale = enemy->GetScale();
			float minDistance = houseScale.x + enemyScale.x;
			Vector3 correctedPos = house.GetPosition() + pushDir * minDistance;
			correctedPos.y = enemyPos.y;
			enemy->SetPosition(correctedPos);
			enemyPos = correctedPos;
			enemyAabb = RigidBody::MakeAABB(enemyPos, enemy->GetScale() * 0.5f);
		}

		const Attribute playerAttackAttribute = player.GetCurrentAttribute();

		if (player.GetIsAlive() && player.GetSword()->IsAttacking()) {
			Vector3 swordPos = player.GetSword()->GetPosition();
			float swordHit = player.GetSword()->GetHitSize();
			AABB swordAabb = RigidBody::MakeAABB(swordPos, {swordHit, swordHit, swordHit});
			bool hitSword = RigidBody::isCollision(swordAabb, enemyAabb);

			if (hitSword && enemy->CanTakeDamage()) {
				didPlayerAttackHitEnemy = true;
				const int swordComboStep = player.GetSword()->GetComboStep();
				if (IsNormalAttackComboStep(swordComboStep)) {
					didNormalAttackHitEnemy = true;
					normalAttackHits.push_back({enemy.get(), enemy->GetPosition()});
				}

				bool isCritical = false;
				const int damage = DamageMath::CalculatePlayerToEnemyDamage(
				    player.GetCurrentBaseParameter(), player.GetCurrentCombatParameter(), enemy->GetBaseParameter(), enemy->GetParameter(), playerAttackAttribute, &isCritical);
				ApplyEnemyHit(*enemy, enemyManager, player, playerAttackAttribute, damage, isCritical);

				if (specialGaugeBallManager) {
					specialGaugeBallManager->SpawnDrops(enemy->GetPosition(), 1);
				}
				if (swordComboStep == 4) {
					enemy->ApplyFinalComboBackStep();
				}
				enemy->TriggerDamageInvincibility();
				tryEnemyFlinch(enemy.get());
			}
		}

		if (player.GetIsAlive() && player.GetSkill() && player.GetSkill()->IsDamaging()) {
			AABB skillAabb = RigidBody::MakeAABB(player.GetSkill()->GetDamagePosition(), player.GetSkill()->GetDamageScale());
			bool hitSkill = RigidBody::isCollision(skillAabb, enemyAabb);
			int skillDamageId = player.GetSkill()->GetSkillDamageId();

			if (hitSkill && enemy->GetLastSkillDamageId() != skillDamageId) {
				didPlayerAttackHitEnemy = true;
				bool isCritical = false;
				const int damage = DamageMath::CalculatePlayerToEnemyDamage(
				    player.GetCurrentBaseParameter(), player.GetCurrentCombatParameter(), enemy->GetBaseParameter(), enemy->GetParameter(), playerAttackAttribute, &isCritical);
				ApplyEnemyHit(*enemy, enemyManager, player, playerAttackAttribute, damage, isCritical);

				if (specialGaugeBallManager) {
					specialGaugeBallManager->SpawnDrops(enemy->GetPosition(), 1);
				}
				enemy->SetLastSkillDamageId(skillDamageId);
				tryEnemyFlinch(enemy.get());
			}
		}

		if (player.GetIsAlive() && player.GetSpecial() && player.GetSpecial()->IsDamaging()) {
			const AABB specialAabb = RigidBody::MakeAABB(player.GetSpecial()->GetDamagePosition(), player.GetSpecial()->GetDamageScale());
			const int specialDamageId = player.GetSpecial()->GetDamageId();

			if (RigidBody::isCollision(specialAabb, enemyAabb) && enemy->GetLastSkillDamageId() != specialDamageId) {
				if (enemy->CanTakeDamage()) {
					didPlayerAttackHitEnemy = true;
					bool isCritical = false;
					const int damage = DamageMath::CalculatePlayerToEnemyDamage(
					    player.GetCurrentBaseParameter(), player.GetCurrentCombatParameter(), enemy->GetBaseParameter(), enemy->GetParameter(), playerAttackAttribute, &isCritical);
					ApplyEnemyHit(*enemy, enemyManager, player, playerAttackAttribute, damage, isCritical);

					if (specialGaugeBallManager) {
						specialGaugeBallManager->SpawnDrops(enemy->GetPosition(), 1);
					}
					enemy->SetLastSkillDamageId(specialDamageId);
					enemy->TriggerDamageInvincibility();
					tryEnemyFlinch(enemy.get());
				}
			}
		}

		if (player.GetIsAlive() && player.GetSpecial() && player.GetSpecial()->IsRainDamaging()) {
			const int rainDamageId = player.GetSpecial()->GetRainDamageId();
			if (enemy->GetLastSkillDamageId() != rainDamageId && enemy->CanTakeDamage()) {
				const Vector3 rainDamageScale = player.GetSpecial()->GetRainDamageScale();
				for (const Transform& rainTransform : player.GetSpecial()->GetRainDamageTransforms()) {
					if (!RigidBody::isCollision(RigidBody::MakeAABB(rainTransform.translate, rainDamageScale), enemyAabb)) {
						continue;
					}

					didPlayerAttackHitEnemy = true;
					bool isCritical = false;
					const int damage = DamageMath::CalculatePlayerToEnemyDamage(
					    player.GetCurrentBaseParameter(), player.GetCurrentCombatParameter(), enemy->GetBaseParameter(), enemy->GetParameter(), playerAttackAttribute, &isCritical);
					ApplyEnemyHit(*enemy, enemyManager, player, playerAttackAttribute, damage, isCritical);

					if (specialGaugeBallManager) {
						specialGaugeBallManager->SpawnDrops(enemy->GetPosition(), 1);
					}
					enemy->SetLastSkillDamageId(rainDamageId);
					enemy->TriggerDamageInvincibility();
					tryEnemyFlinch(enemy.get());
					break;
				}
			}
		}

		if (enemy->IsAttackHitActive()) {
			AABB enemyAttackAabb = RigidBody::MakeAABB(enemy->GetAttackPosition(), {enemy->GetAttackHitSize(), enemy->GetAttackHitSize(), enemy->GetAttackHitSize()});
			const bool hitPlayer = RigidBody::isCollision(enemyAttackAabb, player.GetPlayerAabb());
			const bool hitHouse = RigidBody::isCollision(enemyAttackAabb, house.GetHouseAabb());
			if ((hitPlayer || hitHouse) && enemy->ConsumeAttackHit()) {
				if (hitPlayer) {
					player.Damage(1);
				} else if (hitHouse) {
					house.Damage(1);
				}
			}
		}
	}

	if (boss && boss->GetIsAlive()) {
		AABB bossAabb = RigidBody::MakeAABB(boss->GetPosition(), boss->GetScale());

		if (player.GetIsAlive() && player.GetSword()->IsAttacking()) {
			Vector3 swordPos = player.GetSword()->GetPosition();
			float swordHit = player.GetSword()->GetHitSize();
			AABB swordAabb = RigidBody::MakeAABB(swordPos, {swordHit, swordHit, swordHit});
			bool hitSword = RigidBody::isCollision(swordAabb, bossAabb);

			if (hitSword && boss->CanTakeDamage() && ApplyBossHit(*boss, enemyManager, player.GetCurrentAttribute())) {
				didPlayerAttackHitEnemy = true;
				if (specialGaugeBallManager) {
					specialGaugeBallManager->SpawnDrops(boss->GetPosition(), 1);
				}
				boss->TriggerDamageInvincibility();
			}
		}

		if (player.GetIsAlive() && player.GetSkill() && player.GetSkill()->IsDamaging()) {
			AABB skillAabb = RigidBody::MakeAABB(player.GetSkill()->GetDamagePosition(), player.GetSkill()->GetDamageScale());
			bool hitSkill = RigidBody::isCollision(skillAabb, bossAabb);
			int skillDamageId = player.GetSkill()->GetSkillDamageId();

			if (hitSkill && boss->GetLastSkillDamageId() != skillDamageId && ApplyBossHit(*boss, enemyManager, player.GetCurrentAttribute())) {
				didPlayerAttackHitEnemy = true;
				if (specialGaugeBallManager) {
					specialGaugeBallManager->SpawnDrops(boss->GetPosition(), 1);
				}
				boss->SetLastSkillDamageId(skillDamageId);
			}
		}

		if (player.GetIsAlive() && player.GetSpecial() && player.GetSpecial()->IsDamaging()) {
			const AABB specialAabb = RigidBody::MakeAABB(player.GetSpecial()->GetDamagePosition(), player.GetSpecial()->GetDamageScale());
			const int specialDamageId = player.GetSpecial()->GetDamageId();

			if (RigidBody::isCollision(specialAabb, bossAabb) && boss->GetLastSkillDamageId() != specialDamageId && boss->CanTakeDamage() &&
			    ApplyBossHit(*boss, enemyManager, player.GetCurrentAttribute())) {
				didPlayerAttackHitEnemy = true;
				if (specialGaugeBallManager) {
					specialGaugeBallManager->SpawnDrops(boss->GetPosition(), 1);
				}
				boss->SetLastSkillDamageId(specialDamageId);
				boss->TriggerDamageInvincibility();
			}
		}

		if (player.GetIsAlive() && player.GetSpecial() && player.GetSpecial()->IsRainDamaging()) {
			const int rainDamageId = player.GetSpecial()->GetRainDamageId();
			if (boss->GetLastSkillDamageId() != rainDamageId && boss->CanTakeDamage()) {
				const Vector3 rainDamageScale = player.GetSpecial()->GetRainDamageScale();
				for (const Transform& rainTransform : player.GetSpecial()->GetRainDamageTransforms()) {
					if (!RigidBody::isCollision(RigidBody::MakeAABB(rainTransform.translate, rainDamageScale), bossAabb) || !ApplyBossHit(*boss, enemyManager, player.GetCurrentAttribute())) {
						continue;
					}

					didPlayerAttackHitEnemy = true;
					if (specialGaugeBallManager) {
						specialGaugeBallManager->SpawnDrops(boss->GetPosition(), 1);
					}
					boss->SetLastSkillDamageId(rainDamageId);
					boss->TriggerDamageInvincibility();
					break;
				}
			}
		}

		if (boss->IsAttackHitActive()) {
			AABB bossAttackAabb{};
			if (boss->IsChargeAttackHitActive()) {
				const Vector3 chargeHitSize = boss->GetChargeAttackHitSize();
				bossAttackAabb = RigidBody::MakeAABB(boss->GetPosition(), chargeHitSize);
			} else {
				const float hitSize = boss->GetAttackHitSize();
				bossAttackAabb = RigidBody::MakeAABB(boss->GetAttackPosition(), {hitSize, hitSize, hitSize});
			}

			const bool hitPlayer = RigidBody::isCollision(bossAttackAabb, player.GetPlayerAabb());
			const bool hitHouse = RigidBody::isCollision(bossAttackAabb, house.GetHouseAabb());
			if ((hitPlayer || hitHouse) && boss->ConsumeAttackHit()) {
				const int damage = boss->GetAttackDamage();
				if (hitPlayer) {
					player.Damage(damage);
				} else if (hitHouse) {
					house.Damage(damage);
				}
			}
		}
	}

	enemyManager.ResolveAttributeReactions();

	const NormalAttackHit* selectedHit = nullptr;
	if (!normalAttackHits.empty()) {
		Vector3 center{};
		for (const NormalAttackHit& hit : normalAttackHits) {
			center = center + hit.position;
		}
		center = center * (1.0f / static_cast<float>(normalAttackHits.size()));

		float nearestDistanceSq = 0.0f;
		for (const NormalAttackHit& hit : normalAttackHits) {
			if (!hit.enemy->GetIsAlive() || hit.enemy->IsDying() || hit.enemy->GetHP() <= 0) {
				continue;
			}

			Vector3 offset = hit.position - center;
			offset.y = 0.0f;
			const float distanceSq = Function::LengthSquared(offset);
			if (!selectedHit || distanceSq < nearestDistanceSq) {
				selectedHit = &hit;
				nearestDistanceSq = distanceSq;
			}
		}
	}

	if (outHitEnemyPos && !normalAttackHits.empty()) {
		*outHitEnemyPos = selectedHit ? selectedHit->position : normalAttackHits.back().position;
	}
	if (outDidPlayerAttackHitEnemy) {
		*outDidPlayerAttackHitEnemy = didPlayerAttackHitEnemy;
	}
	if (outNormalAttackHitEnemy) {
		*outNormalAttackHitEnemy = selectedHit ? selectedHit->enemy : nullptr;
	}
	return didNormalAttackHitEnemy;
}