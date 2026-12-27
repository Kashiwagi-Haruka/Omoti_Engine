#include "PlayerParameters.h"
#include "Engine/Loadfile/JSON/JsonManager.h"

Parameters SetInit() {

	Parameters p{};

	JsonManager* jsonManager = JsonManager::GetInstance();
	const std::string filename = "Player/Player.json";

	if (!jsonManager->GetData(filename)) {
		jsonManager->LoadJson(filename);
	}

	// 移動
	p.accelationRate = jsonManager->GetValue<float>(filename, "Movement", "accelationRate", 0.1f);

	p.accelationMax = jsonManager->GetValue<float>(filename, "Movement", "accelationMax", 0.25f);

	p.decelerationRate = jsonManager->GetValue<float>(filename, "Movement", "decelerationRate", 0.15f);

	p.dashMagnification = jsonManager->GetValue<float>(filename, "Movement", "dashMagnification", 2.0f);

	// ジャンプ
	p.jumpPower = jsonManager->GetValue<float>(filename, "Jump", "jumpPower", 0.7f);

	p.jumpDuration = jsonManager->GetValue<float>(filename, "Jump", "jumpDuration", 0.5f);

	p.jumpTimerMax = jsonManager->GetValue<float>(filename, "Jump", "jumpTimerMax", 0.01f);

	p.gravity = jsonManager->GetValue<float>(filename, "Jump", "gravity", 0.049f);

	// ステータス
	p.hpMax_ = jsonManager->GetValue<int>(filename, "Status", "hpMax", 40);

	p.MaxLevel = jsonManager->GetValue<int>(filename, "Status", "maxLevel", 10);

	p.MaxEXP = jsonManager->GetValue<int>(filename, "Status", "maxExp", 200);

	// 弾
	p.bulletRadius = jsonManager->GetValue<float>(filename, "Bullet", "bulletRadius", 0.01f);

	// ゲーム中に変動する値
	p.HPUp = 0;
	p.AttuckUp = 0;
	p.SpeedUp = 0;
	p.AllowUp = 0;

	p.Level = 0;
	p.EXP = 0;

	return p;
}