#pragma once

#include <cassert>
#include <random>

namespace Random {

// 乱数生成器を取得
inline std::mt19937& GetEngine() {
	static std::mt19937 engine(std::random_device{}());
	return engine;
}

// 整数のランダム
inline int RangeInt(int minValue, int maxValue) {

	assert(minValue <= maxValue);

	std::uniform_int_distribution<int> dist(minValue, maxValue);

	return dist(GetEngine());
}

// 小数のランダム
inline float RangeFloat(float minValue, float maxValue) {

	assert(minValue <= maxValue);

	std::uniform_real_distribution<float> dist(minValue, maxValue);

	return dist(GetEngine());
}

// 確率判定（0.0～100.0）
inline bool Chance(float percent) {

	if (percent <= 0.0f) {
		return false;
	}

	if (percent >= 100.0f) {
		return true;
	}

	return RangeFloat(0.0f, 100.0f) < percent;
}

} // namespace Random