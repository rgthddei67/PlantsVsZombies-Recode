#pragma once
#ifndef _GAMEOBJECT_H
#define _GAMEOBJECT_H

#include "RenderOrder.h"
#include "Transform.h"
#include "ColliderComponent.h"
#include "../InternedString.h"
#include "../Graphics.h"
#include "DeferredEvent.h"
#include <memory>
#include <vector>
#include <string>
#include <optional>
#include <utility>
#include <cstdint>

enum class ObjectType {
	OBJECT_NONE,
	OBJECT_UI,
	OBJECT_PLANT,
	OBJECT_ZOMBIE,
	OBJECT_BULLET,
	OBJECT_COIN,
	OBJECT_LAWNMOWER,
	OBJECT_PARTICLE,    // 可能废弃
};

class ShadowComponent;
class ClickableComponent;
class GameObjectManager;

class GameObject {
public:
	bool mIsUI = false;
protected:
	ObjectType mObjectType = ObjectType::OBJECT_NONE;
	int mRenderOrder = LAYER_GAME_OBJECT;
	RenderLayer mLayer = LAYER_GAME_OBJECT;
	bool mActive = true; // 是否在活动
	bool mStarted = false;   // 标记
	bool mHasClipRect = false;
	ClipRect mClipRect;
	std::optional<Transform> mTransform; // 仅空间对象显式创建；非空间 UI/控制对象保持为空
	std::unique_ptr<ColliderComponent> mCollider; // 可选碰撞附件；由宿主独占并通过唯一入口注册/注销
	std::unique_ptr<ShadowComponent> mShadow; // 可选阴影附件；由宿主独占并在固定绘制阶段提交
	std::unique_ptr<ClickableComponent> mClickable; // 可选点击附件；由宿主独占并维护稀疏注册
	const std::string* mTag = nullptr; // 指向进程期驻留字符串；高数量实体不再各带 32B std::string
	const std::string* mName = nullptr; // 名称同样驻留；动态格子名仍按内容去重并保持稳定引用
	int mSortingKey = -1; // 可选的行深度键；普通对象保持 -1，按行残影可在构造期继承来源行

	/** 从分配号恢复显示顺序。临时跨层的动作在换行、同格换号后仍按当前阶段决定显示位置。 */
	virtual void ApplyAllocatedRenderOrder() { SetRenderOrder(GetAllocatedRenderOrder()); }

private:
	friend class GameObjectManager;
	uint64_t mActivationGeneration = 0; // 瞬态激活代号；池槽复用使本步旧回调和旧更新快照失效
	// 分配凭据独立于显示顺序，不入档；只有 GOM 能分配、交换或回收。
	struct RenderOrderAllocation {
		int order = 0;
		RenderLayer layer = LAYER_GAME_OBJECT;
		int key = -1;
		bool allocated = false;
	} mRenderOrderAllocation;
	GameObjectManager* mRenderOrderManager = nullptr; // 非拥有；允许管理器构造对象池时直接标脏，避免重入单例初始化
	uint64_t mRenderSequence = 0; // 首次加入 GOM 的序号；同值排序不依赖列表重排或地址
	int mRenderSubOrder = 0;
	void RegisterColliderIfNeeded();

public:
	GameObject(ObjectType type = ObjectType::OBJECT_NONE);

	virtual ~GameObject();

	/** @brief 为当前宿主创建或重建唯一的空间值，并返回稳定的非拥有指针。 */
	template<typename... Args>
	Transform* CreateTransform(Args&&... args) {
		return &mTransform.emplace(std::forward<Args>(args)...);
	}

	Transform* GetTransform() {
		return mTransform ? &*mTransform : nullptr;
	}
	const Transform* GetTransform() const {
		return mTransform ? &*mTransform : nullptr;
	}

	/**
	 * @brief 创建或重建当前宿主唯一的 Collider。
	 * @details owner 绑定、旧 Collider 注销以及已启动宿主的注册均在此原子完成。
	 */
	ColliderComponent* CreateCollider(
		const Vector& size,
		const Vector& offset = Vector(0, 0),
		ColliderType type = ColliderType::BOX);

	ColliderComponent* GetCollider() { return mCollider.get(); }
	const ColliderComponent* GetCollider() const { return mCollider.get(); }

	/** @brief 注销并销毁当前宿主的 Collider；不存在时安全 no-op。 */
	bool RemoveCollider();

