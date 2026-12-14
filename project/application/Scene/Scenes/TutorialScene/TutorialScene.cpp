#define NOMINMAX
#include "TutorialScene.h"

#include "AudioManager/BGMManager/BGMManager.h"
#include "CameraController/CameraController.h"
#include "GameBase.h"
#include "Input.h"
#include "Menu/HelpDisplay/HelpDisplay.h"
#include "Menu/Pause/Pause.h"
#include "Object/Background/Sky.h"
#include "Object/Characters/Enemy/Adhesion/Adhesion.h"
#include "Object/Damage/Damage.h"
#include "Object/Damage/DamageMath.h"
#include "Object/Field/Field.h"
#include "Object/Load/GameLoad.h"
#include "Object/Player/Player.h"
#include "Object3d/Object3d.h"
#include "Object3d/Object3dCommon.h"
#include "PlayCommand/PlayCommand.h"
#include "RigidBody.h"
#include "SceneManager.h"
#include "Sprite.h"
#include "Sprite/SpriteCommon.h"
#include "Text/FreetypeManager/FreeTypeManager.h"
#include "TextureManager.h"
#include "TutorialUI/TutorialUI.h"
#include "UI/UIManager/UIManager.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace {

using Step = TutorialFlow::Step;
using TutorialInput = PlayCommand::TutorialInput;

constexpr float kPi = 3.14159265358979323846f;
constexpr float kAttributeIconDistance = 150.0f;
constexpr float kAttributeIconSize = 64.0f;
constexpr float kAttributeStickDeadZone = 0.45f;
constexpr BaseParameter kTrainingDummyBase{};
constexpr Parameter kTrainingDummyParameter{};

constexpr std::array<Attribute, 6> kAttributes{
    Attribute::Fire, Attribute::Ice, Attribute::Wind, Attribute::Thunder, Attribute::Imaginary, Attribute::Quantum,
};

constexpr std::array<const char*, 6> kAttributeTexturePaths{
    "attributeFire",    "attributeIce",       "attributeWind",
    "attributeThunder", "attributeImaginary", "attributeQuantum",
};

constexpr Vector3 kTrainingDummyPosition{-5.0f, 1.5f, 1.0f};
constexpr Vector3 kTrainingDummyScale{1.5f, 1.5f, 1.5f};

AABB MakeTrainingAabb(const Vector3& center, const Vector3& halfSize) {
	return {
	    {center.x - halfSize.x, center.y - halfSize.y, center.z - halfSize.z},
	    {center.x + halfSize.x, center.y + halfSize.y, center.z + halfSize.z},
	};
}

TutorialInput GetTutorialInput(Step step) {
	switch (step) {
	case Step::Attack:
		return TutorialInput::NormalAttack;
	case Step::Skill:
		return TutorialInput::Skill;
	case Step::Special:
		return TutorialInput::Special;
	case Step::AttributeAttack:
		return TutorialInput::AttributeAttack;
	case Step::Help:
		return TutorialInput::Help;
	default:
		return TutorialInput::MovementAndLook;
	}
}

} // namespace

TutorialScene::TutorialScene() = default;
TutorialScene::~TutorialScene() = default;

