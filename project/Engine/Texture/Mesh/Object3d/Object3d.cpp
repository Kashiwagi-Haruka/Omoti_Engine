#define NOMINMAX
#include "Object3d/Object3d.h"
#include "Camera.h"
#include "DirectXCommon.h"
#include "Engine/Editor/EditorTool/Hierarchy/Hierarchy.h"
#include "Function.h"
#include "GameBase.h"
#include "Model/Model.h"
#include "Model/ModelManager.h"
#include "Object3d/Object3dCommon.h"
#include "TextureManager.h"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <future>

Object3d::~Object3d() {
	if (modelLoadFuture_.valid()) {
		modelLoadFuture_.wait();
	}
	Hierarchy::GetInstance()->UnregisterObject3d(this);
}

void Object3d::Initialize() {

	camera_ = Object3dCommon::GetInstance()->GetDefaultCamera();
	CreateResources();
	isUseSetWorld = false;
	animationTime_ = 0.0f;
	SetColor({1.0f, 1.0f, 1.0f, 1.0f});
	SetEnableLighting(true);
	SetUvTransform(uvScale_, uvRotate_, uvTranslate_, uvAnchor_);
	SetShininess(40.0f);
	SetEnvironmentCoefficient(0.0f);
	SetGrayscaleEnabled(false);
	SetSepiaEnabled(false);
	SetDistortionStrength(0.0f);
	SetDistortionFalloff(1.0f);
	SetOutlineColor({0.0f, 0.0f, 0.0f, 1.0f});
	SetOutlineWidth(1.0f);
	SetDissolveEnabled(false);
	SetDissolveThreshold(0.0f);
	SetDissolveEdgeWidth(0.02f);
	SetDissolveEdgeColor({1.0f, 0.35f, 0.05f, 1.0f});
	SetOverlayEnabled(false);
	SetOverlayTexture("Resources/2d/ObjectOverlayEffect/Effect/iceFlower.png");
	SetOverlayNoiseTexture("Resources/2d/ObjectOverlayEffect/noise/noise.png");
	SetOverlayPlacement({0.5f, 0.5f}, {1.0f, 1.0f});
	SetOverlayAmount(0.0f);
}
namespace {
bool IsIdentityMatrix(const Matrix4x4& matrix) {
	const Matrix4x4 identity = Function::MakeIdentity4x4();
	const float epsilon = 1e-5f;
	return std::abs(matrix.m[0][0] - identity.m[0][0]) < epsilon && std::abs(matrix.m[0][1] - identity.m[0][1]) < epsilon && std::abs(matrix.m[0][2] - identity.m[0][2]) < epsilon &&
	       std::abs(matrix.m[0][3] - identity.m[0][3]) < epsilon && std::abs(matrix.m[1][0] - identity.m[1][0]) < epsilon && std::abs(matrix.m[1][1] - identity.m[1][1]) < epsilon &&
	       std::abs(matrix.m[1][2] - identity.m[1][2]) < epsilon && std::abs(matrix.m[1][3] - identity.m[1][3]) < epsilon && std::abs(matrix.m[2][0] - identity.m[2][0]) < epsilon &&
	       std::abs(matrix.m[2][1] - identity.m[2][1]) < epsilon && std::abs(matrix.m[2][2] - identity.m[2][2]) < epsilon && std::abs(matrix.m[2][3] - identity.m[2][3]) < epsilon &&
	       std::abs(matrix.m[3][0] - identity.m[3][0]) < epsilon && std::abs(matrix.m[3][1] - identity.m[3][1]) < epsilon && std::abs(matrix.m[3][2] - identity.m[3][2]) < epsilon &&
	       std::abs(matrix.m[3][3] - identity.m[3][3]) < epsilon;
}
} // namespace

void Object3d::CompleteAsyncModelLoadIfReady() {
	if (!modelLoadFuture_.valid()) {
		return;
	}
	if (modelLoadFuture_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
		return;
	}
	modelInstance_ = modelLoadFuture_.get();
	if (modelInstance_) {
		model_ = modelInstance_.get();
		return;
	}
	model_ = ModelManager::GetInstance()->FindModel(modelFilePath_);
}

Model* Object3d::GetDrawableModel() const {
	if (model_) {
		return model_;
	}
	if (modelLoadFuture_.valid()) {
		return Object3dCommon::GetInstance()->GetLoadingCubeModel();
	}
	return nullptr;
}

