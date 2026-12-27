#pragma once
#include "Light/CommonLight/AreaCommonLight.h"
#include "Light/CommonLight/DirectionalCommonLight.h"
#include "Light/CommonLight/PointCommonLight.h"
#include "Light/CommonLight/SpotCommonLight.h"
#include "Matrix4x4.h"
#include "PSO/CreatePSO.h"
#include "Vector2.h"
#include <Windows.h>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <wrl.h>
class Camera;
class DirectXCommon;
class Model;

// 3Dオブジェクト描画に必要なPSO・ライト・描画共通状態を一元管理するシングルトン
class Object3dCommon {

private:
	// シングルトン本体
	static std::unique_ptr<Object3dCommon> instance;

	// DrawCommon系で利用する既定カメラ
	Camera* defaultCamera = nullptr;

	// DirectX共通機能への参照
	DirectXCommon* dxCommon_ = nullptr;

	// DirectX API呼び出し結果（主に初期化時の一時保持）
	HRESULT hr_;

	// 現在のブレンドモード
	BlendMode blendMode_ = BlendMode::kBlendModeNone;
	// ブレンド状態の管理クラス
	BlendModeManager blendModeManager_;

	// 標準描画用PSO
	std::unique_ptr<CreatePSO> pso_;
	// トゥーン描画用PSO
	std::unique_ptr<CreatePSO> psoToon_;
	// エミッシブ描画用PSO
	std::unique_ptr<CreatePSO> psoEmissive_;
	// スペシャルゲージ発光描画用PSO
	std::unique_ptr<CreatePSO> psoSpecialGaugeEmissive_;
	std::unique_ptr<CreatePSO> psoSpecialGaugeCollect_;
	// カリングなし描画用PSO
	std::unique_ptr<CreatePSO> psoNoCull_;
	// 深度なし描画用PSO
	std::unique_ptr<CreatePSO> psoNoDepth_;
	// カリングなし＋深度なし描画用PSO
	std::unique_ptr<CreatePSO> psoNoCullDepth_;
	// ワイヤーフレーム描画用PSO
	std::unique_ptr<CreatePSO> psoWireframe_;
	// ワイヤーフレーム＋深度なし描画用PSO
	std::unique_ptr<CreatePSO> psoWireframeNoDepth_;
	// ライン描画用PSO
	std::unique_ptr<CreatePSO> psoLine_;
	// ライン＋深度なし描画用PSO
	std::unique_ptr<CreatePSO> psoLineNoDepth_;
	// エディタグリッド描画用PSO
	std::unique_ptr<CreatePSO> psoEditorGrid_;
	// スキニング描画用PSO
	std::unique_ptr<CreatePSO> psoSkinning_;
	// スキニング＋トゥーン描画用PSO
	std::unique_ptr<CreatePSO> psoSkinningToon_;
	// ミラー描画用PSO
	std::unique_ptr<CreatePSO> psoMirror_;
	// アウトライン描画用PSO
	std::unique_ptr<CreatePSO> psoOutline_;
	// ポータル描画用PSO
	std::unique_ptr<CreatePSO> psoPortal_;
	// シャドウマップ生成用PSO
	std::unique_ptr<CreatePSO> psoShadow_;
	// スキニングアウトライン描画用PSO
	std::unique_ptr<CreatePSO> psoSkinningOutline_;
	// スキニング＋トゥーンアウトライン描画用PSO
	std::unique_ptr<CreatePSO> psoSkinningToonOutline_;
	// マテリアルカラーのみ描画用PSO
	std::unique_ptr<CreatePSO> psoMaterialColorSkinning_;
	// スカイボックス描画用PSO
	std::unique_ptr<CreatePSO> psoSkybox_;

