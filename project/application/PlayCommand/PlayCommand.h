#pragma once

#include <memory>

class PlayCommand {
public:
	enum class TutorialInput {
		Unrestricted,
		MovementAndLook,
		NormalAttack,
		Skill,
		Special,
		AttributeAttack,
		Help,
	};

	static PlayCommand* GetInstance();
	void Finalize();

	void SetTutorialInput(TutorialInput input) { tutorialInput_ = input; }
	bool AllowsNormalAttack() const;

	bool GetMOVE_FRONT() const;
	bool GetMOVE_BACK() const;
	bool GetMOVE_LEFT() const;
	bool GetMOVE_RIGHT() const;
	bool GetJUMP() const;
	bool GetDASH() const;
	bool GetDASH_TRIGGER() const;
	bool GetNORMAL_ATTACK_PUSH() const;
	bool GetNORMAL_ATTACK_TRIGGER() const;
	bool GetNORMAL_ATTACK_RELEASE() const;
	bool GetSKILL_ATTACK() const;
	bool GetSPECIAL_ATTACK() const;
	bool GetDESIDE() const;
	bool GetESCAPE() const;
	bool GetPause() const;
	bool GetCURSOR_DISPLAY() const;
	bool GetCharacterChange1() const;
	bool GetCharacterChange2() const;
	bool GetCharacterChange3() const;
	bool GetCharacterChange4() const;
	bool GetTeamSelectDisplay() const;
	bool GetCharacterDisplay() const;
	bool GetPadMenuOpen() const;
	bool GetUpUI() const;
	bool GetDownUI() const;
	bool GetHelpDisplay() const;

private:
	static std::unique_ptr<PlayCommand> instance_;
	TutorialInput tutorialInput_ = TutorialInput::Unrestricted;
};