#define NOMINMAX
#include "Object/Characters/Enemy/EnemyManager.h"
#include "EnemyCollision.h"
#include "Object/Characters/Enemy/Base/BaseEnemy.h"
#include "Object/Player/Player.h"
#include "Object/House/House.h"

bool EnemyCollision::IsNormalAttackComboStep(int comboStep) { return comboStep >= 1 && comboStep <= 4; }

int EnemyCollision::CalculateAttributeReactionDamage(const Parameter& playerParameter) {
	const float reactionDamage = playerParameter.AttributeAffinity * 0.1f * playerParameter.Attack;
	return std::max(1, static_cast<int>(std::round(reactionDamage)));
}

void EnemyCollision::ApplyEnemyHit(BaseEnemy& enemy, EnemyManager& enemyManager, Player& player, Attribute attribute, int damage, bool isCritical) {
	const int reactionDamage = CalculateAttributeReactionDamage(player.GetCurrentCombatParameter());

	enemyManager.ApplyPlayerHit(enemy, damage, attribute, isCritical, reactionDamage, player.GetPosition());
}


void EnemyCollision::CheckCollisionWithPlayer(BaseEnemy* enemy, Player* player) {
	if (player->GetIsAlive() && RigidBody::isCollision(enemy->GetEnemyAabb(), player->GetPlayerAabb())) {
	Vector3 toEnemy = enemy->GetPosition() - player->GetPosition();
	toEnemy.y = 0.0f;
	if (Function::LengthSquared(toEnemy) < 0.0001f) {
		toEnemy = {1.0f, 0.0f, 0.0f};
	}
	Vector3 pushDir = Function::Normalize(toEnemy);
	float playerRadius = std::max(player->GetScale().x, player->GetScale().z);
	float enemyRadius = std::max(enemy->GetScale().x, enemy->GetScale().z);
		float minDistance = playerRadius + enemyRadius;
		Vector3 correctedPos = player->GetPosition() + pushDir * minDistance;
	correctedPos.y = enemy->GetPosition().y;
	enemy->SetPosition(correctedPos);
	enemy->SetEnemyAabb(RigidBody::MakeAABB(enemy->GetPosition(), enemy->GetScale() * 0.5f));
	}
}

void EnemyCollision::CheckCollisionWithHouse(BaseEnemy* enemy, House* house) {
	if (RigidBody::isCollision(enemy->GetEnemyAabb(), house->GetHouseAabb())) {
	
	Vector3 toEnemy = enemy->GetPosition() - house->GetPosition();
	toEnemy.y = 0.0f;
	if (Function::LengthSquared(toEnemy) < 0.0001f) {
		toEnemy = {1.0f, 0.0f, 0.0f};
	}
	Vector3 pushDir = Function::Normalize(toEnemy);
	float minDistance = house->GetScale().x + enemy->GetScale().x;
	Vector3 correctedPos = house->GetPosition() + pushDir * minDistance;
	correctedPos.y = enemy->GetPosition().y;
	enemy->SetPosition(correctedPos);
	enemy->SetEnemyAabb(RigidBody::MakeAABB(enemy->GetPosition(), enemy->GetScale() * 0.5f));
	}
}
void EnemyCollision::CheckCollisionWithPlayerAttack(BaseEnemy* enemy, Player* player) {
	if (player->GetIsAlive() && player->GetSword()->IsAttacking()) {
		bool hitSword = RigidBody::isCollision(player->GetSword()->GetSwordAabb(), enemy->GetEnemyAabb());

		if (hitSword && enemy->CanTakeDamage()) {
			didPlayerAttackHitEnemy = true;
			const int swordComboStep = player->GetSword()->GetComboStep();
			if (IsNormalAttackComboStep(swordComboStep)) {
				didNormalAttackHitEnemy = true;
				normalAttackHitEnemy = enemy;
				if (outHitEnemyPos) {
					*outHitEnemyPos = enemy->GetPosition();
				}
			}

			bool isCritical = false;
			const int damage = DamageMath::CalculatePlayerToEnemyDamage(
			    player->GetCurrentBaseParameter(), player->GetCurrentCombatParameter(), enemy->GetBaseParameter(), enemy->GetParameter(), player->GetCurrentAttribute(), &isCritical);
			ApplyEnemyHit(*enemy, enemyManager, *player, player->GetCurrentAttribute(), damage, isCritical);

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
		bool hitSkill = RigidBody::isCollision(skillAabb, enemy->GetEnemyAabb());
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
				if (!RigidBody::isCollision(RigidBody::MakeAABB(rainTransform.translate, rainDamageScale), enemy->GetEnemyAabb())) {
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
}