void TutorialScene::Initialize() {
	cameraController_ = std::make_unique<CameraController>();
	skyDome_ = std::make_unique<Sky>();
	player_ = std::make_unique<Player>();
	field_ = std::make_unique<Field>();
	tutorialUI_ = std::make_unique<TutorialUI>();
	pause_ = std::make_unique<Pause>();
	helpDisplay_ = std::make_unique<HelpDisplay>();
	uiManager_ = std::make_unique<UIManager>();

	cameraController_->Initialize();
	auto* camera = cameraController_->GetCamera();
	Object3dCommon::GetInstance()->SetDefaultCamera(camera);

	skyDome_->Initialize(camera);
	player_->Initialize(camera);
	player_->SetCharacterType("Sizuku");

	// チュートリアル限定でスキルCTを4分の1にする
	player_->SetSkillCooldownMultiplier(0.25f);

	field_->Initialize(camera);

	const Transform trainingDummyTransform{
	    .scale = kTrainingDummyScale,
	    .rotate = {0.0f, 0.0f, 0.0f},
	    .translate = kTrainingDummyPosition,
	};

	trainingDummy_ = std::make_unique<Object3d>();
	trainingDummy_->Initialize();
	trainingDummy_->SetModel("Enemy");
	trainingDummy_->SetCamera(camera);
	trainingDummy_->SetTransform(trainingDummyTransform);
	trainingDummy_->Update();

	trainingAdhesion_ = std::make_unique<Adhesion>();
	trainingAdhesion_->Initialize();
	trainingAdhesion_->SetTransform(trainingDummyTransform);
	trainingAdhesion_->SetCamera(camera);

	trainingDamage_ = std::make_unique<Damage>();
	trainingDamage_->Initialize(camera);
	trainingDamage_->SetPosition({
	    kTrainingDummyPosition.x,
	    kTrainingDummyPosition.y + 3.0f,
	    kTrainingDummyPosition.z,
	});

	tutorialUI_->Initialize();
	pause_->Initialize();
	uiManager_->Initialize();

	const Vector2 guideSize{580.0f, 260.0f};
	const Vector2 guidePosition{
	    GameBase::GetInstance()->GetScreenWidth() - 600.0f,
	    120.0f,
	};
	constexpr float kGuideWindowPadding = 16.0f;
	constexpr float kGuideTextOffsetX = 30.0f;

	const auto guideWindowHandle = GameLoad::GetInstance()->GetTextureHandle("tutorialWindow");

	guideWindowSprite_ = std::make_unique<Sprite>();
	guideWindowSprite_->Initialize(guideWindowHandle);
	guideWindowSprite_->SetAnchorPoint({0.0f, 0.0f});
	guideWindowSprite_->SetPosition({
	    guidePosition.x - kGuideWindowPadding,
	    guidePosition.y - kGuideWindowPadding,
	});
	guideWindowSprite_->SetScale({
	    guideSize.x + 2.0f * kGuideWindowPadding,
	    guideSize.y + 2.0f * kGuideWindowPadding,
	});
	guideWindowSprite_->Update();

	const auto fontHandle = FreeTypeManager::CreateFace("Resources/Font/irohakakuC-Medium.ttf", 0);
	FreeTypeManager::SetPixelSizes(fontHandle, 24, 24);
	progressWindow_.Initialize(fontHandle);

	guideText_.Initialize(fontHandle);
	guideText_.SetSize(guideSize);
	guideText_.SetPosition({
	    guidePosition.x + kGuideTextOffsetX,
	    guidePosition.y + 60.0f,
	});
	guideText_.SetAlign(TextAlign::Left);
	guideText_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

	InitializeAttributeMenu();

	wasSkipKeyHeld_ = false;
	isAttributeMenuOpen_ = false;
	skipHoldTimer_ = 0.0f;
	displayedGuide_.clear();
	useGamepadGuide_ = false;
	hasHoveredAttribute_ = false;

	activeSwordComboStep_ = 0;
	swordAttackHit_ = false;
	lastSkillDamageId_.reset();
	lastSpecialDamageId_.reset();
	lastRainDamageId_.reset();

	TutorialFrame frame;
	frame.attribute = player_->GetCurrentAttribute();
	tutorialFlow_.Reset(frame);
	PlayCommand::GetInstance()->SetTutorialInput(GetTutorialInput(tutorialFlow_.CurrentStep()));

	UpdateGuide(frame);
	tutorialUI_->Update(tutorialFlow_.Progress(), 0.0f, -1, false);

	auto* input = Input::GetInstance();
	input->SetIsCursorStability(true);
	input->SetIsCursorVisible(false);
}

void TutorialScene::InitializeAttributeMenu() {
	attributeSelectionMarker_ = std::make_unique<Sprite>();
	attributeSelectionMarker_->Initialize(GameLoad::GetInstance()->GetTextureHandle("attributeSelectionMarker"));
	attributeSelectionMarker_->SetAnchorPoint({0.5f, 0.5f});
	const float markerSize = kAttributeIconSize * 1.5f;
	attributeSelectionMarker_->SetScale({markerSize, markerSize});

	const Vector2 center{
	    GameBase::GetInstance()->GetScreenWidth() * 0.5f,
	    GameBase::GetInstance()->GetScreenHeight() * 0.5f,
	};

	for (int i = 0; i < kAttributeCount; ++i) {
		const auto handle = GameLoad::GetInstance()->GetTextureHandle(kAttributeTexturePaths[i]);

		auto& sprite = attributeSprites_[i];
		sprite = std::make_unique<Sprite>();
		sprite->Initialize(handle);

		const float angle = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(kAttributeCount);
		sprite->SetPosition({
		    center.x + std::sin(angle) * kAttributeIconDistance,
		    center.y - std::cos(angle) * kAttributeIconDistance,
		});
		sprite->SetAnchorPoint({0.5f, 0.5f});
		sprite->SetScale({kAttributeIconSize, kAttributeIconSize});
		sprite->Update();
	}
}