	// Directional Light（共通）
	DirectionalCommonLight* directionalLightData_ = nullptr;
	// ディレクショナルライト定数バッファ
	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_ = nullptr;
	// ポイントライト配列へのCPU書き込みポインタ
	PointCommonLight* pointlightData_ = nullptr;
	// ポイントライト構造化バッファ
	Microsoft::WRL::ComPtr<ID3D12Resource> pointLightResource_ = nullptr;
	// ポイントライト数へのCPU書き込みポインタ
	PointCommonLightCount* pointLightCountData_ = nullptr;
	// ポイントライト数の定数バッファ
	Microsoft::WRL::ComPtr<ID3D12Resource> pointLightCountResource_ = nullptr;
	// ポイントライト配列のSRVインデックス
	uint32_t pointLightSrvIndex_ = 0;
	// スポットライト配列へのCPU書き込みポインタ
	SpotCommonLight* spotLightData_ = nullptr;
	// スポットライト構造化バッファ
	Microsoft::WRL::ComPtr<ID3D12Resource> spotLightResource_ = nullptr;
	// スポットライト数へのCPU書き込みポインタ
	SpotCommonLightCount* spotLightCountData_ = nullptr;
	// スポットライト数の定数バッファ
	Microsoft::WRL::ComPtr<ID3D12Resource> spotLightCountResource_ = nullptr;
	// スポットライト配列のSRVインデックス
	uint32_t spotLightSrvIndex_ = 0;
	// エリアライト配列へのCPU書き込みポインタ
	AreaCommonLight* areaLightData_ = nullptr;
	// エリアライト構造化バッファ
	Microsoft::WRL::ComPtr<ID3D12Resource> areaLightResource_ = nullptr;
	// エリアライト数へのCPU書き込みポインタ
	AreaCommonLightCount* areaLightCountData_ = nullptr;
	// エリアライト数の定数バッファ
	Microsoft::WRL::ComPtr<ID3D12Resource> areaLightCountResource_ = nullptr;
	// エリアライト配列のSRVインデックス
	uint32_t areaLightSrvIndex_ = 0;
	// 環境マップのSRVインデックス
	uint32_t environmentMapSrvIndex_ = 0;
	// シャドウマップのSRVインデックス
	uint32_t directionalShadowMapSrvIndex_ = 0;
	uint32_t pointShadowMapSrvIndex_ = 0;
	uint32_t spotShadowMapSrvIndex_ = 0;
	uint32_t areaShadowMapSrvIndex_ = 0;
	// 現在利用中の環境マップパス
	std::string environmentMapPath_;
	// 非同期生成中のObject3dで一時表示するCubeモデル
	Model* loadingCubeModel_ = nullptr;
	// シャドウマップ深度テクスチャ
	Microsoft::WRL::ComPtr<ID3D12Resource> directionalShadowMapResource_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> pointShadowMapResource_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> spotShadowMapResource_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> areaShadowMapResource_ = nullptr;
	// シャドウマップ描画用DSVヒープ
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> directionalShadowDsvHeap_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> pointShadowDsvHeap_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> spotShadowDsvHeap_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> areaShadowDsvHeap_ = nullptr;
	// シャドウマップ描画用ビューポート
	D3D12_VIEWPORT shadowViewport_{};
	// シャドウマップ描画用シザー矩形
	D3D12_RECT shadowScissorRect_{};
	// シャドウマップ解像度
	static constexpr uint32_t kShadowMapSize_ = 2048;
	// シャドウマップパス中かどうかのフラグ
	bool isShadowMapPassActive_ = false;
	bool directionalShadowEnabled_ = true;
	bool pointShadowEnabled_ = false;
	bool spotShadowEnabled_ = false;
	bool areaShadowEnabled_ = false;
	// シャドウ計算用ライト位置
	Vector3 shadowLightPosition_ = {0.0f, 80.0f, 0.0f};
	// シャドウ投影用近クリップ距離
	float shadowCameraNear_ = 0.1f;
	// シャドウ投影用遠クリップ距離
	float shadowCameraFar_ = 300.0f;
	// シャドウ投影正射影の半幅
	float shadowOrthoHalfWidth_ = 80.0f;
	// シャドウ投影正射影の半高さ
	float shadowOrthoHalfHeight_ = 80.0f;
	// 全画面グレースケール有効化フラグ
	bool fullScreenGrayscaleEnabled_ = false;
	// 全画面セピア有効化フラグ
	bool fullScreenSepiaEnabled_ = false;
	bool fullScreenBinarizationEnabled_ = false;
	// エディタ指定ライトを強制使用するか
	bool useEditorLights_ = false;
	// エディタ指定のディレクショナルライト
	DirectionalCommonLight editorDirectionalLight_ = {
	    {1.0f, 1.0f, 1.0f, 1.0f},
        {0.0f, -1.0f, 0.0f},
        1.0f, 1, {0.0f, 0.0f, 0.0f}
    };
	// CPU側キャッシュのポイントライト配列
	std::array<PointCommonLight, kMaxPointLights> cachedPointLights_{};
	// CPU側キャッシュのポイントライト有効数
	uint32_t cachedPointLightCount_ = 0;
	// CPU側キャッシュのスポットライト配列
	std::array<SpotCommonLight, kMaxSpotLights> cachedSpotLights_{};
	// CPU側キャッシュのスポットライト有効数
	uint32_t cachedSpotLightCount_ = 0;
	// CPU側キャッシュのエリアライト配列
	std::array<AreaCommonLight, kMaxAreaLights> cachedAreaLights_{};
	// CPU側キャッシュのエリアライト有効数
	uint32_t cachedAreaLightCount_ = 0;
	// エディタ指定のポイントライト配列
	std::array<PointCommonLight, kMaxPointLights> editorPointLights_{};
	// エディタ指定ポイントライト有効数
	uint32_t editorPointLightCount_ = 0;
	// エディタ指定のスポットライト配列
	std::array<SpotCommonLight, kMaxSpotLights> editorSpotLights_{};
	// エディタ指定スポットライト有効数
	uint32_t editorSpotLightCount_ = 0;
	// エディタ指定のエリアライト配列
	std::array<AreaCommonLight, kMaxAreaLights> editorAreaLights_{};
	// エディタ指定エリアライト有効数
	uint32_t editorAreaLightCount_ = 0;
	// ルートシグネチャ・DescriptorHeap共通設定
	void DrawSet();

public:
	enum class DrawCommonType {
		Default,
		Toon,
		Emissive,
		SpecialGaugeEmissive,
		NoCull,
		NoDepth,
		NoCullDepth,
		WireframeNoDepth,
		LineNoDepth,
		EditorGrid,
		Skinning,
		SkinningToon,
		SkinningOutline,
		SkinningToonOutline,
		Mirror,
		Outline,
		Portal,
		Shadow,
		MaterialColorOnlySkinning,
		Skybox,
		SpecialGaugeCollect,
	};

public:
	// シングルトン取得
	static Object3dCommon* GetInstance();
	// 生成
	Object3dCommon();
	// 破棄
	~Object3dCommon();
	// 各種PSO・ライトバッファ・シャドウマップ等の初期化
	void Initialize(DirectXCommon* dxCommon);
	// シングルトン解放
	void Finalize();
	// 既定カメラ設定
	void SetDefaultCamera(Camera* camera) { this->defaultCamera = camera; }
	// 既定カメラ取得
	Camera* GetDefaultCamera() const { return defaultCamera; };
	// 非同期生成中に表示するCubeモデル取得
	Model* GetLoadingCubeModel() const { return loadingCubeModel_; }
#pragma region DrawCommon
	// 描画設定
	void DrawCommon(DrawCommonType type = DrawCommonType::Default);
	// 指定カメラで描画設定
	void DrawCommon(DrawCommonType type, Camera* camera);
	// 以降の描画を選択的ブルームの発光ソースへ出力する
	void BeginEmissionDraw();
	// 発光ソース描画を終了し、通常シーンへ戻す
	void EndEmissionDraw();
	// アウトライン描画ターゲットを通常シーンへ戻す
	void EndOutlineDraw();
#pragma endregion

