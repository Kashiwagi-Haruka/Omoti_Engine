#pragma once
#include "Engine/math/RigidBody.h"
#include "Vector3.h"
#include <string>
#include <vector>
#include "EnemyAttackCollision/EnemyAttackCollision.h"
#include "EnemyCollision/EnemyCollision.h"

class BaseEnemy;
class EnemyManager;
class House;
class Player;
class SpecialGaugeBallManager;

/// <summary>
/// 衝突判定の管理クラス
/// </summary>
class CollisionManager {

	EnemyAttackCollision enemyAttackCollision_;
	EnemyCollision enemyCollision_;	

	bool outDidPlayerAttackHitEnemy = false;
	BaseEnemy* outNormalAttackHitEnemy = nullptr;
	House* house_ = nullptr;
	Player* player_ = nullptr;
	SpecialGaugeBallManager* specialGaugeBallManager_ = nullptr;
	EnemyManager* enemyManager_ = nullptr;

public:

	/// <summary>
	/// ゲームシーンの衝突判定を処理する
	/// </summary>
	/// <returns></returns>
	void GameSceneCollisions();

	bool IsOutDidPlayerAttackHitEnemy() const { return outDidPlayerAttackHitEnemy; }
	BaseEnemy* GetOutNormalAttackHitEnemy() const { return outNormalAttackHitEnemy; }
};