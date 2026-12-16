#include "GameLoad.h"
#include "GameBase.h"
#include "Model/Model.h"
#include "Model/ModelManager.h"
#include "Sprite.h"
#include "Sprite/SpriteCommon.h"
#include "TextureManager.h"
#include "WinApp.h"

#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <utility>
namespace {

bool IsRequiredTextureReady(TextureManager& textures, uint32_t handle) {
	std::string failedPath;
	const TextureLoadState state = textures.GetTextureLoadState(handle, &failedPath);

	if (state == TextureLoadState::Failed) {
		throw std::runtime_error("Failed to load required texture: " + failedPath);
	}

	return state == TextureLoadState::Ready;
}

} // namespace
std::unique_ptr<GameLoad> GameLoad::instance_ = nullptr;

GameLoad* GameLoad::GetInstance() {
	if (instance_ == nullptr) {
		instance_ = std::make_unique<GameLoad>();
	}

	return instance_.get();
}

GameLoad::GameLoad() = default;

GameLoad::~GameLoad() {
	if (loadFuture_.valid()) {
		loadFuture_.wait();
	}
}

void GameLoad::Finalize() { instance_.reset(); }

void GameLoad::GameSceneLoad() {
	if (isLoading_ || isLoadComplete_ || hasLoadError_) {
		return;
	}

	InitializeLoadSprites();

	requests_ = {
	    {"Resources/3d/iceFlower", "iceFlower"},
	    {"Resources/3d/Character/Sizuku/Special/Rain", "sizukuSpecialRain"},
	    {"Resources/3d", "HitEffect"},
	    {"Resources/3d/HitIce", "HitIce"},
	    {"Resources/3d/CharacterDisplay", "CharacterDisplaySkydome"},
	    {"Resources/3d", "sizuku", true},
	    {"Resources/3d", "Enemy"},
	    {"Resources/3d/Enemy/Brain", "Brain", true},
	    {"Resources/3d", "WaterBoss", true},
	    {"Resources/3d", "EnemyStun"},
	    {"Resources/3d", "EnemyAttack"},
	    {"Resources/3d", "house"},
	    {"Resources/3d", "HPBar"},
	    {"Resources/3d", "HPFlame"},
	    {"Resources/3d", "FallingEffect"},
	    {"Resources/3d", "playerSkillUp"},
	    {"Resources/3d", "playerSkillUnder"},
	    {"Resources/3d/Key", "Key"},
	    {"Resources/3d", "playerSword"},
#ifdef USE_IMGUI
	    {"Resources/3d", "debugBox"},
#endif
	};

	// {取得するときの名前, ファイルパス}
	textureRequests_ = {
	    {"hitVinett", "Resources/2d/Effect/HitVinett.png"},
	    {"phase1",    "Resources/2d/phase1.png"          },
	    {"phase2",    "Resources/2d/phase2.png"          },
	    {"phase3",    "Resources/2d/phase3.png"          },
	    {"phase4",    "Resources/2d/phase4.png"          },
	    {"phase5",    "Resources/2d/phase5.png"          },
	    {"warning",                  "Resources/2d/warnig.png"                   },
	    {"bossHpBar",                "Resources/2d/BossHpBar.png"                },

	    {"pause",	                "Resources/2d/pause/Pause.png"  },
	    {"pauseSelect",              "Resources/2d/Pause/Select.png"             },
	    {"pauseTitleBack",           "Resources/2d/Pause/TitleBack.png"          },
	    {"optionWindow",                   "Resources/2d/Pause/Option/OptionWindow.png"                    },

	    {"optionFrame",                    "Resources/2d/Pause/Option/OptionFlame.png"                     },

	    {"optionONOFF",                    "Resources/2d/Pause/Option/OptionONOFF.png"                     },

	    {"optionDirection",                "Resources/2d/Pause/Option/OptionDirectionButton.png"           },

	    {"white2x2",  "Resources/2d/white2x2.png"	     },
	    {"cursor",             "Resources/2d/Cursor.png"            },
	    {"controller",         "Resources/2d/controller.png"        },

	    {"attributeSelectionMarker",    "Resources/2d/Attribute/SelectionMarker.png"},

	    {"attributeFire", "Resources/2d/Attribute/Fire.png"},
		{"attributeIce", "Resources/2d/Attribute/Ice.png"}, 
		{"attributeWind", "Resources/2d/Attribute/Wind.png"},
		{"attributeThunder", "Resources/2d/Attribute/Thunder.png"},
		{ "attributeImaginary", "Resources/2d/Attribute/Imaginary.png" },
		{"attributeQuantum", "Resources/2d/Attribute/Quantum.png"},

		{"attributeReactionFire","Resources/2d/Attribute/AttributeReaction/fireReaction.png"},
		{"attributeReactionIce", "Resources/2d/Attribute/AttributeReaction/IceReaction.png"}, 
		{"attributeReactionWind", "Resources/2d/Attribute/AttributeReaction/WindReaction.png"},
		{"attributeReactionThunder", "Resources/2d/Attribute/AttributeReaction/ThunderReaction.png"},
		{"attributeReactionImaginary", "Resources/2d/Attribute/AttributeReaction/ImaginaryReaction.png"},
		{"attributeReactionQuantum", "Resources/2d/Attribute/AttributeReaction/QuatumReaction.png"},


		{"attackOperationDash",      "Resources/2d/AttackOperation/dash.png"     },
	    {"attackOperationSkill","Resources/2d/AttackOperation/skill.png"},
		{"attackOperationJump", "Resources/2d/AttackOperation/jump.png"}, 
		{"attackOperationNormal", "Resources/2d/AttackOperation/normalAttack.png"},
		{"attackOperationSpecial", "Resources/2d/AttackOperation/special.png"}, 
		{"attackOperationSpecialGauge", "Resources/2d/AttackOperation/specialGauge.png"},
		{"attackOperationAttributeChange", "Resources/2d/AttackOperation/attributeChange.png"},

	    {"attackOperationKeyboardDash",    "Resources/2d/AttackOperation/Keyboard/dashMouse.png"  },
	    {"attackOperationKeyboardSkill",  "Resources/2d/AttackOperation/Keyboard/skillKey.png"  },
	    {"attackOperationKeyboardJump",   "Resources/2d/AttackOperation/Keyboard/jumpKey.png"   },
	    {"attackOperationKeyboardNormal",  "Resources/2d/AttackOperation/Keyboard/normalAttackMouse.png" },
	    {"attackOperationKeyboardSpecial", "Resources/2d/AttackOperation/Keyboard/specialKey.png"       },

	    {"attackOperationPadDash",         "Resources/2d/AttackOperation/Pad/RT.png"        },
	    {"attackOperationPadSkill",        "Resources/2d/AttackOperation/Pad/RB.png"       },
	    {"attackOperationPadJump",         "Resources/2d/AttackOperation/Pad/A.png"        },
	    {"attackOperationPadNormal",      "Resources/2d/AttackOperation/Pad/X.png"   },
	    {"attackOperationPadSpecial",      "Resources/2d/AttackOperation/Pad/Y.png"     },

		{"tutorialWindow", "Resources/2d/tuatorial/TutorialWindow.png"},
	
		{"characterDisplaySwitch", "Resources/2d/CharacterDIsplay/LeftRight.png"},
		
		{"specialText",                    "Resources/2d/Text/specialtext.png"	                                                          }
	};

	nextRequest_ = 0;
	materialTextureHandles_.clear();

	nextTextureRequest_ = 0;
	textureHandles_.clear();

	loadProgressPercent_ = 0.0f;
	isLoadComplete_ = false;

	hasLoadError_ = false;
	loadError_.clear();

	isLoading_ = true;
}

