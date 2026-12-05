#pragma once
#include "RigidBody.h"
class EnemyAttackCollision {


	public:

	int CheckCollisionWithPlayer(AABB enemyAttackAABB,AABB playerAABB,int damage);
	int CheckCollisionWithHouse(AABB enemyAttackAABB, AABB houseAABB,int damage);


};
