#include "Board.h"
#include "Game/AudioSystem.h"
#include "Game/Plant/GameDataManager.h"
#include "GameRandom.h"
#include "ResourceKeys.h"
#include "GameApp.h"

namespace {
	using namespace StormSiege;
	using Z = ZombieType;
	constexpr float kFadeLead = 0.65f; // 停雨前提前收束旋律的游戏秒
	constexpr float kFadeKnee = 0.75f; // 停雨后落到余音音量的游戏秒
	constexpr float kTailGain = 0.26f; // 余音起点相对玩家音乐音量
	constexpr float kTailSeconds = 2.2f; // 余音渐隐的游戏秒
	constexpr float kThunderLead = 0.35f; // 雷声先行的游戏秒
	constexpr float kReturnSeconds = 1.65f; // 总攻旋律回到设定音量的游戏秒
	constexpr float kDistantThunder = 0.17f; // 闷雷相对音效音量
	constexpr int kPlanWeight = 3; // 本局主攻兵种的抽取权重倍率
	constexpr int kStageWeight = 2; // 符合当前梯次的兵种权重倍率
	struct WeatherPhase { float end; RainIntensity rain; };
	constexpr WeatherPhase kPreludeWeather[] = {
		{44.f, RainIntensity::CLEAR}, {78.f, RainIntensity::LIGHT},
		{112.f, RainIntensity::CLEAR}, {137.f, RainIntensity::LIGHT},
		{Prelude, RainIntensity::CLEAR}, {Calm, RainIntensity::MEDIUM},
		{Assault, RainIntensity::CLEAR}
	}; // 各段结束的绝对游戏秒数，晴天余时指向下一次起雨

	/** 最初两梯限制精英，先让玩家看清正面冲击，再让侧翼切入。 */
	bool IsElite(Z type)
	{
		return type == Z::ZOMBIE_REINFORCED_DOOR || type == Z::ZOMBIE_ELITE_POLEVAULTER
			|| type == Z::ZOMBIE_ELITE_DIGGER || type == Z::ZOMBIE_ELITE_DOLPHIN_RIDER
			|| type == Z::ZOMBIE_ELITE_POGO;
	}
}

const StormSiege::Reinforcements& StormSiege::GetReinforcements(Plan plan)
{
	static constexpr Reinforcements pairs[] = {
		{ Z::ZOMBIE_ADAPTIVE_HELMET, Z::ZOMBIE_HEALER, "钢铁洪流", "适应头盔 · 急救员",
			"混搭不同火力，别让急救员救回前排。" },
		{ Z::ZOMBIE_ELITE_LADDER, Z::ZOMBIE_CRYSTAL_DRUMMER, "闪电突袭", "精英扶梯 · 震晶鼓手",
			"警铃草能打断敲鼓，别让大军借梯翻墙。" },
		{ Z::ZOMBIE_BUNGEE, Z::ZOMBIE_CATAPULT, "腹背受敌", "蹦极 · 投篮车",
			"给后排留把伞，提防空袭和篮球。" },
		{ Z::ZOMBIE_HEAVY_DIVER, Z::ZOMBIE_SALVAGE, "水陆夹击", "重潜 · 打捞",
			"磁力菇能吸走长钩，水下重潜怕投掷。" },
		{ Z::ZOMBIE_FOG_FERRY, Z::ZOMBIE_GARGANTUAR, "全面战争", "雾渡 · 巨人",
			"用路灯花照住雾渡，拖慢它的传送。" },
	};
	static_assert(std::size(pairs) == static_cast<std::size_t>(Plan::Count));
	return pairs[static_cast<std::size_t>(plan)];
}

/** 共同兵种构成三段攻势，追加本局特色兵种；预览与正式出场使用同一份名单。 */
void Board::BuildStormSpawnList()
{
	mSpawnZombieList = { Z::ZOMBIE_NORMAL, Z::ZOMBIE_TRAFFIC_CONE, Z::ZOMBIE_BUCKET,
		Z::ZOMBIE_POLEVAULTER, Z::ZOMBIE_FOOTBALL, Z::ZOMBIE_DOLPHIN_RIDER,
		Z::ZOMBIE_POGO, Z::ZOMBIE_BALLOON, Z::ZOMBIE_DIGGER };
	switch (mStormPlan) {
	case Plan::Armor:
		mSpawnZombieList.insert(mSpawnZombieList.end(), { Z::ZOMBIE_DOOR, Z::ZOMBIE_REINFORCED_DOOR }); break;
	case Plan::Rush:
		mSpawnZombieList.insert(mSpawnZombieList.end(), { Z::ZOMBIE_ELITE_POLEVAULTER, Z::ZOMBIE_ELITE_POGO }); break;
	case Plan::Flank:
		mSpawnZombieList.insert(mSpawnZombieList.end(), { Z::ZOMBIE_DOOR, Z::ZOMBIE_ELITE_DIGGER }); break;
	case Plan::Pool:
		mSpawnZombieList.insert(mSpawnZombieList.end(), { Z::ZOMBIE_FASTBUCKET, Z::ZOMBIE_ELITE_DOLPHIN_RIDER }); break;
	case Plan::Mixed:
		mSpawnZombieList.insert(mSpawnZombieList.end(), { Z::ZOMBIE_ELITE_POLEVAULTER,
			Z::ZOMBIE_ELITE_POGO, Z::ZOMBIE_ELITE_DIGGER, Z::ZOMBIE_ELITE_DOLPHIN_RIDER }); break;
	case Plan::Count: break;
	}
	const auto& pair = GetReinforcements(mStormPlan);
	mSpawnZombieList.insert(mSpawnZombieList.end(), { pair.first, pair.second });
}