void TutorialScene::UpdateTrainingDummy(bool normalAttackStarted) {
	const AABB dummyBounds = MakeTrainingAabb(kTrainingDummyPosition, kTrainingDummyScale);
	const auto overlapsDummy = [&dummyBounds](const Vector3& center, const Vector3& halfSize) { return RigidBody::isCollision(MakeTrainingAabb(center, halfSize), dummyBounds); };

	auto* sword = player_->GetSword();
	auto* skill = player_->GetSkill();
	auto* special = player_->GetSpecial();

	const bool swordActive = sword->IsAttacking();
	const int comboStep = swordActive ? sword->GetComboStep() : 0;
	if (!swordActive || comboStep != activeSwordComboStep_ || normalAttackStarted) {
		swordAttackHit_ = false;
	}
	activeSwordComboStep_ = comboStep;

	const float swordHalfSize = sword->GetHitSize();
	const bool swordHit = swordActive && overlapsDummy(sword->GetPosition(), {swordHalfSize, swordHalfSize, swordHalfSize});
	const bool skillHit = skill->IsDamaging() && overlapsDummy(skill->GetDamagePosition(), skill->GetDamageScale());
	const bool specialHit = special->IsDamaging() && overlapsDummy(special->GetDamagePosition(), special->GetDamageScale());

	bool rainHit = false;
	if (special->IsRainDamaging()) {
		const Vector3 rainHalfSize = special->GetRainDamageScale();
		for (const auto& rain : special->GetRainDamageTransforms()) {
			if (overlapsDummy(rain.translate, rainHalfSize)) {
				rainHit = true;
				break;
			}
		}
	}

	bool newHit = swordHit && !swordAttackHit_;
	swordAttackHit_ = swordAttackHit_ || swordHit;

	if (skillHit && lastSkillDamageId_ != skill->GetSkillDamageId()) {
		lastSkillDamageId_ = skill->GetSkillDamageId();
		newHit = true;
	}
	if (specialHit && lastSpecialDamageId_ != special->GetDamageId()) {
		lastSpecialDamageId_ = special->GetDamageId();
		newHit = true;
	}
	if (rainHit && lastRainDamageId_ != special->GetRainDamageId()) {
		lastRainDamageId_ = special->GetRainDamageId();
		newHit = true;
	}

	if (newHit) {
		ShowTrainingHit();
	}

	const bool overlapping = swordHit || skillHit || specialHit || rainHit;
	trainingDummy_->SetColor(overlapping ? Vector4{1.0f, 0.35f, 0.35f, 1.0f} : Vector4{1.0f, 1.0f, 1.0f, 1.0f});
	trainingDummy_->Update();
}

void TutorialScene::ShowTrainingHit() {
	const Attribute attribute = player_->GetCurrentAttribute();
	bool isCritical = false;
	const int damage =
	    DamageMath::CalculatePlayerToEnemyDamage(player_->GetCurrentBaseParameter(), player_->GetCurrentCombatParameter(), kTrainingDummyBase, kTrainingDummyParameter, attribute, &isCritical);

	trainingAdhesion_->AddAttribute(attribute);
	trainingDamage_->SetAttribute(attribute);
	trainingDamage_->SetIsCritical(isCritical);
	trainingDamage_->SetDamageValue(damage);
}

