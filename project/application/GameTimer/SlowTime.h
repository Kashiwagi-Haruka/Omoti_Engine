#pragma once

class SlowTime {

	float TimeScale_ = 1.0f;


	public:

	void SetTimeScale(float timeScale) { TimeScale_ = timeScale; }
	float GetTimeScale() const { return TimeScale_; }

};