/** 先分别亮相，精英阶段再同路配合。只占用增援批次，不挤占六路前锋。 */
int Board::SpawnStormReinforcements(int& remainingPoints, float entryX)
{
	const bool together = mCurrentWave == Third + 2 || mCurrentWave == Waves - 2;
	const bool first = together || mCurrentWave == First + 2 || mCurrentWave == Second + 4;
	const bool second = together || mCurrentWave == Second + 1;
	if (!first && !second) return 0;

	const auto& pair = GetReinforcements(mStormPlan);
	// 水路兵种只进水路，其余组合留在岸上。蹦极落点仍由它自己的选靶逻辑决定。
	std::array<int, 6> rows{};
	int count = 0;
	for (int row = 0; row < mRows; ++row) {
		if (IsPoolRow(row) != (mStormPlan == Plan::Pool)) continue;
		if (first && !IsNaturalWaveSpawnRowCompatible(pair.first, row)) continue;
		if (second && !IsNaturalWaveSpawnRowCompatible(pair.second, row)) continue;
		rows[count++] = row;
	}
	if (count == 0) return 0;
	const int row = rows[GameRandom::Range(0, count - 1)];
	const auto& data = GameDataManager::GetInstance();
	int spawned = 0;
	for (const auto type : { pair.first, pair.second }) {
		if ((type == pair.first && !first) || (type == pair.second && !second)) continue;
		const int cost = data.GetZombieWeight(type);
		if (cost <= 0 || cost > remainingPoints || mCurrentWave < data.GetZombieAppearWave(type)) continue;
		const auto actual = ResolveWaveZombieType(type);
		if (actual == Z::NUM_ZOMBIE_TYPES) continue;
		const float x = together && type == pair.first ? entryX - 0.55f * CELL_COLLIDER_SIZE_X : entryX;
		if (!CreateOrQueueWaveZombie(actual, row, x)) {
			mWaveSpawnCounts.CancelReservation(actual);
			continue;
		}
		remainingPoints -= cost;
		++spawned;
	}
	return spawned;
}

/** 只改抽取权重；出场门槛、预算、正式变异、每波限额与选行仍由通用链路处理。 */
int Board::StormPickWeight(Z type, int base) const
{
	// 已排定的援军不再参与随机抽取，避免快波重复叠加特殊能力。
	const auto& pair = GetReinforcements(mStormPlan);
	if (type == pair.first || type == pair.second) return 0;
	const bool front = type == Z::ZOMBIE_NORMAL || type == Z::ZOMBIE_TRAFFIC_CONE
		|| type == Z::ZOMBIE_BUCKET || type == Z::ZOMBIE_POLEVAULTER
		|| type == Z::ZOMBIE_FOOTBALL || type == Z::ZOMBIE_FASTBUCKET || type == Z::ZOMBIE_DOOR;
	const bool probe = type == Z::ZOMBIE_POGO || type == Z::ZOMBIE_DOLPHIN_RIDER;
	if (mCurrentWave < First) {
		if (type == Z::ZOMBIE_NORMAL || type == Z::ZOMBIE_TRAFFIC_CONE) return base;
		if (WaveTime(mCurrentWave) < Prelude) return type == Z::ZOMBIE_BUCKET ? base / 2 : 0;
		return front || probe ? base : 0;
	}
	if (mCurrentWave < Second && !front) return 0;
	if (mCurrentWave < Third && IsElite(type)) return 0;
	if (mCurrentWave >= Third ? IsElite(type) : mCurrentWave >= Second && !front)
		base *= kStageWeight;
	bool favored = false;
	switch (mStormPlan) {
	case Plan::Armor:
		favored = type == Z::ZOMBIE_BUCKET || type == Z::ZOMBIE_DOOR || type == Z::ZOMBIE_REINFORCED_DOOR; break;
	case Plan::Rush:
		favored = type == Z::ZOMBIE_FOOTBALL || type == Z::ZOMBIE_POLEVAULTER
			|| type == Z::ZOMBIE_POGO || IsElite(type); break;
	case Plan::Flank:
		favored = type == Z::ZOMBIE_DIGGER || type == Z::ZOMBIE_ELITE_DIGGER; break;
	case Plan::Pool:
		favored = type == Z::ZOMBIE_DOLPHIN_RIDER || type == Z::ZOMBIE_ELITE_DOLPHIN_RIDER; break;
	default: break;
	}
	return favored ? base * kPlanWeight : base;
}

