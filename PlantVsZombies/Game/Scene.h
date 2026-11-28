#pragma once
#ifndef _SCENE_H
#define _SCENE_H

#include "../UI/UIManager.h"
#include "../ResourceKeys.h"
#include "../ResourceManager.h"
#include "./GameObjectManager.h"
#include "../ParticleSystem/ParticleSystem.h"
#include <SDL2/SDL.h>
#include <string>
#include <vector>
#include <algorithm>
#include <memory>

class Graphics;

// 绘制命令结构
struct DrawCommand {
	std::function<void(Graphics*)> drawFunc;
	int renderOrder;
	std::string name;
	std::string profileName;

	DrawCommand(std::function<void(Graphics*)> func = nullptr,
		int order = 0,
		const std::string& n = "")
		: drawFunc(func), renderOrder(order), name(n),
		profileName("5.SceneCmd." + (n.empty() ? std::string("unnamed") : n)) {
	}

	bool operator<(const DrawCommand& other) const {
		return renderOrder < other.renderOrder;
	}
};

// 图片信息结构
struct TextureInfo {
	const Texture* texture = nullptr;
	float posX = 0.0f;
	float posY = 0.0f;
	float scaleX = 1.0f;
	float scaleY = 1.0f;
	int drawOrder = 0;
	bool visible = true;
	std::string name;
	bool isUI = false;  // true = 屏幕坐标（UI），false = 世界坐标
};

class Scene
{
public:
	std::string name;

	Scene()
	{
		mDrawCommands.reserve(48);
		mTextures.reserve(48);
	}

	virtual ~Scene() = default;

	virtual void OnEnter()  // 进入场景时调用
	{
		RebuildDrawCommands();
	}

	virtual void OnExit()    // 退出场景时调用
	{
		mUIManager.ClearAll();
		if (auto* particles = GetParticleSystem())
			particles->ClearAll();
		GameObjectManager::GetInstance().DestroyAllGameObjects();
		mDrawCommands.clear();
	}

	virtual void Update();

	virtual void Draw(Graphics* g);

	/**
	 * @brief 绘制战场主体之上、UI overlay 之下的全屏世界覆盖层。
	 * @details GameObjectManager 的 pre-overlay 接缝调用；普通场景默认无覆盖层。
	 */
	virtual void DrawWorldOverlay(Graphics*) {}
	/** 绘制标记为 UI 坐标的 Scene 贴图；由世界覆盖层之后、UI GameObject 之前的接缝调用。 */
	void DrawUITextures(Graphics* g);

	// 注册自定义绘制命令
	void RegisterDrawCommand(const std::string& name,
		std::function<void(Graphics*)> drawFunc,
		int renderOrder = LAYER_GAME_OBJECT);

	// 移除绘制命令
	void UnregisterDrawCommand(const std::string& name);

	// 重构绘制命令
	void RebuildDrawCommands() {
		mDrawCommandsBuilt = false;
	}

	UIManager& GetUIManager() { return mUIManager; }

protected:
	UIManager mUIManager;
	bool mDrawCommandsBuilt = false;

	/**
	 * @brief 更新由派生场景直接拥有的控制器。
	 * @details 在全部 GameObject 更新后、Clickable 与碰撞分发前调用，默认无操作。
	 */
	virtual void UpdateAfterGameObjects() {}
	/** 是否推进原生实体、粒子和碰撞。UI 与实体注册在准备期仍可用。 */
	virtual bool SimulatesWorld() const { return true; }

	// 构建绘制命令
	virtual void BuildDrawCommands();

	// 绘制所有游戏对象
	virtual void DrawGameObjects(Graphics* g) {
		GameObjectManager::GetInstance().DrawAll(g);
	}

	// 按渲染顺序排序绘制命令（构建完成后调用）
	void SortDrawCommands() {
		std::sort(mDrawCommands.begin(), mDrawCommands.end());
	}

	// 添加纹理到绘制列表
	void AddTexture(const std::string& textureName, float posX, float posY, float scaleX = 1.0f, float scaleY = 1.0f, int drawOrder = 0, bool isUI = false);

	// 从绘制列表移除纹理
	void RemoveTexture(const std::string& textureName);

	// 更新纹理位置
	void SetTexturePosition(const std::string& textureName, float posX, float posY);

	// 设置纹理缩放
	void SetTextureScale(const std::string& textureName, float scaleX, float scaleY);

	// 设置纹理缩放X
	void SetTextureScaleX(const std::string& textureName, float scaleX);

	// 设置纹理缩放Y
	void SetTextureScaleY(const std::string& textureName, float scaleY);

	// 设置纹理可见性
	void SetTextureVisible(const std::string& textureName, bool visible);

	// 设置纹理绘制顺序
	void SetTextureDrawOrder(const std::string& textureName, int drawOrder);

	// 清空所有纹理
	void ClearAllTextures();

	// 绘制世界坐标纹理；UI 贴图由 pre-overlay 接缝另行绘制，避免被天气覆盖层遮住。
	void DrawWorldTextures(Graphics* g);

	// 获取纹理信息（用于调试或特殊处理）
	TextureInfo* GetTextureInfo(const std::string& textureName);

private:
	void DrawTextureLayer(Graphics* g, bool uiLayer);
	std::vector<TextureInfo> mTextures;
	std::vector<DrawCommand> mDrawCommands;
};

#endif
