#include "EnemyAttackCollision.h"
#include "RigidBody.h"
int EnemyAttackCollision::CheckCollisionWithPlayer(AABB enemyAttackAABB, AABB playerAABB,int damage) {
	if(RigidBody::isCollision(enemyAttackAABB, playerAABB)){
		return damage;
	}
	return 0;
}

int EnemyAttackCollision::CheckCollisionWithHouse(AABB enemyAttackAABB, AABB houseAABB,int damage) {
	if(RigidBody::isCollision(enemyAttackAABB, houseAABB)){

		return damage;
		
	}
	return 0;
}