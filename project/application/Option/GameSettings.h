#pragma once

class GameSettings {
public:
	enum class RemoteCameraAngle { Default, TopDown };

	// カメラ
	inline static int verticalSensitivity = 50;
	inline static int horizontalSensitivity = 50;

	inline static bool invertVertical = false;
	inline static bool invertHorizontal = false;

	// サウンド
	inline static int masterVolume = 100;
	inline static int bgmVolume = 100;
	inline static int seVolume = 100;

	// 表示
	inline static bool showMenuUI = true;
	inline static bool showAttackUI = true;
	inline static bool showRemoteCamera = true;

	inline static RemoteCameraAngle remoteCameraAngle = RemoteCameraAngle::Default;
};