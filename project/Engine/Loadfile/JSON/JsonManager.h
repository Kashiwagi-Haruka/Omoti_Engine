#pragma once
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include "Engine/Logger/Logger.h"

class JsonManager {
public:
	


	static JsonManager* GetInstance();

	// JSON を読み込む
	bool LoadJson(const std::string& filename);

	// 読み込んだ JSON を返す
	const nlohmann::json* GetData(const std::string& filename) const;
	// JSON を保存する
	bool SaveJson(const std::string& filename);

	// JSON データを設定する
	void SetData(const std::string& filename, const nlohmann::json& data);


	// ルートオブジェクト内のキー検索
	const nlohmann::json* Find(const std::string& filename,const std::string& key) const;

	nlohmann::json* FindMutable(const std::string& filename, const std::string& key);

	template<typename T> 
	T GetValue(const std::string& filename, const std::string& group, const std::string& key, T defaultValue) const{ 
		auto json = Find(filename,group);
		if (!json) {
			return defaultValue;
		}
		if (!json->is_object()) {
			return defaultValue;
		}
		auto data = json->find(key);
		if (data == json->end()) {
			return defaultValue;
		}
		try {
			T result = data->get<T>();
		} catch {
			Logger::Log(std::string("データの取得に失敗しました: ") + e.what() + "\n");
		};
		
		return result;
	}
	template<typename T> 
	bool SetValue(const std::string& filename, const std::string& group, const std::string& key, T defaultValue){
		auto json = FindMutable(filename, group);
		if (!json) {
			return false;
		}
		if (!json->is_object()) {
			return false;
		}
		auto data = json->find(key);
		if (data == json->end()) {
			return false;
		}
		try {
			data_.insert_or_assign(data);
			flag_ = true;
		} catch {
			Logger::Log(std::string("データの取得に失敗しました: ") + e.what() + "\n");
			return false;
		};
		return true;
	}
	void SaveAll();
	bool HasValue();
	void ReloadJson();

private:
	JsonManager() = default;
	std::unordered_map<std::string,nlohmann::json> data_;
	std::unordered_map<std::string, bool> flag_;
};