std::optional<int> TutorialScene::FindHoveredAttributeIndex() const {
	auto* input = Input::GetInstance();
	if (!useGamepadGuide_) {
		const Vector2 mousePosition{input->GetMouseX(), input->GetMouseY()};
		const float halfSize = kAttributeIconSize * 0.5f;
		for (int i = 0; i < kAttributeCount; ++i) {
			const auto iconPosition = attributeSprites_[i]->GetPosition();
			if (std::abs(mousePosition.x - iconPosition.x) <= halfSize && std::abs(mousePosition.y - iconPosition.y) <= halfSize) {
				return i;
			}
		}
		return std::nullopt;
	}

	const auto stick = input->GetJoyStickLXY();
	const float stickLengthSquared = stick.x * stick.x + stick.y * stick.y;
	if (stickLengthSquared < kAttributeStickDeadZone * kAttributeStickDeadZone) {
		return std::nullopt;
	}

	float angle = std::atan2(stick.x, stick.y);
	if (angle < 0.0f) {
		angle += 2.0f * kPi;
	}

	const float sector = 2.0f * kPi / static_cast<float>(kAttributeCount);
	return static_cast<int>((angle + sector * 0.5f) / sector) % kAttributeCount;
}

bool TutorialScene::UpdateAttributeMenu(bool wasOpen) {
	if (pause_->IsPause() || tutorialFlow_.CurrentStep() != Step::AttributeChange || !player_->IsSizuku() || (!wasOpen && !isAttributeMenuOpen_)) {
		return false;
	}

	const auto hoveredIndex = FindHoveredAttributeIndex();
	const Attribute currentAttribute = player_->GetCurrentAttribute();

	if (!isAttributeMenuOpen_) {
		if (!hoveredIndex || kAttributes[*hoveredIndex] == currentAttribute) {
			return false;
		}

		player_->SetCurrentAttribute(kAttributes[*hoveredIndex]);
		return player_->GetCurrentAttribute() == kAttributes[*hoveredIndex];
	}

	hasHoveredAttribute_ = hoveredIndex.has_value();
	if (hoveredIndex) {
		attributeSelectionMarker_->SetPosition(attributeSprites_[*hoveredIndex]->GetPosition());
		attributeSelectionMarker_->Update();
	}

	for (int i = 0; i < kAttributeCount; ++i) {
		const bool hovered = hoveredIndex && *hoveredIndex == i;
		const bool equipped = kAttributes[i] == currentAttribute;
		const float size = hovered ? kAttributeIconSize * 1.25f : kAttributeIconSize;

		auto& sprite = attributeSprites_[i];
		sprite->SetScale({size, size});
		sprite->SetColor(hovered || equipped ? Vector4{1.0f, 1.0f, 1.0f, 1.0f} : Vector4{0.65f, 0.65f, 0.65f, 0.85f});
		sprite->Update();
	}

	return false;
}

void TutorialScene::UpdateGuideInputDevice() {
	auto* input = Input::GetInstance();
	constexpr std::array keyboardKeys{
	    DIK_W, DIK_A, DIK_S, DIK_D, DIK_E, DIK_Q, DIK_Y, DIK_H, DIK_ESCAPE, DIK_P,
	};
	for (const auto key : keyboardKeys) {
		if (input->TriggerKey(key)) {
			useGamepadGuide_ = false;
			return;
		}
	}
	if (input->PushKey(DIK_Y) || input->TriggerMouseButton(Input::MouseButton::kLeft)) {
		useGamepadGuide_ = false;
		return;
	}

	using PadButton = Input::PadButton;
	for (int i = 0; i < static_cast<int>(PadButton::kMaxButtons); ++i) {
		if (input->TriggerButton(static_cast<PadButton>(i))) {
			useGamepadGuide_ = true;
			return;
		}
	}
	if (input->PushLeftTrigger() || input->TriggerRightTrigger()) {
		useGamepadGuide_ = true;
		return;
	}

	const Vector2 left = input->GetJoyStickLXY();
	const Vector2 right = input->GetJoyStickRXY();
	constexpr float deadZoneSq = kAttributeStickDeadZone * kAttributeStickDeadZone;
	if (left.x * left.x + left.y * left.y >= deadZoneSq || right.x * right.x + right.y * right.y >= deadZoneSq) {
		useGamepadGuide_ = true;
		return;
	}

	const Vector2 mouse = input->GetMouseMove();
	if (std::abs(mouse.x) >= 2.0f || std::abs(mouse.y) >= 2.0f || input->GetMouseWheelDelta() != 0.0f) {
		useGamepadGuide_ = false;
	}
}