void Object3d::Update() {
	CompleteAsyncModelLoadIfReady();
	// [0]=モデル描画用で使う

	Model* drawableModel = GetDrawableModel();
	const Model::Node* baseNode = nullptr;
	if (drawableModel) {
		const auto& rootNode = drawableModel->GetModelData().rootnode;
		baseNode = &rootNode;
		if (IsIdentityMatrix(rootNode.localMatrix) && rootNode.children.size() == 1) {
			baseNode = &rootNode.children.front();
		}
	}
	Matrix4x4 localMatrix = baseNode ? baseNode->localMatrix : Function::MakeIdentity4x4();
	if (animation_ && model_) {
		float deltaTime = GameBase::GetInstance()->GetDeltaTime();

		animationTime_ = Animation::AdvanceTime(*animation_, animationTime_, deltaTime, isLoopAnimation_);

		const Animation::NodeAnimation* nodeAnimation = nullptr;
		if (baseNode) {
			auto it = animation_->nodeAnimations.find(baseNode->name);
			if (it != animation_->nodeAnimations.end()) {
				nodeAnimation = &it->second;
			}
		}
		if (nodeAnimation) {
			Vector3 translate = nodeAnimation->translate.keyframes.empty() ? Vector3{0.0f, 0.0f, 0.0f} : Animation::CalculateValue(nodeAnimation->translate, animationTime_);
			Vector4 rotate = nodeAnimation->rotation.keyframes.empty() ? Vector4{0.0f, 0.0f, 0.0f, 1.0f} : Animation::CalculateValue(nodeAnimation->rotation, animationTime_);
			Vector3 scale = nodeAnimation->scale.keyframes.empty() ? Vector3{1.0f, 1.0f, 1.0f} : Animation::CalculateValue(nodeAnimation->scale, animationTime_);
			localMatrix = Function::MakeAffineMatrix(scale, rotate, translate);
		}
	}

	if (!isUseSetWorld) {
		worldMatrix = Function::Multiply(localMatrix, Function::MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate));
	} else {
		worldMatrix = Function::Multiply(localMatrix, worldMatrix);
	}

	UpdateCameraMatrices();
}

