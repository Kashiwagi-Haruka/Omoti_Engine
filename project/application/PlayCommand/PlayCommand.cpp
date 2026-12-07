#include "PlayCommand.h"
#include "Input.h"

std::unique_ptr<PlayCommand> PlayCommand::instance_ = nullptr;

PlayCommand* PlayCommand::GetInstance() {
	if (!instance_) {
		instance_ = std::make_unique<PlayCommand>();
	}
	return instance_.get();
}

void PlayCommand::Finalize() { instance_.reset(); }

bool PlayCommand::AllowsNormalAttack() const {
	return tutorialInput_ == TutorialInput::Unrestricted || tutorialInput_ == TutorialInput::NormalAttack || tutorialInput_ == TutorialInput::AttributeAttack;
}

bool PlayCommand::GetMOVE_FRONT() const { return Input::GetInstance()->PushKey(DIK_W); }

bool PlayCommand::GetMOVE_BACK() const { return Input::GetInstance()->PushKey(DIK_S); }

bool PlayCommand::GetMOVE_LEFT() const { return Input::GetInstance()->PushKey(DIK_A); }

bool PlayCommand::GetMOVE_RIGHT() const { return Input::GetInstance()->PushKey(DIK_D); }

bool PlayCommand::GetJUMP() const {
	if (tutorialInput_ != TutorialInput::Unrestricted) {
		return false;
	}

	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_SPACE) || input->TriggerButton(Input::PadButton::kButtonA);
}

bool PlayCommand::GetDASH() const {
	if (tutorialInput_ != TutorialInput::Unrestricted) {
		return false;
	}

	auto* input = Input::GetInstance();
	return input->PushMouseButton(Input::MouseButton::kRight) || input->PushRightTrigger();
}

bool PlayCommand::GetDASH_TRIGGER() const {
	if (tutorialInput_ != TutorialInput::Unrestricted) {
		return false;
	}

	auto* input = Input::GetInstance();
	return input->TriggerMouseButton(Input::MouseButton::kRight) || input->TriggerRightTrigger();
}

bool PlayCommand::GetNORMAL_ATTACK_PUSH() const {
	if (!AllowsNormalAttack()) {
		return false;
	}

	auto* input = Input::GetInstance();
	return input->PushMouseButton(Input::MouseButton::kLeft) || input->PushButton(Input::PadButton::kButtonX);
}

bool PlayCommand::GetNORMAL_ATTACK_TRIGGER() const {
	if (!AllowsNormalAttack()) {
		return false;
	}

	auto* input = Input::GetInstance();
	return input->TriggerMouseButton(Input::MouseButton::kLeft) || input->TriggerButton(Input::PadButton::kButtonX);
}

bool PlayCommand::GetNORMAL_ATTACK_RELEASE() const {
	if (!AllowsNormalAttack()) {
		return false;
	}

	auto* input = Input::GetInstance();
	return input->ReleaseMouseButton(Input::MouseButton::kLeft) || input->ReleaseButton(Input::PadButton::kButtonX);
}

bool PlayCommand::GetSKILL_ATTACK() const {
	if (tutorialInput_ != TutorialInput::Unrestricted && tutorialInput_ != TutorialInput::Skill && tutorialInput_ != TutorialInput::AttributeAttack) {
		return false;
	}

	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_E) || input->TriggerButton(Input::PadButton::kButtonRightShoulder);
}

bool PlayCommand::GetSPECIAL_ATTACK() const {
	if (tutorialInput_ != TutorialInput::Unrestricted && tutorialInput_ != TutorialInput::Special && tutorialInput_ != TutorialInput::AttributeAttack) {
		return false;
	}

	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_Q) || input->TriggerButton(Input::PadButton::kButtonY);
}

bool PlayCommand::GetDESIDE() const {
	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_SPACE) || input->TriggerButton(Input::PadButton::kButtonA);
}

bool PlayCommand::GetESCAPE() const {
	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_ESCAPE) || input->TriggerButton(Input::PadButton::kButtonB);
}

bool PlayCommand::GetCURSOR_DISPLAY() const {
	if (tutorialInput_ != TutorialInput::Unrestricted) {
		return false;
	}

	auto* input = Input::GetInstance();
	return input->PushKey(DIK_LALT) || input->PushKey(DIK_RALT);
}

bool PlayCommand::GetPause() const {
	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_ESCAPE) || input->TriggerButton(Input::PadButton::kButtonStart);
}

bool PlayCommand::GetCharacterChange1() const {
	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_1) || input->TriggerButton(Input::PadButton::kButtonUp);
}

bool PlayCommand::GetCharacterChange2() const {
	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_2) || input->TriggerButton(Input::PadButton::kButtonRight);
}

bool PlayCommand::GetCharacterChange3() const {
	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_3) || input->TriggerButton(Input::PadButton::kButtonDown);
}

bool PlayCommand::GetCharacterChange4() const {
	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_4) || input->TriggerButton(Input::PadButton::kButtonLeft);
}

bool PlayCommand::GetTeamSelectDisplay() const {
	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_L) || (input->ReleaseButton(Input::PadButton::kButtonLeftShoulder) && input->IsJoyStickSelectDirectionL(Input::JoyconStickDirection::UP));
}

bool PlayCommand::GetCharacterDisplay() const {
	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_C) || (input->ReleaseButton(Input::PadButton::kButtonLeftShoulder) && input->IsJoyStickSelectDirectionL(Input::JoyconStickDirection::UPRIGHT));
}

bool PlayCommand::GetPadMenuOpen() const {
	if (tutorialInput_ != TutorialInput::Unrestricted && tutorialInput_ != TutorialInput::Help) {
		return false;
	}

	return Input::GetInstance()->PushButton(Input::PadButton::kButtonLeftShoulder);
}

bool PlayCommand::GetUpUI() const {
	auto* input = Input::GetInstance();
	return input->TriggerButton(Input::PadButton::kButtonUp) || input->TriggerKey(DIK_W) || input->TriggerKey(DIK_UP);
}

bool PlayCommand::GetDownUI() const {
	auto* input = Input::GetInstance();
	return input->TriggerButton(Input::PadButton::kButtonDown) || input->TriggerKey(DIK_S) || input->TriggerKey(DIK_DOWN);
}

bool PlayCommand::GetHelpDisplay() const {
	auto* input = Input::GetInstance();
	return input->TriggerKey(DIK_H) || (input->ReleaseButton(Input::PadButton::kButtonLeftShoulder) && input->IsJoyStickSelectDirectionL(Input::JoyconStickDirection::RIGHT));
}