	// シャドウマップパス開始
	void BeginShadowMapPass();
	// シャドウマップパス終了
	void EndShadowMapPass();
	// 汎用アップロードバッファ生成
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(size_t sizeInBytes);
	// DirectX共通クラス取得
	DirectXCommon* GetDxCommon() const { return dxCommon_; };
	// ブレンドモード設定
	void SetBlendMode(BlendMode blendmode);
	// ブレンドモード取得
	BlendMode GetBlendMode() const { return blendMode_; }
	// ディレクショナルライトCB取得
	ID3D12Resource* GetDirectionalLightResource() const { return directionalLightResource_.Get(); }
	// ポイントライト数CB取得
	ID3D12Resource* GetPointLightCountResource() const { return pointLightCountResource_.Get(); }
	ID3D12Resource* GetShadowMapPassSettingsResource() const { return shadowMapPassSettingsResource_.Get(); }
	// ポイントライトSRVインデックス取得
	uint32_t GetPointLightSrvIndex() const { return pointLightSrvIndex_; }
	// スポットライト数CB取得
	ID3D12Resource* GetSpotLightCountResource() const { return spotLightCountResource_.Get(); }
	// スポットライトSRVインデックス取得
	uint32_t GetSpotLightSrvIndex() const { return spotLightSrvIndex_; }
	// エリアライト数CB取得
	ID3D12Resource* GetAreaLightCountResource() const { return areaLightCountResource_.Get(); }
	struct ShadowMapPassSettings {
		int32_t shadowType;
		float padding[3];
	};
	ShadowMapPassSettings* shadowMapPassSettingsData_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> shadowMapPassSettingsResource_ = nullptr;
	// エリアライトSRVインデックス取得
	uint32_t GetAreaLightSrvIndex() const { return areaLightSrvIndex_; }
	// 環境マップSRVインデックス取得
	uint32_t GetEnvironmentMapSrvIndex() const { return environmentMapSrvIndex_; }
	// シャドウマップSRVインデックス取得
	uint32_t GetDirectionalShadowMapSrvIndex() const { return directionalShadowMapSrvIndex_; }
	uint32_t GetPointShadowMapSrvIndex() const { return pointShadowMapSrvIndex_; }
	uint32_t GetSpotShadowMapSrvIndex() const { return spotShadowMapSrvIndex_; }
	uint32_t GetAreaShadowMapSrvIndex() const { return areaShadowMapSrvIndex_; }
	// シャドウマップパス状態取得
	bool IsShadowMapPassActive() const { return isShadowMapPassActive_; }

