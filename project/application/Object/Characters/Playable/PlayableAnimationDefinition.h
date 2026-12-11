#pragma once
#include <string>
enum class PlayableAnimationType { Idle, Walk, Attack1, Attack2, Attack3, Attack4, FallAttack, SkillAttack, Damage, InitIdle };
struct PlayableAnimationDefinition {
	std::string name;
	PlayableAnimationType type;
	bool loop;
};