void GameLoad::InitializeLoadSprites() {
	if (loadingSpinner_) {
		return;
	}

	auto* textures = TextureManager::GetInstance();

	illustrationHandle_ = textures->GetTextureIndexByfilePath("Resources/2d/Load/Load.png");

	const uint32_t white = textures->GetTextureIndexByfilePath(kDefaultWhiteTexturePath);

	loadingSpinner_ = std::make_unique<Sprite>();
	loadingSpinner_->Initialize(illustrationHandle_);

	barBackground_ = std::make_unique<Sprite>();
	barBackground_->Initialize(white);
	barBackground_->SetColor({0.15f, 0.15f, 0.15f, 1.0f});

	barFill_ = std::make_unique<Sprite>();
	barFill_->Initialize(white);
	barFill_->SetColor({0.2f, 0.7f, 1.0f, 1.0f});

	const float width = static_cast<float>(GameBase::GetInstance()->GetScreenWidth());

	const float height = static_cast<float>(GameBase::GetInstance()->GetScreenHeight());

	// 左上基準で配置
	loadingSpinner_->SetPosition({width - 200.0f, height * 0.65f});
	loadingSpinner_->SetScale({100.0f, 100.0f});

	const Vector2 barPosition{(width - 600.0f) * 0.5f, height * 0.8f};

	barBackground_->SetPosition(barPosition);
	barBackground_->SetScale({600.0f, 24.0f});

	barFill_->SetPosition(barPosition);
	barFill_->SetScale({0.0f, 24.0f});

	loadingSpinner_->Update();
	barBackground_->Update();
	barFill_->Update();
}

