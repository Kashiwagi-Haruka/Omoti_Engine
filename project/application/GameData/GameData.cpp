#include "GameData.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <utility>

namespace {

namespace fs = std::filesystem;

using Json = nlohmann::json;

// 保存先
const fs::path kDirectory = "SaveData";

const fs::path kSaveFile = kDirectory / "PlayerData.json";

const fs::path kBackupFile = kDirectory / "PlayerData.backup.json";

const fs::path kTempFile = kDirectory / "PlayerData.tmp.json";

// セーブデータ読み込み・検証
bool ReadSaveFile(const fs::path& path, Bag& bag, EquipmentManager& manager) {

	try {

		std::ifstream file(path, std::ios::binary);

		if (!file) {
			return false;
		}

		const Json data = Json::parse(file);

		if (data.at("version").get<int>() != 1) {
			return false;
		}

		if (!bag.ImportSaveData(data.at("bag"))) {
			return false;
		}

		if (!manager.ImportSaveData(data.at("equipped"))) {
			return false;
		}

		return true;

	} catch (const std::exception&) {

		return false;
	}
}

} // namespace

// コンストラクタ
GameData::GameData() : equipmentManager_(bag_) {}

// インスタンス取得
GameData& GameData::GetInstance() {

	static GameData instance;

	return instance;
}

// 初期化
void GameData::Initialize() {

	if (initialized_) {
		return;
	}

	initialized_ = true;

	std::error_code ec;

	const bool hasSave = fs::exists(kSaveFile, ec);

	if (ec) {
		saveBlocked_ = true;
		return;
	}

	const bool hasBackup = fs::exists(kBackupFile, ec);

	if (ec) {
		saveBlocked_ = true;
		return;
	}

	// セーブデータがある場合
	if (hasSave || hasBackup) {

		if (!Load()) {

			// 壊れたデータを上書きしない
			saveBlocked_ = true;
		}

		return;
	}

	// 初回プレイ
	CreateInitialData();

	Save();
}

// 初回プレイ用データ生成
void GameData::CreateInitialData() {

	// 旅立ちの日
	for (int i = 0; i < 5; ++i) {

		BaseEquipment equipment;

		equipment.Initialize(EquipmentName::TheDayofDeparture, static_cast<EquipmentTypes>(i), EquipUpParametersType::AttackPercent, 10.0f);

		AddEquipment(std::move(equipment));
	}

	// 科学者
	for (int i = 0; i < 5; ++i) {

		BaseEquipment equipment;

		equipment.Initialize(EquipmentName::Scientist, static_cast<EquipmentTypes>(i), EquipUpParametersType::HPPercent, 10.0f);

		AddEquipment(std::move(equipment));
	}

	// 初期アイテム
	AddItem(ItemID::Potion, 20);

	AddItem(ItemID::EquipmentMaterial, 100);

	AddItem(ItemID::CharacterMaterial, 30);

	AddItem(ItemID::Coin, 100000);
}

// 装備追加
std::uint64_t GameData::AddEquipment(BaseEquipment equipment) {

	const auto id = bag_.AddEquipment(std::move(equipment));

	if (id != 0) {
		RequestSave();
	}

	return id;
}

// 装備削除
bool GameData::RemoveEquipment(std::uint64_t id) {

	if (!equipmentManager_.RemoveEquipment(id)) {
		return false;
	}

	RequestSave();

	return true;
}

// 装備強化
bool GameData::UpgradeEquipment(std::uint64_t id) {

	constexpr int materialCost = 1;
	constexpr int coinCost = 100;

	if (!bag_.HasItem(ItemID::EquipmentMaterial, materialCost)) {
		return false;
	}

	if (!bag_.HasItem(ItemID::Coin, coinCost)) {
		return false;
	}

	if (!bag_.UpgradeEquipment(id)) {
		return false;
	}

	// 強化成功後に素材消費
	bag_.RemoveItem(ItemID::EquipmentMaterial, materialCost);

	bag_.RemoveItem(ItemID::Coin, coinCost);

	RequestSave();

	return true;
}

// ロック変更
bool GameData::SetEquipmentLocked(std::uint64_t id, bool locked) {

	if (!bag_.SetEquipmentLocked(id, locked)) {
		return false;
	}

	RequestSave();

	return true;
}

// アイテム追加
bool GameData::AddItem(ItemID id, int count) {

	if (!bag_.AddItem(id, count)) {
		return false;
	}

	RequestSave();

	return true;
}

// アイテム消費
bool GameData::RemoveItem(ItemID id, int count) {

	if (!bag_.RemoveItem(id, count)) {
		return false;
	}

	RequestSave();

	return true;
}

// セーブ
bool GameData::Save() {

	if (saveBlocked_ || !initialized_) {
		return false;
	}

	// 変更がない
	if (!saveDirty_) {
		return true;
	}

	try {

		// フォルダ作成
		fs::create_directories(kDirectory);

		Json data;

		data["version"] = 1;

		data["bag"] = bag_.ExportSaveData();

		data["equipped"] = equipmentManager_.ExportSaveData();

		// 一時ファイルに保存
		{
			std::ofstream file(kTempFile, std::ios::binary | std::ios::trunc);

			if (!file) {
				return false;
			}

			file << data.dump(4);

			file.close();

			if (!file) {
				return false;
			}
		}

		// 書き込んだデータを検証
		{
			Bag checkBag;

			EquipmentManager checkManager(checkBag);

			if (!ReadSaveFile(kTempFile, checkBag, checkManager)) {
				return false;
			}
		}

		// 前回の正常なデータをバックアップ
		if (fs::exists(kSaveFile)) {

			Bag previousBag;

			EquipmentManager previousManager(previousBag);

			if (ReadSaveFile(kSaveFile, previousBag, previousManager)) {

				fs::copy_file(kSaveFile, kBackupFile, fs::copy_options::overwrite_existing);
			}
		}

		// 正式なセーブファイルに置き換え
		fs::rename(kTempFile, kSaveFile);

		saveDirty_ = false;

		return true;

	} catch (const std::exception&) {

		return false;
	}
}

// ロード
bool GameData::Load() {

	const auto tryLoad = [this](const fs::path& path) -> bool {
		Bag loadedBag;

		EquipmentManager loadedManager(loadedBag);

		if (!ReadSaveFile(path, loadedBag, loadedManager)) {
			return false;
		}

		// 読み込み成功後に反映
		bag_ = std::move(loadedBag);

		equipmentManager_.SwapEquipmentData(loadedManager);

		saveBlocked_ = false;

		saveDirty_ = false;

		return true;
	};

	// 通常セーブから読み込み
	if (tryLoad(kSaveFile)) {

		return true;
	}

	// バックアップから復元
	if (tryLoad(kBackupFile)) {

		RequestSave();

		return true;
	}

	return false;
}