	// ファイルパスから環境マップを設定
	void SetEnvironmentMapTexture(const std::string& filePath);
	// 既存リソースを環境マップとして設定
	void SetEnvironmentMapTextureResource(ID3D12Resource* resource, DXGI_FORMAT format);

	// ディレクショナルライト設定
	void SetDirectionalLight(DirectionalCommonLight& light);
	// ポイントライト配列設定
	void SetPointLights(const PointCommonLight* pointLights, uint32_t count);
	// スポットライト配列設定
	void SetSpotLights(const SpotCommonLight* spotLights, uint32_t count);
	// エリアライト配列設定
	void SetAreaLights(const AreaCommonLight* areaLights, uint32_t count);
	// エディタライト上書き有効化
	void SetEditorLightOverride(bool enabled) { useEditorLights_ = enabled; }
	// エディタライト上書き有効状態取得
	bool IsEditorLightOverrideEnabled() const { return useEditorLights_; }
	// エディタライト一式を設定
	void SetEditorLights(
	    const DirectionalCommonLight& directionalLight, const PointCommonLight* pointLights, uint32_t pointCount, const SpotCommonLight* spotLights, uint32_t spotCount,
	    const AreaCommonLight* areaLights, uint32_t areaCount);

	// ディレクショナルライト視点のViewProjection行列取得
	Matrix4x4 GetDirectionalLightViewProjectionMatrix() const;
	Matrix4x4 GetPointLightViewProjectionMatrix() const;
	Matrix4x4 GetSpotLightViewProjectionMatrix() const;
	Matrix4x4 GetAreaLightViewProjectionMatrix() const;
	void SetShadowMapEnabled(bool directional, bool point, bool spot, bool area) {
		directionalShadowEnabled_ = directional;
		pointShadowEnabled_ = point;
		spotShadowEnabled_ = spot;
		areaShadowEnabled_ = area;
		shadowMapPassSettingsResource_->Map(0, nullptr, reinterpret_cast<void**>(&shadowMapPassSettingsData_));
		if (directional) {
			shadowMapPassSettingsData_->shadowType = 0;
		} else if (point) {
			shadowMapPassSettingsData_->shadowType = 1;
		} else if (spot) {
			shadowMapPassSettingsData_->shadowType = 2;
		} else if (area) {
			shadowMapPassSettingsData_->shadowType = 3;
		}
		shadowMapPassSettingsResource_->Unmap(0, nullptr);
		shadowMapPassSettingsData_ = nullptr;
	}
	bool IsDirectionalShadowEnabled() const { return directionalShadowEnabled_; }
	bool IsPointShadowEnabled() const { return pointShadowEnabled_; }
	bool IsSpotShadowEnabled() const { return spotShadowEnabled_; }
	bool IsAreaShadowEnabled() const { return areaShadowEnabled_; }