float Board::GetStormElapsed() const
{
	if (!MiniGame::IsStorm(mLevel)) return 0.0f;
	return std::clamp(WaveTime(mCurrentWave + 1) - mZombieCountDown, 0.0f, End);
}

bool Board::IsStormCalm() const
{
	return MiniGame::IsStorm(mLevel) && mCurrentWave < First && GetStormElapsed() >= Calm;
}

/** 音乐保持走带，不触碰玩家音量。短暂留白后，雷声先落，鼓组再接回。 */
float Board::GetStormMusicGain() const
{
	const float t = GetStormElapsed();
	const auto smooth = [](float x) {
		x = std::clamp(x, 0.0f, 1.0f);
		return x * x * (3.0f - 2.0f * x);
	};
	if (t < Calm - kFadeLead) return 1.0f;
	// 旋律先退到雨声后面，低音量的尾段再缓慢消失，留出最后十几秒的安静。
	if (t < Calm + kFadeKnee)
		return kTailGain + (1.0f - kTailGain) * smooth((Calm + kFadeKnee - t) / (kFadeLead + kFadeKnee));
	if (t < Assault) return kTailGain * smooth(1.0f - (t - Calm - kFadeKnee) / kTailSeconds);
	return smooth((t - Assault - kThunderLead) / kReturnSeconds);
}

/** 两次远闪共用一片剪影，第二次较长；不改变逐格照明和索敌资格。 */
float Board::GetStormSilhouetteFlash() const
{
	const float t = GetStormElapsed() - Flash;
	if (t < 0.0f || t > 1.35f) return 0.0f;
	if (t < 0.36f) return std::max(0.0f, 0.7f - t * 3.0f);
	const float x = (1.35f - t) / 0.99f;
	return x * (2.0f - x);
}

/** 总攻前只安排间歇小雨和试探期中雨，保留自然雾势；避免随机强台风抢走终局的反差。 */
void Board::UpdateStormPreludeWeather(float deltaTime)
{
	const float t = GetStormElapsed();
	const auto phase = std::ranges::find_if(kPreludeWeather, [t](auto stage) { return t < stage.end; });
	if (phase == std::end(kPreludeWeather)) return;
	const auto [until, rain] = *phase;
	if (rain != mRainIntensity) {
		if (rain == RainIntensity::CLEAR) EndRain();
		else BeginRain(rain, until - t, false, false, false);
	}
	mWeatherTimer = until - t;
	if (rain == RainIntensity::CLEAR) return;
	if (!IsRainEffectEmitting()) {
		mRainVisualActive = false;
		EmitRainEffect(mWeatherTimer);
	}
	UpdateRainGroundSplash(deltaTime);
}

/** 保留跨步余量，清怪和旗帜均不改时限。所有一次性声效只在穿过时间边界时触发。 */
void Board::UpdateStormSiege(float deltaTime)
{
	if (deltaTime <= 0.0f || mCurrentWave >= Waves) return;
	const float before = GetStormElapsed();
	if (!GameAPP::mDevSpawnPaused) mZombieCountDown -= deltaTime;
	while (mZombieCountDown <= 0.0f && mCurrentWave < Waves) {
		const float overrun = -mZombieCountDown;
		SummonNextWave();
		if (mCurrentWave < Waves) mZombieCountDown -= overrun;
	}
	const float after = GetStormElapsed();
	if (mCurrentWave < First && !mTrophySpawned) UpdateStormPreludeWeather(deltaTime);
	const auto crossed = [before, after](float at) { return before < at && after >= at; };
	if (crossed(Prelude + 13.0f) || crossed(Calm - 12.0f) || crossed(Flash + 0.8f))
		AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_THUNDER, kDistantThunder);
	if (crossed(Calm)) {
		mFogWeather.SetFixedWeather(FogWeatherIntensity::DENSE, Assault - Calm, true);
	}
	if (crossed(Assault)) {
		PlayWeatherThunder();
		AudioSystem::StartMusicBurst();
	}
	AudioSystem::SetMusicSceneGain(GetStormMusicGain());
}
