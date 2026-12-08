#pragma once

#include "Object/Characters/Base/Attribute.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

struct TutorialFrame {
	float deltaTime = 0.0f;
	bool isPaused = false;
	bool moving = false;
	bool looking = false;
	bool normalAttackStarted = false;
	bool skillStarted = false;
	bool specialStarted = false;
	bool specialOnCooldown = false;
	bool attributeChangeConfirmed = false;
	Attribute attribute = Attribute::None;
	bool helpClosed = false;
	bool useGamepadGuide = false;
};

class TutorialState;

class TutorialFlow {
public:
	enum class Step {
		Move,
		Look,
		LookAndMove,
		Attack,
		Skill,
		Special,
		AttributeChange,
		AttributeAttack,
		Help,
		Pause,
		Complete,
	};

	TutorialFlow();
	~TutorialFlow();

	void Reset(const TutorialFrame& frame);
	void Update(const TutorialFrame& frame);

	Step CurrentStep() const;
	bool IsFinished() const;
	float Progress() const;
	std::u32string Guide(const TutorialFrame& frame) const;

	float CurrentStepProgress() const { return stepProgress_; }
	float MoveProgress() const { return moveProgress_; }
	float LookProgress() const { return lookProgress_; }

private:
	std::vector<std::unique_ptr<TutorialState>> steps_;
	std::size_t index_ = 0;
	float moveProgress_ = 0.0f;
	float lookProgress_ = 0.0f;
	float stepProgress_ = 0.0f;
	bool finished_ = false;
};