	// 全画面グレースケールの有効化切り替え
	void SetFullScreenGrayscaleEnabled(bool enable);
	void SetFullScreenGrayscaleIntensity(float intensity);
	float GetFullScreenGrayscaleIntensity() const;
	void SetFullScreenGrayscaleOverlayIntensity(float intensity);
	void SetGlitchEnabled(bool enabled);
	bool GetGlitchEnabled() const;
	void SetGlitchIntensity(float intensity);
	float GetGlitchIntensity() const;
	// 全画面グレースケール状態取得
	bool IsFullScreenGrayscaleEnabled() const { return fullScreenGrayscaleEnabled_; }
	// 全画面セピアの有効化切り替え
	void SetFullScreenSepiaEnabled(bool enable);
	// 全画面セピア状態取得
	bool IsFullScreenSepiaEnabled() const { return fullScreenSepiaEnabled_; }
	// 全画面二値化の有効化切り替え
	void SetFullScreenBinarizationEnabled(bool enable);
	// 全画面二値化状態取得
	bool IsFullScreenBinarizationEnabled() const { return fullScreenBinarizationEnabled_; }
	// 二値化に使用する輝度しきい値（0.0～1.0）
	void SetBinarizationThreshold(float threshold);
	float GetBinarizationThreshold() const;

	// ビネット強度設定
	void SetVignetteStrength(float strength);
	// ビネット色設定
	void SetVignetteColor(const Vector3& color);

	void SetBoxFilterKernelSize(int kernelSize);
	int GetBoxFilterKernelSize() const;
	void SetFullscreenFilterType(int filterType);
	int GetFullscreenFilterType() const;
	void SetGaussianFilterSigma(float sigma);
	float GetGaussianFilterSigma() const;
	void SetRadialBlurCenter(const Vector2& center);
	Vector2 GetRadialBlurCenter() const;
	void SetRadialBlurWidth(float width);
	float GetRadialBlurWidth() const;
	void SetRadialBlurSampleCount(int sampleCount);
	int GetRadialBlurSampleCount() const;
	void SetDissolveEnabled(bool enabled);
	void SetChromaticAberrationEnabled(bool enabled);
	void SetChromaticAberrationIntensity(float intensity);
	void SetDissolveThreshold(float threshold);
	void SetDissolveEdgeWidth(float width);

	// ランダムノイズ有効化切り替え
	void SetRandomNoiseEnabled(bool enabled);
	// ランダムノイズスケール設定
	void SetRandomNoiseScale(float scale);
	// ランダムノイズブレンドモード設定
	void SetRandomNoiseBlendMode(int blendMode);
};