void GameLoad::StartNextModelLoad() {
	const LoadRequest request = requests_.at(nextRequest_);

	loadFuture_ = std::async(std::launch::async, [request]() {
		namespace fs = std::filesystem;

		fs::path source = fs::path(request.directory) / (request.key + (request.isGltf ? ".gltf" : ".obj"));

		if (request.isGltf && !fs::exists(source)) {
			source = fs::path(request.directory) / (request.key + ".glb");
		}

		if (!fs::exists(source)) {
			throw std::runtime_error("Model file not found: " + source.string());
		}

		LoadedModel result;
		result.directory = source.parent_path().string();
		result.filename = source.filename().string();
		result.model = std::make_unique<Model>();

		if (request.isGltf) {
			result.model->LoadObjFileGltf(result.directory, result.filename);
		} else {
			result.model->LoadObjFileAssimp(result.directory, result.filename);
		}

		if (result.model->GetModelData().vertices.empty()) {
			throw std::runtime_error("Model has no vertices: " + source.string());
		}

		return result;
	});
}

void GameLoad::Update() {
	if (!isLoading_) {
		return;
	}

	auto* textures = TextureManager::GetInstance();
	auto* models = ModelManager::GetInstance();

	try {
		if (nextTextureRequest_ < textureRequests_.size()) {
			const auto& request = textureRequests_.at(nextTextureRequest_);

			if (!std::filesystem::exists(request.filePath)) {
				throw std::runtime_error("Texture file not found: " + request.filePath);
			}

			const uint32_t handle = textures->GetTextureIndexByfilePath(request.filePath);
			textureHandles_.emplace(request.key, handle);
			++nextTextureRequest_;
		}

		if (loadFuture_.valid() && loadFuture_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
			LoadedModel loaded = loadFuture_.get();
			const LoadRequest& request = requests_.at(nextRequest_);

			// GPU リソース作成とテクスチャ登録はメインスレッドで行う。
			loaded.model->Initialize();
			materialTextureHandles_.push_back(loaded.model->GetModelData().material.textureIndex);

			models->RegisterLoadedModel(request.key, loaded.directory, loaded.filename, request.isGltf, std::move(loaded.model));
			++nextRequest_;
		}

		if (!loadFuture_.valid() && nextRequest_ < requests_.size()) {
			const LoadRequest& request = requests_.at(nextRequest_);

			if (Model* existing = models->FindModel(request.key)) {
				materialTextureHandles_.push_back(existing->GetModelData().material.textureIndex);
				++nextRequest_;
			} else {
				StartNextModelLoad();
			}
		}

		size_t readyMaterialTextures = 0;
		for (uint32_t handle : materialTextureHandles_) {
			if (IsRequiredTextureReady(*textures, handle)) {
				++readyMaterialTextures;
			}
		}

		size_t readyStandaloneTextures = 0;
		for (const auto& entry : textureHandles_) {
			if (IsRequiredTextureReady(*textures, entry.second)) {
				++readyStandaloneTextures;
			}
		}

		const size_t totalSteps = (requests_.size() + textureRequests_.size()) * 2;
		const size_t completedSteps = nextRequest_ + readyMaterialTextures + nextTextureRequest_ + readyStandaloneTextures;

		loadProgressPercent_ = totalSteps == 0 ? 100.0f : 100.0f * static_cast<float>(completedSteps) / static_cast<float>(totalSteps);

		const bool modelsReady = nextRequest_ == requests_.size() && readyMaterialTextures == requests_.size();
		const bool texturesReady = nextTextureRequest_ == textureRequests_.size() && readyStandaloneTextures == textureRequests_.size();

		if (modelsReady && texturesReady) {
			loadProgressPercent_ = 100.0f;
			isLoadComplete_ = true;
			isLoading_ = false;
		}
	} catch (const std::exception& error) {
		loadError_ = error.what();
		hasLoadError_ = true;
		isLoading_ = false;
		OutputDebugStringA(loadError_.c_str());
	}

	barFill_->SetScale({600.0f * (loadProgressPercent_ / 100.0f), 24.0f});
	loadingSpinner_->Update();
	barBackground_->Update();
	barFill_->Update();
}

void GameLoad::DrawLoadProgress() {
	if (!loadingSpinner_) {
		return;
	}

	SpriteCommon::GetInstance()->DrawCommon();

	switch (TextureManager::GetInstance()->GetTextureLoadState(illustrationHandle_)) {
	case TextureLoadState::Loading:
		break;
	case TextureLoadState::Ready:
	case TextureLoadState::Failed:
		loadingSpinner_->Draw();
		break;
	}

	barBackground_->Draw();
	if (loadProgressPercent_ > 0.0f) {
		barFill_->Draw();
	}
}

uint32_t GameLoad::GetTextureHandle(const std::string& textureName) const {

	const auto it = textureHandles_.find(textureName);

	if (it == textureHandles_.end()) {
		throw std::out_of_range("GameLoad texture is not registered: " + textureName);
	}

	return it->second;
}