void TutorialScene::UpdateGuide(const TutorialFrame& frame) {
	progressWindow_.Update(tutorialFlow_.CurrentStep(), tutorialFlow_.CurrentStepProgress(), tutorialFlow_.MoveProgress(), tutorialFlow_.LookProgress());

	std::u32string text = tutorialFlow_.Guide(frame);
	if (frame.isPaused) {
		text += frame.useGamepadGuide ? U"\nポーズ中：STARTで再開" : U"\nポーズ中：EscまたはPで再開";
	}
	if (!frame.useGamepadGuide) {
		text += U"\nPを1秒長押しでスキップ";
	}

	if (text != displayedGuide_) {
		displayedGuide_ = text;
		guideText_.SetString(text);
		guideText_.UpdateLayout(false);
	}

	guideText_.Update(false);
}

void TutorialScene::Update() {
	auto* input = Input::GetInstance();
	auto* command = PlayCommand::GetInstance();
	const float deltaTime = GameBase::GetInstance()->GetDeltaTime();
	const Step step = tutorialFlow_.CurrentStep();

	BGMManager::GetInstance()->Play(BGMManager::BGMType::Tutorial);
	command->SetTutorialInput(GetTutorialInput(step));
	UpdateGuideInputDevice();

	const bool skipKeyHeld = input->PushKey(DIK_P);
	const bool shortPausePress = !skipKeyHeld && wasSkipKeyHeld_ && skipHoldTimer_ < kSkipHoldDuration;

	if (skipKeyHeld) {
		skipHoldTimer_ += deltaTime;
		if (skipHoldTimer_ >= kSkipHoldDuration) {
			command->SetTutorialInput(TutorialInput::Unrestricted);
			SceneManager::GetInstance()->ChangeScene("Game");
			return;
		}
	} else {
		skipHoldTimer_ = 0.0f;
	}
	wasSkipKeyHeld_ = skipKeyHeld;

	TutorialFrame frame;
	frame.deltaTime = deltaTime;
	frame.useGamepadGuide = useGamepadGuide_;

	const bool helpWasOpen = helpDisplay_->IsOpen();
	if (helpWasOpen) {
		if (command->GetHelpDisplay() || command->GetESCAPE()) {
			helpDisplay_->Close();
		} else {
			helpDisplay_->Update();
		}

		frame.helpClosed = !helpDisplay_->IsOpen();
		if (frame.helpClosed) {
			input->SetIsCursorStability(true);
			input->SetIsCursorVisible(false);
		}
	} else if (step == Step::Help && command->GetHelpDisplay()) {
		helpDisplay_->Open();
	}

	// ヘルプを閉じた入力が、ゲーム側の操作へ流れないようにする。
	const bool handlingHelp = helpWasOpen || helpDisplay_->IsOpen();

	const bool pauseWasOpen = pause_->IsPause();
	if (!handlingHelp && step == Step::Pause) {
		if (pauseWasOpen) {
			if (shortPausePress) {
				pause_->End();
			}

			pause_->Update();
			if (pause_->IsTitleBack()) {
				command->SetTutorialInput(TutorialInput::Unrestricted);
				SceneManager::GetInstance()->ChangeScene("Title");
				return;
			}
		} else if (shortPausePress || command->GetPause()) {
			pause_->Start();
		}
	}

	frame.isPaused = pause_->IsPause();
	const bool handlingPause = pauseWasOpen || frame.isPaused;
	const bool wasAttributeMenuOpen = isAttributeMenuOpen_;
	isAttributeMenuOpen_ = !handlingHelp && !handlingPause && step == Step::AttributeChange && player_->CanChangeAttribute() && (input->PushKey(DIK_Y) || input->PushLeftTrigger());

	if (!handlingHelp && !handlingPause) {
		// カーソルを固定する前に、キーを離した位置で属性を確定する。
		frame.attributeChangeConfirmed = UpdateAttributeMenu(wasAttributeMenuOpen);
		input->SetIsCursorStability(!isAttributeMenuOpen_);
		input->SetIsCursorVisible(isAttributeMenuOpen_);

		const bool canControlPlayer = !isAttributeMenuOpen_ && !wasAttributeMenuOpen;
		if (canControlPlayer) {
			cameraController_->SetPlayerPos(player_->GetPosition());
			cameraController_->Update();
		}

		auto* camera = cameraController_->GetCamera();
		player_->SetCamera(camera);
		skyDome_->SetCamera(camera);
		field_->SetCamera(camera);
		trainingDummy_->SetCamera(camera);
		trainingAdhesion_->SetCamera(camera);
		trainingDamage_->SetCamera(camera);

		skyDome_->Update();
		field_->Update();

		if (canControlPlayer) {
			const bool wasSkillAttacking = player_->GetIsSkillAttack();
			const bool wasSpecialAttacking = player_->GetIsSpecialAttack();

			player_->Update();
			frame.normalAttackStarted = player_->DidStartNormalAttack();
			frame.skillStarted = !wasSkillAttacking && player_->GetIsSkillAttack();
			frame.specialStarted = !wasSpecialAttacking && player_->GetIsSpecialAttack();

			UpdateTrainingDummy(frame.normalAttackStarted);

			const auto leftStick = input->GetJoyStickLXY();
			frame.moving = command->GetMOVE_FRONT() || command->GetMOVE_BACK() || command->GetMOVE_LEFT() || command->GetMOVE_RIGHT() || leftStick.x != 0.0f || leftStick.y != 0.0f;

			const auto mouse = input->GetMouseMove();
			const auto rightStick = input->GetJoyStickRXY();
			frame.looking = mouse.x != 0.0f || mouse.y != 0.0f || rightStick.x != 0.0f || rightStick.y != 0.0f;
		} else {
			trainingDummy_->Update();
		}

		trainingAdhesion_->Update();
		trainingDamage_->Update();
	}

	frame.attribute = player_->GetCurrentAttribute();
	frame.specialOnCooldown = player_->GetSpecialAttackCooldownRemaining() > 0.0f;
	tutorialFlow_.Update(frame);

	if (tutorialFlow_.IsFinished()) {
		command->SetTutorialInput(TutorialInput::Unrestricted);
		SceneManager::GetInstance()->ChangeScene("Game");
		return;
	}

	command->SetTutorialInput(GetTutorialInput(tutorialFlow_.CurrentStep()));

	const float skipProgress = std::clamp(skipHoldTimer_ / kSkipHoldDuration, 0.0f, 1.0f);
	tutorialUI_->Update(tutorialFlow_.Progress(), skipProgress, -1, skipHoldTimer_ > 0.0f);

UpdateGuide(frame);

	if (!helpDisplay_->IsOpen() && !frame.isPaused) {

		// スキルのクールタイム表示
		uiManager_->SetSkillAttackCooldown(player_->GetSkillAttackCooldownRemaining());

		// 必殺技のクールタイム表示
		uiManager_->SetSpecialAttackCooldown(player_->GetSpecialAttackCooldownRemaining());

		uiManager_->Update();
	}
}

