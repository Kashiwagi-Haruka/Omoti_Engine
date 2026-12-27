#include "JsonManager.h"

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

	auto temporary = jsonPath;
	temporary += ".tmp";

	try {

		std::filesystem::create_directories(jsonPath.parent_path());

		std::ofstream file(temporary, std::ios::trunc);

		if (!file.is_open()) {
			Logger::Log(std::string("JSON ファイルを開けません: ") + temporary.string() + "\n");

			return false;
		}

		file << data->second.dump(2) << '\n';

		file.close();

		if (file.fail()) {
			Logger::Log(std::string("JSON の書き込みに失敗しました: ") + temporary.string() + "\n");

			std::error_code ec;
			std::filesystem::remove(temporary, ec);

			return false;
		}

		std::filesystem::rename(temporary, jsonPath);

	} catch (const std::exception& e) {

		std::error_code ec;
		std::filesystem::remove(temporary, ec);

		Logger::Log(std::string("JSON の保存に失敗しました: ") + e.what() + "\n");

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
	data_.insert_or_assign(filename, data);
	flag_.insert_or_assign(filename, true);
}


const nlohmann::json* JsonManager::Find(const std::string& filename,const std::string& key) const {
	auto json = GetData(filename);
    if (!json) {
        return nullptr;
    }
	if (!json->is_object()) {
		return nullptr;
    }
    auto it = json->find(key);
    if (it == json->end()) {
        return nullptr;
    }
 
    return &(*it);
}

nlohmann::json* JsonManager::FindMutable(const std::string& filename, const std::string& key){
	auto data = data_.find(filename);
	if (data == data_.end()) {
		return nullptr;
	}
	auto& json = data->second;

    if (!json.is_object()) {
		return nullptr;
    }
	auto it = json.find(key);
	if (it == json.end()) {
		return nullptr;
    }

	return &(*it);
}
bool JsonManager::HasValue(const std::string& filename, const std::string& group, const std::string& key) const{ 
    auto json = Find(filename, group);
    
    if (!json) {
		return false;
    }
	if (!json->is_object()) {
		return false;
    }
	
	return json->contains(key);
}
void JsonManager::SaveAll(){ 
    for (auto& flag : flag_) {
		if (flag.second) {
			SaveJson(flag.first);
        }
    }
}
bool JsonManager::ReloadJson(const std::string& filename) { 
    auto flag = flag_.find(filename);

    if (flag != flag_.end()) {
		if (flag->second) {
			Logger::Log(std::string("未保存のJSONがあります ") +"\n");
			return false;
        }
    }

    return LoadJson(filename); 
}