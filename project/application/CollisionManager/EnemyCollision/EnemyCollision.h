#pragma once

class BaseEnemy;
class Player;
class House;
class EnemyCollision {

	bool IsNormalAttackComboStep(int comboStep);

	int CalculateAttributeReactionDamage(const Parameter& playerParameter);

	void ApplyEnemyHit(BaseEnemy& enemy, EnemyManager& enemyManager, Player& player, Attribute attribute, int damage, bool isCritical);

	public:

	void CheckCollisionWithPlayer(BaseEnemy* enemy, Player* player);
	void CheckCollisionWithHouse(BaseEnemy* enemy, House* house);
	void CheckCollisionWithPlayerAttack(BaseEnemy* enemy, Player* player);

};
