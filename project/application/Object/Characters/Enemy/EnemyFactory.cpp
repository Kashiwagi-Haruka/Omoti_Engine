#include "EnemyFactory.h"
#include "Individual/Switch/SwitchEnemy.h"

#include <stdexcept>

namespace {
constexpr float kSwitchHPBarOffsetY = 3.4f;
constexpr float kBrainStealerHPBarOffsetY = 8.2f;
} // namespace

std::unique_ptr<BaseEnemy> EnemyFactory::Create(EnemyType type, const EnemyParameter& common, const BrainStealer::SpecificParameter& specific) {
	switch (type) {
	case EnemyType::Switch: {
		auto enemy = std::make_unique<SwitchEnemy>();
		enemy->SetHPBarVerticalOffset(kSwitchHPBarOffsetY);
		return enemy;
	}
	case EnemyType::BrainStealer: {
		auto enemy = std::make_unique<BrainStealer>(common, specific);
		enemy->SetHPBarVerticalOffset(kBrainStealerHPBarOffsetY);
		return enemy;
	}
	}

	throw std::invalid_argument("Unknown enemy type.");
}