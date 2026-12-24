#include "MenuManager.h"
#include "Input.h"
#include "PlayCommand/PlayCommand.h"
#include "SpriteCommon.h"
#include "Team/Team.h"
#include "Menu/MenuConfig.h"

MenuManager::MenuManager() {
	characterDisplay_ = std::make_unique<CharacterDisplay>();
	pause_ = std::make_unique<Pause>();
	helpDisplay_ = std::make_unique<HelpDisplay>();
}

void MenuManager::SetCharacter(Object3d* obj, Attribute attribute) {
	pause_->SetCurrentAttribute(attribute);
	pause_->SetCurrentCharacterObj(obj);
}

void MenuManager::LoadTeamDisplay() {
	if (teamDisplay_) {
		return;
	}

	teamDisplay_ = std::make_unique<TeamDisplay>();
	teamDisplay_->Initialize(*team_);
}

void MenuManager::UnloadTeamDisplay() {
	if (!teamDisplay_) {
		return;
	}

	teamDisplay_->Unload();
	teamDisplay_.reset();
}

void MenuManager::Initialize(Team& team) {
	team_ = &team;
	menuType_ = Menu::NONE;

	characterDisplay_->Initialize(team);
	pause_->Initialize();
}

void MenuManager::OpenHelpDisplay() {
	if (menuType_ != Menu::NONE || !team_) {
		return;
	}

	helpDisplay_->Open();
	menuType_ = Menu::HelpDisplay;
}

void MenuManager::Update() {
	auto* command = PlayCommand::GetInstance();

	switch (menuType_) {
	case Menu::NONE:

		if (command->GetPause()) {
			menuType_ = Menu::Pause;
			pause_->Start();

		} else if (command->GetHelpDisplay()) {
			OpenHelpDisplay();

		} else if (MenuConfig::kEnableCharacterMenu && command->GetCharacterDisplay()) {
			menuType_ = Menu::CharacterDisplay;

		} else if (MenuConfig::kEnableCharacterMenu && command->GetTeamSelectDisplay()) {
			menuType_ = Menu::TeamDisplay;
			LoadTeamDisplay();

		} else {
			pause_->Update();
		}
		break;
	case Menu::Pause:
		pause_->Update();

		if (!pause_->IsPause()) {
			menuType_ = Menu::NONE;
		}
		break;

case Menu::CharacterDisplay: {
		characterDisplay_->Update(*team_);

		const bool back = command->GetESCAPE() && !characterDisplay_->ConsumedEquipmentBack();

		if (back || command->GetCharacterDisplay()) {

			characterDisplay_->ResetEquipmentMenu();

			menuType_ = Menu::NONE;
		}

		break;
	}

	case Menu::TeamDisplay:
		teamDisplay_->Update(*team_);

		if (command->GetTeamSelectDisplay() || command->GetESCAPE()) {
			Close();
		}
		break;

	case Menu::HelpDisplay:
		if (command->GetHelpDisplay() || command->GetESCAPE()) {
			Close();
			break;
		}

		helpDisplay_->Update();

		if (!helpDisplay_->IsOpen()) {
			Close();
		}
		break;

	default:
		break;
	}
}

void MenuManager::Draw() {
	switch (menuType_) {
	case Menu::NONE:
		return;

	case Menu::Pause:
		pause_->Draw();
		break;

	case Menu::CharacterDisplay:
		characterDisplay_->Draw();
		break;

	case Menu::TeamDisplay:
		SpriteCommon::GetInstance()->DrawCommon();
		teamDisplay_->Draw(*team_);
		break;

	case Menu::HelpDisplay:
		SpriteCommon::GetInstance()->DrawCommon();
		helpDisplay_->Draw();
		break;

	default:
		break;
	}
}

void MenuManager::Close() {
	if (menuType_ == Menu::TeamDisplay) {
		team_->ConfirmComposition();
		UnloadTeamDisplay();
	}

	if (menuType_ == Menu::HelpDisplay) {
		helpDisplay_->Close();

		auto* input = Input::GetInstance();

		const bool altHeld = input->PushKey(DIK_LMENU) || input->PushKey(DIK_RMENU);

		input->SetIsCursorStability(!altHeld);
		input->SetIsCursorVisible(altHeld);
	}

	menuType_ = Menu::NONE;
}

bool MenuManager::IsTitleBack() const { return pause_->IsTitleBack(); }