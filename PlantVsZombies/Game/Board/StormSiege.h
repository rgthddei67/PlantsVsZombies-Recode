#pragma once

#include "Game/Zombie/ZombieType.h"
#include <array>
#include <algorithm>

namespace StormSiege {
	// 顺序写入关卡存档，新增倾向只在末尾追加。
	enum class Plan { Armor, Rush, Flank, Pool, Mixed, Count };
	/** 每种进攻倾向固定一对援军，选卡预告和正式编队均从存档中的 Plan 派生。 */
	struct Reinforcements {
		ZombieType first;
		ZombieType second;
		const char* title;
		const char* names;
		const char* hint;
	};
	const Reinforcements& GetReinforcements(Plan plan);

	inline constexpr float Assault = 240.0f; // 从开战到第一声惊雷的游戏秒
	inline constexpr float Prelude = Assault - 90.0f; // 试探进攻与中雨开始时刻（秒）
	inline constexpr float Calm = Assault - 20.0f; // 停雨、停援、音乐骤降时刻（秒）
	inline constexpr float Flash = Assault - 4.0f; // 雾后剪影首闪时刻（秒）
	inline constexpr float End = Assault + 90.0f; // 末波出场时刻（秒），清场前继续暴风雨
	inline constexpr int First = 15; // 总攻首波
	inline constexpr int Second = 21; // 侧翼部队出动
	inline constexpr int Third = 29; // 精英混编
	inline constexpr int Waves = 40; // 全局累计波数
	inline constexpr std::array<float, First - 1> Opening = {
		18, 36, 54, 72, 89, 105, 121, 136, Prelude, 163, 175, 186, 196, 205
	}; // 前哨的绝对出场秒数，留出收尾与宁静窗口

	/** 波次从 1 开始。后两段缩短出兵间隔，最后一批压在第 90 秒。 */
	constexpr float WaveTime(int wave)
	{
		if (wave <= 0) return 0;
		if (wave < First) return Opening[wave - 1];
		if (wave < Second) return Assault + 30.0f * (wave - First) / (Second - First);
		if (wave < Third) return Assault + 30.0f + 30.0f * (wave - Second) / (Third - Second);
		return Assault + 60.0f + 30.0f * (std::min(wave, Waves) - Third) / (Waves - Third);
	}
	static_assert(WaveTime(Waves) == End && Opening.back() < Calm);

	/** 总攻、收官各两排前锋；侧翼与精英入场时各一排，余下预算留给本局主攻兵种。 */
	constexpr int VanguardRanks(int wave)
	{
		if (wave == First || wave == Waves) return 2;
		return wave == Second || wave == Third ? 1 : 0;
	}

	/** 计时战的整批预算含六路前锋，不再叠加旗帜或暴风雨倍率。 */
	constexpr int WaveBudget(int wave, float difficulty)
	{
		if (wave < First) return static_cast<int>(std::max(1000.0f, (1800 + wave * 280) * (difficulty / 3.0f)));
		const int reinforcements = wave < Second ? 11600 : wave < Third ? 12800 : 14400; // 各段每批援兵的基准点数
		const int front = VanguardRanks(wave) * 8200; // 六路前锋每排预留的基准点数
		// 低难度同样有完整的前线，主要调整其后的增援密度。
		return front + static_cast<int>(reinforcements * (0.46f + difficulty * 0.18f));
	}
}
