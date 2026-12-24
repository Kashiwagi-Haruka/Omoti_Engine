#include "JsonManager.h"
#include "Engine/Logger/Logger.h"
#include <filesystem>
#include <fstream>

namespace {
    std::filesystem::path ResolveJsonPath(const std::string& filename) {
        const std::filesystem::path inputPath(filename);
        return std::filesystem::path("Resources") / "JSON" / inputPath;
    }
} // namespace

JsonManager* JsonManager::GetInstance() {
    static JsonManager instance;
    return &instance;
}

bool JsonManager::LoadJson(const std::string& filename) {

    const std::filesystem::path jsonPath = ResolveJsonPath(filename);
    std::ifstream file(jsonPath);
    if (!file.is_open()) {
        Logger::Log(std::string("JSON ファイルを開けません: ") + jsonPath.string() + "\n");
        return false;
    }
	nlohmann::json json;

    try {
		file >> json;
    } catch (const nlohmann::json::parse_error& e) {
        Logger::Log(std::string("JSON の解析に失敗しました: ") + e.what() + "\n");
     
        return false;
    }

    data_.insert_or_assign(filename, json);
	flag_.insert_or_assign(filename, false);

    return true;
}
bool JsonManager::SaveJson(const std::string& filename) {
    
    auto data = data_.find(filename);
	if (data == data_.end()) {
		return false;
    }
    
    const std::filesystem::path jsonPath = ResolveJsonPath(filename);
    std::filesystem::create_directories(jsonPath.parent_path());

    std::ofstream file(jsonPath);
	if (!file.is_open()) {
		Logger::Log(std::string("JSON ファイルを書き込めません: ") + jsonPath.string() + "\n");
		return false;
	}

    file << data->second.dump(2);
	file.close();
	if (file.fail()) {
		Logger::Log(std::string("JSON ファイルを書き込めません: ") + jsonPath.string() + "\n");
		return false;
	}
	flag_.insert_or_assign(filename, false);

    return true;
}

const nlohmann::json* JsonManager::GetData(const std::string& filename) const {
	auto data = data_.find(filename);
	if (data == data_.end()) {
		return nullptr;
	}
	return &data->second;
}

void JsonManager::SetData(const std::string& filename, const nlohmann::json& data){
	const std::filesystem::path jsonPath = ResolveJsonPath(filename);
	std::ifstream file(jsonPath);
	if (!file.is_open()) {
		Logger::Log(std::string("JSON ファイルを開けません: ") + jsonPath.string() + "\n");
		return;
	}
	nlohmann::json json;

	try {
		file >> json;
	} catch (const nlohmann::json::parse_error& e) {
		Logger::Log(std::string("JSON の解析に失敗しました: ") + e.what() + "\n");

		return;
	}

	data_.insert_or_assign(filename, json);
	flag_.insert_or_assign(filename, true);
}


const nlohmann::json* JsonManager::Find(const std::string& key) const {
    if (!data_.is_object()) {
        return nullptr;
    }

    auto it = data_.find(key);
    if (it == data_.end()) {
        return nullptr;
    }

    return &(*it);
}