	/**
	 * @brief 创建或重建当前宿主唯一的点击附件。
	 * @details 缺少 Collider 时先创建 50x50 默认触发器，保证注册表内对象始终可安全命中测试。
	 */
	ClickableComponent* CreateClickable();
	ClickableComponent* GetClickable() { return mClickable.get(); }
	const ClickableComponent* GetClickable() const { return mClickable.get(); }
	/** @brief 注销并销毁当前宿主的点击附件；不存在时安全 no-op。 */
	bool RemoveClickable();

	/** @brief 创建或重建当前宿主唯一的阴影附件。 */
	ShadowComponent* CreateShadow(
		const Texture* texture = nullptr,
		const Vector& offset = Vector(0, 28),
		float alpha = 0.9f);
	ShadowComponent* GetShadow() { return mShadow.get(); }
	const ShadowComponent* GetShadow() const { return mShadow.get(); }
	/** @brief 销毁当前宿主的阴影附件；不存在时安全 no-op。 */
	bool RemoveShadow();

	virtual void Start();

	virtual void Update();

	/** 本地预推进：每步在玩法 Update 前调用，可能由主线程或 worker 执行。
	 * 只修改对象自身状态；跨对象副作用放入 outBuf，统一在主线程按对象顺序提交。 */
	virtual void UpdateParallel(std::vector<DeferredEvent>& outBuf) {}

	ObjectType GetObjectType() const { return mObjectType; }
	int GetRenderOrder() const { return mRenderOrder; }
	/** 同格承载关系只使用常规分配号，不跟随临时抬高的显示顺序。 */
	int GetAllocatedRenderOrder() const { return mRenderOrderAllocation.order; }
	/** @brief 覆盖显示顺序并触发重排，不转移分配凭据；subOrder 在同号内排序。 */
	void SetRenderOrder(int order, int subOrder = 0);
	/** @brief 按显示号、同号子序及首次加入序号比较；绘制与点击命中共用。 */
	bool IsDrawnBefore(const GameObject& other) const;
	RenderLayer GetLayer() const { return mLayer; }
	void SetLayer(RenderLayer layer) { mLayer = layer; }

	void SetClipRect(int x, int y, int w, int h) {
		mHasClipRect = true;
		mClipRect = { x, y, w, h };
	}
	void ClearClipRect() { mHasClipRect = false; }
	bool HasClipRect() const { return mHasClipRect; }
	const ClipRect& GetClipRect() const { return mClipRect; }
	virtual int GetSortingKey() const { return mSortingKey; } // 获取排序顺序，实现不同 row 顺序不一样
	void SetSortingKey(int sortingKey) { mSortingKey = sortingKey; }

	static RenderLayer GetLayerFromOrder(int renderOrder) {
		if (renderOrder < LAYER_GAME_OBJECT) return LAYER_BACKGROUND;
		else if (renderOrder < LAYER_GAME_PLANT) return LAYER_GAME_OBJECT;
		else if (renderOrder < LAYER_GAME_ZOMBIE) return LAYER_GAME_PLANT;
		else if (renderOrder < LAYER_GAME_BULLET) return LAYER_GAME_ZOMBIE;
		else if (renderOrder < LAYER_GAME_COIN) return LAYER_GAME_BULLET;
		else if (renderOrder < LAYER_EFFECTS) return LAYER_GAME_COIN;
		else if (renderOrder < LAYER_UI) return LAYER_EFFECTS;
		else if (renderOrder < LAYER_DEBUG) return LAYER_UI;
		else return LAYER_DEBUG;
	}

	/** @brief 按固定顺序绘制宿主显式附件；派生类随后提交自身内容。 */
	virtual void Draw(Graphics* g);

	// 获取物体的标签
	const std::string& GetTag() const { return *mTag; }

	// 设置物体的标签
	void SetTag(const std::string& newTag) { mTag = &InternRuntimeString(newTag); }

	// 获取物体的名字
	const std::string& GetName() const { return *mName; }

	// 设置物体的名字
	void SetName(const std::string& newName) { mName = &InternRuntimeString(newName); }

	// 获取物体的激活状态
	bool IsActive() const { return mActive; }
	bool HasStarted() const { return mStarted; }

	/** 切换活动状态；重新激活开启新代号，不继承旧激活周期的调度快照。 */
	void SetActive(bool state) {
		if (state && !mActive) ++mActivationGeneration;
		mActive = state;
	}

	/**
	 * @brief 注销并销毁全部显式附件。
	 * @details GOM 在移除对象所有权时立即调用，避免外部 shared_ptr 延长对象生命并遗留输入或碰撞注册。
	 */
	void DestroyAttachments();
};
#endif
