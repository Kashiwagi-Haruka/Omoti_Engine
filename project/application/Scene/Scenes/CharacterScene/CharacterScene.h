#pragma once

#include "BaseScene.h"
#include "Object/Characters/Enemy/StageEnemyLayout.h"
#include "Object/Characters/Enemy/Individual/BrainStealer/BrainStealer.h"
#include "Object/Characters/Enemy/Base/Parameter/EnemyParameter.h"
#include <array>
#include <cstddef>
#include <string>

#include "Engine/Loadfile/JSON/JsonManager.h"

class CharacterScene : public BaseScene {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override;
	void Finalize() override;
	void DrawEditorUI() override;

private:
	struct CharacterData {
		std::string name;
		nlohmann::json lv1;
		nlohmann::json current;
		bool loaded = false;
		bool dirty = false;
	};
	struct BrainStealerData{
		EnemyParameter commonParameter{};
		BrainStealer::SpecificParameter specific{};
		bool loaded = false;
		bool dirty = false;
		std::string status{};
	};

	void Load(CharacterData& data);
	void Save(CharacterData& data);
	void Recalculate(CharacterData& data);
	void LoadStageEnemies();
	void DrawStageEnemyEditor();
	void LoadBrainStealer();
	void SaveBrainStealer();
	void DrawBrainStealerEditor();

	std::array<CharacterData, 4> characters_{};
	std::size_t selectedIndex_ = 0;
	bool initialized_ = false;
	std::string status_;

	StageEnemyLayout stageEnemies_{};
	int selectedEnemyPhase_ = 0;
	bool stageEnemiesLoaded_ = false;
	std::string stageEnemyStatus_;

	BrainStealerData brainStealer_{};
};