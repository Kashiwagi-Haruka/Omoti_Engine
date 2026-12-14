#define NOMINMAX
#include "House.h"
#include "Function.h"
#include "Model/ModelManager.h"
#include "Object/House/HouseHP.h"
#include "Object3d/Object3dCommon.h"
#include <algorithm>

House::House() {}

void House::Initialize(Camera* camera) {

	// 家の初期化
	object_ = std::make_unique<Object3d>();
	object_->Initialize();
	object_->SetModel("house");
	object_->SetCamera(camera);
	object_->SetScale({1, 1, 1});

	position_ = {0.0f, 1.5f, 0.0f};
	object_->SetTranslate(position_);

	// HPの初期化
	hp_ = HouseHP::GetInstance()->GetMaxHP();
	HouseHP::GetInstance()->SetHP(hp_);

	// HPバーの初期化
	hpBar_ = std::make_unique<EnemyHPBar>();
	hpBar_->SetCamera(camera);

	hpBar_->Initialize("Resources/2d/HPBar/HouseHPBar.png");

	hpBar_->SetMaxHP(HouseHP::GetInstance()->GetMaxHP());
	hpBar_->SetHP(hp_);
	hpBar_->SetPosition(position_);
	hpBar_->SetVerticalOffset(1.0f);
	hpBar_->Update();

	// 当たり判定
	houseAabb_ = RigidBody::MakeAABB(position_, object_->GetTransform().scale * 0.5f);
}

void House::Damage(int amount) {

	hp_ = std::max(0, hp_ - amount);
	HouseHP::GetInstance()->SetHP(hp_);

	if (hpBar_) {
		hpBar_->SetHP(hp_);
	}
}

void House::Update(Camera* camera) {

	// 家の更新
	object_->SetCamera(camera);
	object_->SetTranslate(position_);
	object_->Update();

	// HPバーの更新
	if (hpBar_) {
		hpBar_->SetCamera(camera);
		hpBar_->SetMaxHP(HouseHP::GetInstance()->GetMaxHP());
		hpBar_->SetHP(hp_);
		hpBar_->SetPosition(position_);
		hpBar_->Update();
	}

	// 当たり判定の更新
	houseAabb_ = RigidBody::MakeAABB(position_, object_->GetTransform().scale * 0.5f);
}

void House::SetCamera(Camera* camera) {

	if (!object_ || !hpBar_) {
		return;
	}

	object_->SetCamera(camera);
	object_->UpdateCameraMatrices();

	Update(camera);
}

void House::Draw() {

	// 家の描画
	object_->Draw();

	// HPバーの描画
	if (hpBar_) {
		hpBar_->Draw();
	}
}