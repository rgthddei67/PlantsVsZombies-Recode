#pragma once
#ifndef _SHOVEL_H
#define _SHOVEL_H

#include "GameObject.h"
#include "Definit.h"
#include "./Plant/Plant.h"

class Board;
struct Texture;

enum class ShovelState {
	IDLE,
	ACTIVE,
};

class Shovel : public GameObject {
public:
	Shovel(Board* board);
	void Update() override;
	void Draw(Graphics* g) override;

	/** 按鼠标在格内的可见区域选择待铲层，并持续高亮同一目标。 */
	void CheckPlant();
	/** 已定位格位后，按中心开口和外圈区分内层与南瓜。仅解析目标，不检查铲除资格。 */
	static Plant* TargetAt(const Board& board, int row, int column, const Vector& position);
	/** 按正式鼠标命中规则铲除目标并归位；交互试玩复用，不绕过分层和冰封限制。 */
	bool TryShovelAtPosition(const Vector& position);
	void Activate();
	ShovelState GetState() const { return mState; }
	void SetHomePosition(const Vector& pos);
	void ReturnHome();

	void Die();

private:
	Board* mBoard = nullptr;
	const Texture* mTexture = nullptr;
	Vector           mPosition;
	Vector           mHomePosition;
	ShovelState      mState = ShovelState::IDLE;
	Plant* mPlant = nullptr;	// 选中的植物
};

#endif
