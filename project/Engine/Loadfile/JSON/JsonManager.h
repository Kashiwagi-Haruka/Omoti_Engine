#pragma once
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>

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

	template<typename T> 
	T GetValue(std::string name)const;
	void SetValue(std::string name);
	void SaveAll();
	bool HasValue();
	void ReloadJson();

private:
	JsonManager() = default;
	std::unordered_map<std::string,nlohmann::json> data_;
	std::unordered_map<std::string, bool> flag_;
};