void TutorialScene::Draw() {
	if (helpDisplay_->IsOpen()) {
		helpDisplay_->Draw();
		return;
	}

	if (pause_->IsPause()) {
		pause_->Draw();
		return;
	}

	Object3dCommon::GetInstance()->DrawCommon();

	skyDome_->Draw();
	field_->Draw();
	trainingDummy_->Draw();
	player_->Draw();
	trainingAdhesion_->Draw();
	trainingDamage_->Draw();

	SpriteCommon::GetInstance()->DrawCommon();

	tutorialUI_->Draw();
	guideWindowSprite_->Draw();
	progressWindow_.DrawBackground();

	if (isAttributeMenuOpen_) {
		if (hasHoveredAttribute_) {
			attributeSelectionMarker_->Draw();
		}
		for (const auto& sprite : attributeSprites_) {
			sprite->Draw();
		}
	}

	uiManager_->Draw();
	guideText_.Draw();
	progressWindow_.DrawText();
}

void TutorialScene::Finalize() {
	PlayCommand::GetInstance()->SetTutorialInput(TutorialInput::Unrestricted);

	if (helpDisplay_) {
		helpDisplay_->Finalize();
	}

	auto* input = Input::GetInstance();
	input->SetIsCursorStability(false);
	input->SetIsCursorVisible(true);
}