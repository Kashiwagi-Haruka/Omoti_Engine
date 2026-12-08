#include "TutorialState.h"
#include <algorithm>

TutorialState::TutorialState(TutorialFlow::Step step) : step_(step) {}

TutorialFlow::Step TutorialState::Id() const { return step_; }

void TutorialState::Enter(const TutorialFrame&) {}

namespace {

using Step = TutorialFlow::Step;

TutorialState::Result FromDone(bool done) { return {done ? 1.0f : 0.0f, done}; }

std::u32string ToText(std::size_t value) {
	const std::string text = std::to_string(value);
	return std::u32string(text.begin(), text.end());
}

class TimedStep final : public TutorialState {
public:
	using Condition = bool TutorialFrame::*;

	TimedStep(Step step, float seconds, const char32_t* guide, Condition condition = nullptr) : TutorialState(step), seconds_(seconds), guide_(guide), condition_(condition) {}

	void Enter(const TutorialFrame&) override { elapsed_ = 0.0f; }

	Result Update(const TutorialFrame& frame) override {
		if (condition_ == nullptr || frame.*condition_) {
			elapsed_ += frame.deltaTime;
		}

		return {elapsed_ / seconds_, elapsed_ >= seconds_};
	}

	std::u32string Guide(const TutorialFrame&) const override { return guide_; }

private:
	float seconds_;
	std::u32string guide_;
	Condition condition_;
	float elapsed_ = 0.0f;
};
class LookAndMoveStep final : public TutorialState {

public:
	LookAndMoveStep() : TutorialState(Step::LookAndMove) {}
	void Enter(const TutorialFrame&) override {
		moveElapsed_ = 0.0f;
		lookElapsed_ = 0.0f;
	}
	Result Update(const TutorialFrame& frame) override {
		constexpr float kRequiredSeconds = 2.0f;

		if (frame.moving) {
			moveElapsed_ += frame.deltaTime;
		}
		if (frame.looking) {
			lookElapsed_ += frame.deltaTime;
		}

		const float moveProgress = std::clamp(moveElapsed_ / kRequiredSeconds, 0.0f, 1.0f);
		const float lookProgress = std::clamp(lookElapsed_ / kRequiredSeconds, 0.0f, 1.0f);
		const bool done = moveElapsed_ >= kRequiredSeconds && lookElapsed_ >= kRequiredSeconds;

		return {
		    std::min(moveProgress, lookProgress),
		    done,
		    moveProgress,
		    lookProgress,
		};
	}
	std::u32string Guide(const TutorialFrame& frame) const override {
		if (frame.useGamepadGuide) {
			return U"左スティックで移動しよう\n"
			       U"右スティックで視点を動かそう\n"
			       U"移動と視点操作をそれぞれ合計2秒";
		}
		return U"WASDで移動しよう\n"
		       U"マウスで視点を動かそう\n"
		       U"移動と視点操作をそれぞれ合計2秒";
	}

private:
	float moveElapsed_ = 0.0f;
	float lookElapsed_ = 0.0f;
};

class AttackStep final : public TutorialState {
public:
	AttackStep() : TutorialState(Step::Attack) {}

	void Enter(const TutorialFrame&) override { count_ = 0; }

	Result Update(const TutorialFrame& frame) override {
		if (frame.normalAttackStarted) {
			++count_;
		}

		return {
		    static_cast<float>(count_) / static_cast<float>(kTargetCount),
		    count_ >= kTargetCount,
		};
	}

	std::u32string Guide(const TutorialFrame& frame) const override {
		std::u32string text = frame.useGamepadGuide ? U"Xボタンで通常攻撃を3回" : U"左クリックで通常攻撃を3回";
		return text + U"\n発動回数 " + ToText(count_) + U" / " + ToText(kTargetCount);
	}

private:
	static constexpr std::size_t kTargetCount = 3;
	std::size_t count_ = 0;
};

class AttributeAttackStep final : public TutorialState {
public:
	AttributeAttackStep() : TutorialState(Step::AttributeAttack) {}

	void Enter(const TutorialFrame& frame) override { selectedAttribute_ = frame.attribute; }

	Result Update(const TutorialFrame& frame) override {
		const bool attackStarted = frame.normalAttackStarted || frame.skillStarted || frame.specialStarted;

		return FromDone(frame.attribute == selectedAttribute_ && attackStarted);
	}

	std::u32string Guide(const TutorialFrame&) const override {
		return U"切り替えた属性のまま攻撃しよう\n"
		       U"通常攻撃・スキル・必殺技のどれか1回";
	}

private:
	Attribute selectedAttribute_ = Attribute::None;
};

class SkillStep final : public TutorialState {
public:
	SkillStep() : TutorialState(Step::Skill) {}

	void Enter(const TutorialFrame&) override { count_ = 0; }

