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
#include < cmath>
void tryEnemyFlinch(BaseEnemy* target) {
	if (!target->IsAttacking()) {
		target->Stun();
	}
};
void CollisionManager::GameSceneCollisions() {
	for (auto& enemy : enemyManager_->GetEnemies()) {
		if (!enemy->GetIsAlive() || enemy->IsDying() || enemy->GetHP() <= 0) {
			continue;
		}
		
		enemyCollision_.CheckCollisionWithPlayer(enemy.get(), player_);
		
		enemyCollision_.CheckCollisionWithHouse(enemy.get(), house_);

		const Attribute playerAttackAttribute = player_->GetCurrentAttribute();

		player_->Damage(enemyAttackCollision_.CheckCollisionWithPlayer(enemy->GetEnemyAabb(), player_->GetPlayerAabb(), 1));
		house_->Damage(enemyAttackCollision_.CheckCollisionWithHouse(enemy->GetEnemyAabb(), house_->GetHouseAabb(), 1));
	}
	enemyManager_->ResolveAttributeReactions();
	Vector3 hitEnemyPos{};
	bool didPlayerAttackHitEnemy = false;
	BaseEnemy* normalAttackHitEnemy = nullptr; 
	if (outDidPlayerAttackHitEnemy) {
		outDidPlayerAttackHitEnemy = didPlayerAttackHitEnemy;
	}
	if (outNormalAttackHitEnemy) {
		outNormalAttackHitEnemy = normalAttackHitEnemy;
	}

}