void Object3d::UpdateBillboard() {
	CompleteAsyncModelLoadIfReady();
	// [0]=モデル描画用で使う

	Model* drawableModel = GetDrawableModel();
	const Model::Node* baseNode = nullptr;
	if (drawableModel) {
		const auto& rootNode = drawableModel->GetModelData().rootnode;
		baseNode = &rootNode;
		if (IsIdentityMatrix(rootNode.localMatrix) && rootNode.children.size() == 1) {
			baseNode = &rootNode.children.front();
		}
	}
	Matrix4x4 localMatrix = baseNode ? baseNode->localMatrix : Function::MakeIdentity4x4();
	if (animation_ && model_) {
		float deltaTime = GameBase::GetInstance()->GetDeltaTime();

		animationTime_ = Animation::AdvanceTime(*animation_, animationTime_, deltaTime, isLoopAnimation_);

		const Animation::NodeAnimation* nodeAnimation = nullptr;
		if (baseNode) {
			auto it = animation_->nodeAnimations.find(baseNode->name);
			if (it != animation_->nodeAnimations.end()) {
				nodeAnimation = &it->second;
			}
		}
		if (nodeAnimation) {
			Vector3 translate = nodeAnimation->translate.keyframes.empty() ? Vector3{0.0f, 0.0f, 0.0f} : Animation::CalculateValue(nodeAnimation->translate, animationTime_);
			Vector4 rotate = nodeAnimation->rotation.keyframes.empty() ? Vector4{0.0f, 0.0f, 0.0f, 1.0f} : Animation::CalculateValue(nodeAnimation->rotation, animationTime_);
			Vector3 scale = nodeAnimation->scale.keyframes.empty() ? Vector3{1.0f, 1.0f, 1.0f} : Animation::CalculateValue(nodeAnimation->scale, animationTime_);
			localMatrix = Function::MakeAffineMatrix(scale, rotate, translate);
		}
	}

	// 板ポリをビルボード化
	// カメラの回転部分だけを抜き出す（平行移動は無視）
	Matrix4x4 view = camera_->GetViewMatrix();
	Matrix4x4 invView = Function::Inverse(view);

	// invView の回転成分だけを抽出（位置をゼロにする）
	Matrix4x4 invViewRot = invView;
	invViewRot.m[3][0] = invViewRot.m[3][1] = invViewRot.m[3][2] = 0.0f;

	// 回転行列を作る（カメラの回転を打ち消して自分の回転を反映）
	Matrix4x4 rotMat = Function::Multiply(
	    Function::Multiply(Function::MakeRotateZMatrix(transform_.rotate.z), Function::Multiply(Function::MakeRotateXMatrix(transform_.rotate.x), Function::MakeRotateYMatrix(transform_.rotate.y))),
	    invViewRot);

	// スケール・平行移動
	Matrix4x4 scaleMat = Function::MakeScaleMatrix(transform_.scale);
	Matrix4x4 transMat = Function::MakeTranslateMatrix(transform_.translate);

	// ワールド行列構築
	worldMatrix = Function::Multiply(Function::Multiply(scaleMat, rotMat), transMat);

	UpdateCameraMatrices();
}
void Object3d::UpdateCameraMatrices() {
	if (camera_) {
		worldViewProjectionMatrix = Function::Multiply(worldMatrix, Function::Multiply(camera_->GetViewMatrix(), camera_->GetProjectionMatrix()));
	} else {
		worldViewProjectionMatrix = worldMatrix;
	}
	if (!transformResource_ || !cameraResource_) {
		return;
	}
	HRESULT hr = transformResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
	assert(SUCCEEDED(hr));
	if (FAILED(hr) || !transformationMatrixData_) {
		return;
	}

	transformationMatrixData_->WVP = worldViewProjectionMatrix;
	transformationMatrixData_->World = worldMatrix;
	transformationMatrixData_->DirectionalLightWVP = Function::Multiply(worldMatrix, Object3dCommon::GetInstance()->GetDirectionalLightViewProjectionMatrix());
	transformationMatrixData_->PointLightWVP = Function::Multiply(worldMatrix, Object3dCommon::GetInstance()->GetPointLightViewProjectionMatrix());
	transformationMatrixData_->SpotLightWVP = Function::Multiply(worldMatrix, Object3dCommon::GetInstance()->GetSpotLightViewProjectionMatrix());
	transformationMatrixData_->AreaLightWVP = Function::Multiply(worldMatrix, Object3dCommon::GetInstance()->GetAreaLightViewProjectionMatrix());
	transformationMatrixData_->WorldInverseTranspose = Function::Inverse(worldMatrix);
	transformResource_->Unmap(0, nullptr);
	hr = cameraResource_->Map(0, nullptr, reinterpret_cast<void**>(&cameraData_));
	assert(SUCCEEDED(hr));
	if (FAILED(hr) || !cameraData_) {
		return;
	}
	if (camera_) {
		cameraData_->worldPosition = camera_->GetWorldTranslate();

	} else {
		cameraData_->worldPosition = {transform_.translate};
	}
	cameraData_->screenSize = {static_cast<float>(GameBase::GetInstance()->GetScreenWidth()), static_cast<float>(GameBase::GetInstance()->GetScreenHeight())};
	cameraData_->fullscreenGrayscaleEnabled = Object3dCommon::GetInstance()->IsFullScreenGrayscaleEnabled() ? 1 : 0;
	cameraData_->fullscreenSepiaEnabled = Object3dCommon::GetInstance()->IsFullScreenSepiaEnabled() ? 1 : 0;
	cameraResource_->Unmap(0, nullptr);
}
void Object3d::Draw() {
	CompleteAsyncModelLoadIfReady();

	Model* drawableModel = GetDrawableModel();
	if (!drawableModel) {
		return;
	}

	auto* commandList = Object3dCommon::GetInstance()->GetDxCommon()->GetCommandList();
	auto* textureManager = TextureManager::GetInstance();

	commandList->SetGraphicsRootConstantBufferView(1, transformResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootConstantBufferView(4, cameraResource_->GetGPUVirtualAddress());

	// TextureManagerは非同期ロード中も代替の白画像SRVを保持する。
	// 両方のロードが終わるまで合成を無効にし、白画像の表示を防ぐ。
	const bool textureReady = textureManager->IsTextureLoaded(overlayTextureIndex_);
	const bool noiseReady = textureManager->IsTextureLoaded(overlayNoiseTextureIndex_);
	overlayData_->enabled = (overlayEnabled_ && textureReady && noiseReady) ? 1 : 0;

	// CreatePSO::CreateRootSignatureの追加パラメーターに対応。
	// root index 18 -> PS b8, 19 -> PS t9, 20 -> PS t10。
	commandList->SetGraphicsRootConstantBufferView(18, overlayResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootDescriptorTable(19, textureManager->GetSrvHandleGPU(overlayTextureIndex_));
	commandList->SetGraphicsRootDescriptorTable(20, textureManager->GetSrvHandleGPU(overlayNoiseTextureIndex_));

	drawableModel->Draw(drawableModel == model_ ? skinCluster_ : nullptr, materialResource_.Get());
}

void Object3d::SetModel(const std::string& filePath) {
	modelFilePath_ = filePath;
	if (modelLoadFuture_.valid()) {
		modelLoadFuture_.wait();
	}
	model_ = nullptr;
	modelInstance_.reset();
	modelLoadFuture_ = std::async(std::launch::async, [filePath]() { return ModelManager::GetInstance()->CreateModelInstance(filePath); });
	CompleteAsyncModelLoadIfReady();
	if (!model_ && !modelLoadFuture_.valid()) {
		model_ = ModelManager::GetInstance()->FindModel(filePath);
	}
}
void Object3d::SetCamera(Camera* camera) { camera_ = camera; }
void Object3d::SetScale(const Vector3& scale) {
	transform_.scale = scale;
	isUseSetWorld = false;
}
void Object3d::SetRotate(const Vector3& rotate) {
	transform_.rotate = rotate;
	isUseSetWorld = false;
}
void Object3d::SetTranslate(const Vector3& translate) {
	transform_.translate = translate;
	isUseSetWorld = false;
}
void Object3d::SetColor(const Vector4& color) {
	if (materialData_) {
		materialData_->color = color;
	}
}
void Object3d::SetEnableLighting(bool enable) {
	if (materialData_) {
		materialData_->enableLighting = enable ? 1 : 0;
	}
}
void Object3d::SetGrayscaleEnabled(bool enable) {
	if (materialData_) {
		materialData_->grayscaleEnabled = enable ? 1 : 0;
	}
}
void Object3d::SetSepiaEnabled(bool enable) {
	if (materialData_) {
		materialData_->sepiaEnabled = enable ? 1 : 0;
	}
}
void Object3d::SetDistortionStrength(float strength) {
	if (materialData_) {
		materialData_->distortionStrength = strength;
	}
}
void Object3d::SetDistortionFalloff(float falloff) {
	if (materialData_) {
		materialData_->distortionFalloff = falloff;
	}
}
void Object3d::SetOutlineColor(const Vector4& color) {
	if (materialData_) {
		materialData_->outlineColor = color;
	}
}
void Object3d::SetOutlineWidth(float width) {
	if (materialData_) {
		materialData_->outlineWidth = std::max(0.0f, width);
	}
}
void Object3d::SetUvTransform(const Matrix4x4& uvTransform) {
	if (materialData_) {
		materialData_->uvTransform = uvTransform;
	}
}
void Object3d::SetUvTransform(const Vector3& scale, const Vector3& rotate, const Vector3& translate, const Vector2& anchor) {
	uvScale_ = scale;
	uvRotate_ = rotate;
	uvTranslate_ = translate;
	uvAnchor_ = anchor;
	SetUvTransform(Function::MakeAffineMatrix(uvScale_, uvRotate_, uvTranslate_, uvAnchor_));
}
void Object3d::SetUvAnchor(const Vector2& anchor) {
	uvAnchor_ = anchor;
	SetUvTransform(Function::MakeAffineMatrix(uvScale_, uvRotate_, uvTranslate_, uvAnchor_));
}
void Object3d::SetShininess(float shininess) {
	if (materialData_) {
		materialData_->shininess = shininess;
	}
}
void Object3d::SetEnvironmentCoefficient(float coefficient) {
	if (materialData_) {
		materialData_->environmentCoefficient = coefficient;
	}
}
void Object3d::SetDissolveEnabled(bool enable) {
	if (materialData_) {
		materialData_->dissolveEnabled = enable ? 1 : 0;
	}
}
void Object3d::SetDissolveThreshold(float threshold) {
	if (materialData_) {
		materialData_->dissolveThreshold = std::clamp(threshold, 0.0f, 1.0f);
	}
}
void Object3d::SetDissolveEdgeWidth(float width) {
	if (materialData_) {
		materialData_->dissolveEdgeWidth = std::clamp(width, 0.0f, 0.5f);
	}
}
void Object3d::SetDissolveEdgeColor(const Vector4& color) {
	if (materialData_) {
		materialData_->dissolveEdgeColor = color;
	}
}
Vector4 Object3d::GetColor() const {
	if (materialData_) {
		return materialData_->color;
	}
	return {1.0f, 1.0f, 1.0f, 1.0f};
}
bool Object3d::IsLightingEnabled() const {
	if (materialData_) {
		return materialData_->enableLighting != 0;
	}
	return true;
}
float Object3d::GetShininess() const {
	if (materialData_) {
		return materialData_->shininess;
	}
	return 40.0f;
}
float Object3d::GetEnvironmentCoefficient() const {
	if (materialData_) {
		return materialData_->environmentCoefficient;
	}
	return 0.0f;
}
bool Object3d::IsGrayscaleEnabled() const {
	if (materialData_) {
		return materialData_->grayscaleEnabled != 0;
	}
	return false;
}
float Object3d::GetDistortionStrength() const {
	if (materialData_) {
		return materialData_->distortionStrength;
	}
	return 0.0f;
}
float Object3d::GetDistortionFalloff() const {
	if (materialData_) {
		return materialData_->distortionFalloff;
	}
	return 1.0f;
}
Vector4 Object3d::GetOutlineColor() const {
	if (materialData_) {
		return materialData_->outlineColor;
	}
	return {0.0f, 0.0f, 0.0f, 1.0f};
}
float Object3d::GetOutlineWidth() const {
	if (materialData_) {
		return materialData_->outlineWidth;
	}
	return 1.0f;
}
bool Object3d::IsDissolveEnabled() const {
	if (materialData_) {
		return materialData_->dissolveEnabled != 0;
	}
	return false;
}
float Object3d::GetDissolveThreshold() const {
	if (materialData_) {
		return materialData_->dissolveThreshold;
	}
	return 0.0f;
}
float Object3d::GetDissolveEdgeWidth() const {
	if (materialData_) {
		return materialData_->dissolveEdgeWidth;
	}
	return 0.02f;
}
bool Object3d::IsSepiaEnabled() const {
	if (materialData_) {
		return materialData_->sepiaEnabled != 0;
	}
	return false;
}
Vector4 Object3d::GetDissolveEdgeColor() const {
	if (materialData_) {
		return materialData_->dissolveEdgeColor;
	}
	return {1.0f, 0.35f, 0.05f, 1.0f};
}
void Object3d::SetOverlayTexture(const std::string& textureName) { overlayTextureIndex_ = TextureManager::GetInstance()->GetTextureIndexByfilePath(textureName); }

void Object3d::SetOverlayNoiseTexture(const std::string& textureName) { overlayNoiseTextureIndex_ = TextureManager::GetInstance()->GetTextureIndexByfilePath(textureName); }

void Object3d::SetOverlayEnabled(bool enabled) {
	assert(overlayData_);
	overlayEnabled_ = enabled;
	overlayData_->enabled = enabled ? 1 : 0;
}

void Object3d::SetOverlayPlacement(const Vector2& center, const Vector2& size) {
	assert(overlayData_);
	overlayData_->center = center;
	overlayData_->size = {std::max(size.x, 0.0001f), std::max(size.y, 0.0001f)};
}

void Object3d::SetOverlayAmount(float amount) {
	assert(overlayData_);
	overlayData_->amount = std::clamp(amount, 0.0f, 1.0f);
}
void Object3d::SetOverlayBlendMode(const OverlayBlendMode& mode) {
	assert(overlayData_);
	overlayData_->blendMode = static_cast<int32_t>(mode);
}
void Object3d::CreateResources() {
	transformResource_ = Object3dCommon::GetInstance()->CreateBufferResource(sizeof(TransformationMatrix));
	cameraResource_ = Object3dCommon::GetInstance()->CreateBufferResource(sizeof(CameraForGpu));
	assert(transformResource_);
	assert(cameraResource_);
	const size_t alignedMaterialSize = (sizeof(Material) + 0xFF) & ~0xFF;
	materialResource_ = Object3dCommon::GetInstance()->CreateBufferResource(alignedMaterialSize);
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	if (materialData_) {
		materialData_->outlineColor = {0.0f, 0.0f, 0.0f, 1.0f};
		materialData_->outlineWidth = 1.0f;
	}

	const size_t alignedOverlaySize = (sizeof(OverlaySettings) + size_t(255)) & ~size_t(255);
	overlayResource_ = Object3dCommon::GetInstance()->CreateBufferResource(alignedOverlaySize);
	assert(overlayResource_);

	const HRESULT overlayMapResult = overlayResource_->Map(0, nullptr, reinterpret_cast<void**>(&overlayData_));
	assert(SUCCEEDED(overlayMapResult));
	*overlayData_ = OverlaySettings{};

	// Initialize()から画像が設定される前にも、有効なSRVを保持する。
	const uint32_t whiteTextureIndex = TextureManager::GetInstance()->GetTextureIndexByfilePath(kDefaultWhiteTexturePath);
	overlayTextureIndex_ = whiteTextureIndex;
	overlayNoiseTextureIndex_ = whiteTextureIndex;
	overlayEnabled_ = false;
}