	Result Update(const TutorialFrame& frame) override {
		if (frame.skillStarted) {
			++count_;
		}

		return {
		    static_cast<float>(count_) / static_cast<float>(kTargetCount),
		    count_ >= kTargetCount,
		};
	}

	std::u32string Guide(const TutorialFrame& frame) const override {
		std::u32string text = frame.useGamepadGuide ? U"RBボタン" : U"Eキー";
		return text + U"でスキルを" + ToText(kTargetCount) + U"回使おう\n発動回数 " + ToText(count_) + U" / " + ToText(kTargetCount);
	}

private:
	static constexpr int kTargetCount = 3;
	int count_ = 0;
};

class SpecialStep final : public TutorialState {
public:
	SpecialStep() : TutorialState(Step::Special) {}

	Result Update(const TutorialFrame& frame) override { return FromDone(frame.specialStarted); }

	std::u32string Guide(const TutorialFrame& frame) const override {
		std::u32string text = frame.useGamepadGuide ? U"Yボタンで必殺技を使おう" : U"Qキーで必殺技を使おう";

		if (frame.specialOnCooldown) {
			text += U"\nクールタイムが終わるまで待とう";
		}

		return text;
	}
};

// TutorialState.cpp
class AttributeStep final : public TutorialState {
public:
	AttributeStep() : TutorialState(Step::AttributeChange) {}

	Result Update(const TutorialFrame& frame) override { return FromDone(frame.attributeChangeConfirmed); }

	std::u32string Guide(const TutorialFrame& frame) const override {
		if (frame.useGamepadGuide) {
			return U"今と違う属性に切り替えよう\n"
			       U"LTを押しながら左スティックで選択\n"
			       U"選んだ状態でLTを離して確定";
		}
		return U"今と違う属性に切り替えよう\n"
		       U"Yキーを押しながらマウスで選択\n"
		       U"選んだ状態でYキーを離して確定";
	}
};

class HelpStep final : public TutorialState {
public:
	HelpStep() : TutorialState(Step::Help) {}

	Result Update(const TutorialFrame& frame) override { return FromDone(frame.helpClosed); }

	std::u32string Guide(const TutorialFrame& frame) const override {
		if (frame.useGamepadGuide) {
			return U"左スティックを右に倒したまま\n"
			       U"LBを離してヘルプを開こう\n"
			       U"Bボタンで閉じよう";
		}
		return U"Hキーでヘルプを開こう\n"
		       U"HキーかEscキーで閉じよう";
	}
};

class PauseStep final : public TutorialState {
public:
	PauseStep() : TutorialState(Step::Pause) {}

	void Enter(const TutorialFrame&) override { opened_ = false; }

	Result Update(const TutorialFrame& frame) override {
		if (frame.isPaused) {
			opened_ = true;
			return {0.0f, false};
		}

		return FromDone(opened_);
	}

	std::u32string Guide(const TutorialFrame& frame) const override {
		if (frame.useGamepadGuide) {
			return opened_ ? U"STARTでゲームを再開しよう" : U"STARTでポーズしてみよう";
		}
		return opened_ ? U"Escキーでゲームを再開しよう" : U"Escキーでポーズしてみよう";
	}

private:
	bool opened_ = false;
};

} // namespace

std::unique_ptr<TutorialState> MakeMoveStep() { return std::make_unique<TimedStep>(Step::Move, 2.0f, U"WASD / 左スティックで移動しよう\n合計2秒間、移動してみよう", &TutorialFrame::moving); }

std::unique_ptr<TutorialState> MakeLookStep() {
	return std::make_unique<TimedStep>(
	    Step::Look, 2.0f,
	    U"マウス / 右スティックで視点を動かそう\n"
	    U"合計2秒間、視点を動かしてみよう",
	    &TutorialFrame::looking);
}
std::unique_ptr<TutorialState> MakeMoveAndLookStep() { return std::make_unique<LookAndMoveStep>(); }

std::unique_ptr<TutorialState> MakeAttackStep() { return std::make_unique<AttackStep>(); }

std::unique_ptr<TutorialState> MakeSkillStep() { return std::make_unique<SkillStep>(); }

std::unique_ptr<TutorialState> MakeSpecialStep() { return std::make_unique<SpecialStep>(); }

std::unique_ptr<TutorialState> MakeAttributeStep() { return std::make_unique<AttributeStep>(); }
std::unique_ptr<TutorialState> MakeAttributeAttackStep() { return std::make_unique<AttributeAttackStep>(); }

std::unique_ptr<TutorialState> MakeHelpStep() { return std::make_unique<HelpStep>(); }

std::unique_ptr<TutorialState> MakePauseStep() { return std::make_unique<PauseStep>(); }

std::unique_ptr<TutorialState> MakeCompleteStep() { return std::make_unique<TimedStep>(Step::Complete, 2.0f, U"チュートリアル完了！\nまもなくゲームを開始します"); }