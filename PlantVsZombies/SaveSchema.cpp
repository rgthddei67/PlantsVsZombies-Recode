#include "SaveSchema.h"
#include "Game/Plant/PlantType.h"
#include "Game/Zombie/ZombieType.h"
#include "Game/Bullet/BulletType.h"
#include "Game/AI/ColdStorageTrialPersistence.h"

#include <algorithm>
#include <cmath>
#include <bit>
#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>
#include <utility>

namespace {
	enum class DocumentKind {
		Player,
		Level,
	};
	constexpr double kTrialLegacyMaxElapsed = 10000000; // 与正式Board读档一致的最大游戏秒，非法旧时钟不能生成试验权限

	/** 迁移仅接受真实账本的整数类型；缺失的旧计数按正式空账本零处理，不截断非法值。 */
	bool ReadTrialMigrationCounter(const nlohmann::json& ice,const char* key,int& result)
	{
		if(!ice.contains(key)) {result=0;return true;}
		const auto& value=ice.at(key);
		if(value.is_number_unsigned()) {
			const auto number=value.get<std::uint64_t>();
			if(number>ColdStorageTrials::MaximumCounter) return false;
			result=static_cast<int>(number);return true;
		}
		if(!value.is_number_integer()) return false;
		const auto number=value.get<std::int64_t>();
		if(number<0 || number>ColdStorageTrials::MaximumCounter) return false;
		result=static_cast<int>(number);return true;
	}

	/** v30只知道最新付费波；由共用校验器保留累计收支，坏记录只能关闭试验而不能清空重开。 */
	void MigrateTrialPaidWaves(nlohmann::json& ice)
	{
		if(!ice.is_object() || !ice.contains("boundedTrials")) return;
		auto& history=ice["boundedTrials"];
		int wave=0,spent=0,production=0;
		bool valid=ReadTrialMigrationCounter(ice,"decisions",wave)
			&& ReadTrialMigrationCounter(ice,"spent",spent)
			&& ReadTrialMigrationCounter(ice,"workerIncome",production);
		double elapsed=0;
		if(ice.contains("elapsed")) {
			if(!ice.at("elapsed").is_number()) valid=false;
			else elapsed=ice.at("elapsed").get<double>();
		}
		valid=valid && (std::bit_cast<std::uint64_t>(elapsed)&0x7ff0000000000000ULL)!=0x7ff0000000000000ULL
			&& elapsed>=0 && elapsed<=kTrialLegacyMaxElapsed;
		if((!valid || !ColdStorageTrials::MigrateLegacyV30(history,wave,static_cast<float>(elapsed),spent,production))
			&& history.is_object()) history["disabled"]=true;
	}

	bool ReadSchemaVersion(const nlohmann::json& document, int currentVersion,
		const char* documentName, int& version, std::string& error)
	{
		if (!document.is_object()) {
			error = std::string(documentName) + "存档根节点必须是对象";
			return false;
		}
		if (!document.contains("schemaVersion")) {
			version = 0;
			return true;
		}

		const auto& value = document["schemaVersion"];
		if (value.is_number_unsigned()) {
			const std::uint64_t raw = value.get<std::uint64_t>();
			if (raw > static_cast<std::uint64_t>(currentVersion)) {
				error = std::string(documentName) + "存档来自更高版本";
				return false;
			}
			version = static_cast<int>(raw);
			return true;
		}
		if (!value.is_number_integer()) {
			error = std::string(documentName) + "存档 schemaVersion 必须是整数";
			return false;
		}

		const std::int64_t raw = value.get<std::int64_t>();
		if (raw < 0) {
			error = std::string(documentName) + "存档 schemaVersion 不能为负数";
			return false;
		}
		if (raw > currentVersion) {
			error = std::string(documentName) + "存档来自更高版本";
			return false;
		}
		version = static_cast<int>(raw);
		return true;
	}

	/** 为已经通关 3-8 的旧玩家补发前移后的毒囊射手，且不重复已有卡片。 */
	void MigrateMovedToxicPeaReward(nlohmann::json& document)
	{
		constexpr int kFirstLevelAfterReward = 27; // 3-8 通关后推进到的内部冒险关卡
		if (!document.contains("adventureLevel") ||
			!document["adventureLevel"].is_number_integer() ||
			document["adventureLevel"].get<int>() < kFirstLevelAfterReward ||
			!document.contains("havecards") || !document["havecards"].is_array()) {
			return;
		}

		auto& cards = document["havecards"];
		const int reward = static_cast<int>(PlantType::PLANT_TOXICPEASHOOTER);
		const bool alreadyOwned = std::any_of(cards.begin(), cards.end(),
			[](const nlohmann::json& card) {
				return card.is_number_integer() && card.get<int>() ==
					static_cast<int>(PlantType::PLANT_TOXICPEASHOOTER);
			});
		if (!alreadyOwned) cards.push_back(reward);
	}

	constexpr int kLegacyCommittedPhase = 3; // v11 祭司与钟匠的一次性 COMMITTED 阶段值
	constexpr int kRepeatableCooldownPhase = 5; // v12 新增且不改写旧阶段编号的循环冷却值
	constexpr float kAuroraPriestCooldownSeconds = 5.0f; // 祭司旧提交态迁移后的完整循环冷却
	constexpr float kPolarClockmakerCooldownSeconds = 10.0f; // 钟匠旧提交态迁移后的完整循环冷却

	/** 将 v11 一次性提交态升级为可重复技能的完整冷却，并同步活动时间锚中的能力快照。 */
	void MigrateRepeatableFinaleCooldowns(nlohmann::json& document)
	{
		auto getCooldown = [](int zombieType) {
			if (zombieType == static_cast<int>(ZombieType::ZOMBIE_AURORA_PRIEST)) {
				return kAuroraPriestCooldownSeconds;
			}
			if (zombieType == static_cast<int>(ZombieType::ZOMBIE_POLAR_CLOCKMAKER)) {
				return kPolarClockmakerCooldownSeconds;
			}
			return 0.0f;
		};

		if (document.contains("zombies") && document["zombies"].is_array()) {
			for (auto& zombie : document["zombies"]) {
				if (!zombie.is_object() || !zombie.contains("type")
					|| !zombie["type"].is_number_integer()
					|| !zombie.contains("extraData") || !zombie["extraData"].is_object()) {
					continue;
				}
				const int type = zombie["type"].get<int>();
				const float cooldown = getCooldown(type);
				if (cooldown <= 0.0f) continue;
				auto& extraData = zombie["extraData"];
				const char* phaseKey = type == static_cast<int>(
					ZombieType::ZOMBIE_AURORA_PRIEST) ? "ritualPhase" : "clockPhase";
				const char* remainingKey = type == static_cast<int>(
					ZombieType::ZOMBIE_AURORA_PRIEST) ? "ritualRemaining" : "clockRemaining";
				if (extraData.contains(phaseKey) && extraData[phaseKey].is_number_integer()
					&& extraData[phaseKey].get<int>() == kLegacyCommittedPhase) {
					extraData[phaseKey] = kRepeatableCooldownPhase;
					extraData[remainingKey] = cooldown;
				}
			}
		}

		if (!document.contains("temporalAnchors")
			|| !document["temporalAnchors"].is_array()) return;
		for (auto& anchor : document["temporalAnchors"]) {
			if (!anchor.is_object() || !anchor.contains("targets")
				|| !anchor["targets"].is_array()) continue;
			for (auto& target : anchor["targets"]) {
				const auto abilityValid = target.is_object()
					? target.find("abilityStateValid") : target.end();
				if (!target.is_object() || abilityValid == target.end()
					|| !abilityValid->is_boolean() || !abilityValid->get<bool>()
					|| !target.contains("type") || !target["type"].is_number_integer()
					|| !target.contains("abilityPhase")
					|| !target["abilityPhase"].is_number_integer()
					|| target["abilityPhase"].get<int>() != kLegacyCommittedPhase) {
					continue;
				}
				const float cooldown = getCooldown(target["type"].get<int>());
				if (cooldown <= 0.0f) continue;
				target["abilityPhase"] = kRepeatableCooldownPhase;
				target["abilityRemaining"] = cooldown;
			}
		}
	}

	/** 在副本上按文档类型执行迁移，全部成功后才提交，避免失败留下半迁移文档。 */
	bool UpgradeDocument(nlohmann::json& document, int currentVersion,
		const char* documentName, DocumentKind kind, std::string& error)
	{
		error.clear();
		int version = 0;
		if (!ReadSchemaVersion(document, currentVersion,
			documentName, version, error)) {
			return false;
		}

		nlohmann::json upgraded = document;
		while (version < currentVersion) {
			switch (version) {
			case 0:
				// v1 只建立显式版本入口；历史字段与缺省兼容规则保持不变。
				version = 1;
				upgraded["schemaVersion"] = version;
				break;
			case 1:
				if (kind == DocumentKind::Player) {
					// 玩家 v2 对已通关 3-8 的旧档补发前移后的植物奖励。
					MigrateMovedToxicPeaReward(upgraded);
				}
				// 关卡 v2 加入四大关雾势字段；旧档由关卡上下文重建，迁移层不伪造状态。
				version = 2;
				upgraded["schemaVersion"] = version;
				break;
			case 2: {
				if (kind == DocumentKind::Player) {
					// 玩家 v3 新增高级暂停设置；旧玩家默认进入更严格的普通暂停。
					if (!upgraded.contains("advancedPauseEnabled")) {
						upgraded["advancedPauseEnabled"] = false;
					}
				}
				else {
					// 关卡 v3 把旧 CLEAR/DENSE 二态扩成 DEFAULT/SMALL/NORMAL/DENSE，保留旧档视觉强度。
					constexpr const char* kFogIntensityKeys[] = {
						"fogWeatherIntensity",
						"forecastFogWeatherIntensity",
						"actualForecastFogWeatherIntensity",
					};
					for (const char* key : kFogIntensityKeys) {
						if (!upgraded.contains(key) || !upgraded[key].is_number_integer()) continue;
						const int oldValue = upgraded[key].get<int>();
						if (oldValue == 0) upgraded[key] = 1;      // 旧 CLEAR 是双层并扩 1 格，对应小雾
						else if (oldValue == 1) upgraded[key] = 3; // 旧 DENSE 仍是大雾
					}
				}
				version = 3;
				upgraded["schemaVersion"] = version;
				break;
			}
			case 3:
				if (kind == DocumentKind::Player) {
					if (!upgraded.contains("lastSelectedCards")) {
						// 玩家 v4 新增上次已提交的选卡；旧档从空记录开始，不猜测历史关卡卡组。
						upgraded["lastSelectedCards"] = nlohmann::json::array();
					}
				}
				else {
					// 关卡 v4 新增冰裂钻机每波预算和独立地裂；旧档没有已提交威胁，从单位元恢复。
					if (!upgraded.contains("iceCrackDrillsSpawnedThisWave")) {
						upgraded["iceCrackDrillsSpawnedThisWave"] = 0;
					}
					if (!upgraded.contains("groundRifts")) {
						upgraded["groundRifts"] = nlohmann::json::array();
					}
				}
				version = 4;
				upgraded["schemaVersion"] = version;
				break;
			case 4:
				if (kind == DocumentKind::Player) {
					if (!upgraded.contains("crazyDaveTutorialsSeen")) {
						// 玩家 v5 新增按冒险关卡号保存的戴夫闲聊已读集合；旧档从未读开始。
						upgraded["crazyDaveTutorialsSeen"] = nlohmann::json::array();
					}
				}
				else {
					// 关卡 v5 保存整栏天气干扰结果与气象干扰僵尸每波名额；旧档均从单位元恢复。
					if (!upgraded.contains("weatherForecastDisrupted")) {
						upgraded["weatherForecastDisrupted"] = false;
					}
					if (!upgraded.contains("fogWeatherForecastDisrupted")) {
						upgraded["fogWeatherForecastDisrupted"] = false;
					}
					if (!upgraded.contains("weatherJammersSpawnedThisWave")) {
						upgraded["weatherJammersSpawnedThisWave"] = 0;
					}
				}
				version = 5;
				upgraded["schemaVersion"] = version;
				break;
			case 5:
				if (kind == DocumentKind::Player && !upgraded.contains("coldStorageHabits"))
					upgraded["coldStorageHabits"] = {0.0, 0.0, 0.0, 0.0};
				if (kind == DocumentKind::Level
					&& !upgraded.contains("redeyeGargantuarsSpawnedThisWave")) {
					// 关卡 v6 增加冒险红眼每波上限计数；旧档从尚未消费的单位元恢复。
					upgraded["redeyeGargantuarsSpawnedThisWave"] = 0;
				}
				version = 6;
				upgraded["schemaVersion"] = version;
				break;
			case 6:
				if(kind==DocumentKind::Player) upgraded["stationCounterTutorialsSeen"]=0;
				if (kind == DocumentKind::Level
					&& !upgraded.contains("openingColdWavePlanInitialized")) {
					// 关卡 v7 新增 7-8/7-9 开幕寒潮标志；旧档默认仍有一次开幕事件可消费。
					upgraded["openingColdWavePlanInitialized"] = false;
				}
				version = 7;
				upgraded["schemaVersion"] = version;
				break;

			case 7:
				if (kind == DocumentKind::Player && upgraded.contains("adventureLevel")
					&& upgraded["adventureLevel"].is_number_integer() && upgraded["adventureLevel"].get<int>()>=93
					&& upgraded.contains("havecards") && upgraded["havecards"].is_array()) {
					// 已通关11-2的旧玩家补领新奖励；不强制重打，也不重复添加。
					const int reward=static_cast<int>(PlantType::PLANT_THUNDERFLOWER);
					auto& cards=upgraded["havecards"];
					if (std::find(cards.begin(),cards.end(),reward)==cards.end()) cards.push_back(reward);
				}
				if (kind == DocumentKind::Level) {
					// 关卡 v8 新增极夜环境计划；旧档只标记未初始化，由目标背景确定性建立首轮。
					if (!upgraded.contains("polarNightInitialized")) {
						upgraded["polarNightInitialized"] = false;
					}
					if (!upgraded.contains("snowHoles")) {
						upgraded["snowHoles"] = nlohmann::json::array();
					}
					if (!upgraded.contains("pendingSnowHoleSpawns")) {
						upgraded["pendingSnowHoleSpawns"] = nlohmann::json::array();
					}
				}
				version = 8;
				upgraded["schemaVersion"] = version;
				break;
			case 8:
                if(kind==DocumentKind::Player && upgraded.value("adventureLevel",0)>=95
                    && upgraded.contains("havecards") && upgraded["havecards"].is_array()) {
                    // 旧玩家已完成11-4时补领棉花，按稳定植物ID去重。
                    const int reward=static_cast<int>(PlantType::PLANT_MENDINGCOTTON);
                    auto& cards=upgraded["havecards"];
                    if(std::find(cards.begin(),cards.end(),reward)==cards.end()) cards.push_back(reward);
                }
				if (kind == DocumentKind::Level) {
					// 关卡 v9 保存适应头盔出怪预算与在途弹丸来源；旧档均从未提交单位元恢复。
					if (!upgraded.contains("adaptiveHelmetsSpawnedThisWave")) {
						upgraded["adaptiveHelmetsSpawnedThisWave"] = 0;
					}
					if (!upgraded.contains("adaptiveHelmetTutorialWaveSpawned")) {
						upgraded["adaptiveHelmetTutorialWaveSpawned"] = false;
					}
					if (upgraded.contains("bullets") && upgraded["bullets"].is_array()) {
						for (auto& bullet : upgraded["bullets"]) {
							if (!bullet.is_object()) continue;
							if (!bullet.contains("plantOriginKind")) {
								bullet["plantOriginKind"] = 0;
							}
							if (!bullet.contains("plantOriginLineage")) {
								bullet["plantOriginLineage"] =
									static_cast<int>(PlantType::NUM_PLANT_TYPES);
							}
						}
					}
				}
				version = 9;
				upgraded["schemaVersion"] = version;
				break;
			case 9:
				if (kind == DocumentKind::Player) {
					// 玩家 v10 独立记录入场选择/说明；不能用戴夫已读或冒险进度猜测玩家曾确认。
					if (!upgraded.contains("firstAreaEntryChoiceMade"))
						upgraded["firstAreaEntryChoiceMade"] = false;
					if (!upgraded.contains("coldStorageEntryNoticeSeen"))
						upgraded["coldStorageEntryNoticeSeen"] = false;
					if (!upgraded.contains("weatherStationEntryNoticeSeen"))
						upgraded["weatherStationEntryNoticeSeen"] = false;
				}
				if (kind == DocumentKind::Level) {
					// 关卡 v10 新增 8-7/8-8 独立裂隙、时间锚与曙光导航；旧档从单位元恢复。
					if (!upgraded.contains("pendingAuroraRifts"))
						upgraded["pendingAuroraRifts"] = nlohmann::json::array();
					if (!upgraded.contains("temporalAnchors"))
						upgraded["temporalAnchors"] = nlohmann::json::array();
					if (!upgraded.contains("dawnNavigationTimer"))
						upgraded["dawnNavigationTimer"] = 0.0f;
				}
				version = 10;
				upgraded["schemaVersion"] = version;
				break;
			case 10:
                if(kind==DocumentKind::Player && upgraded.value("adventureLevel",0)>=96
                    && upgraded.contains("havecards") && upgraded["havecards"].is_array()) {
                    auto& cards=upgraded["havecards"];const int id=static_cast<int>(PlantType::PLANT_RAINBAMBOO);
                    if(std::find(cards.begin(),cards.end(),id)==cards.end()) cards.push_back(id);
                }
				if (kind == DocumentKind::Level
					&& upgraded.contains("temporalAnchors")
					&& upgraded["temporalAnchors"].is_array()) {
					// 关卡 v11 为时间锚加入品种能力快照；旧锚保留只认 submitted 的原语义。
					for (auto& anchor : upgraded["temporalAnchors"]) {
						if (!anchor.is_object() || !anchor.contains("targets")
							|| !anchor["targets"].is_array()) continue;
						for (auto& target : anchor["targets"]) {
							if (!target.is_object()) continue;
							if (!target.contains("abilityStateValid"))
								target["abilityStateValid"] = false;
							if (!target.contains("abilityPhase")) target["abilityPhase"] = -1;
							if (!target.contains("abilityRemaining"))
								target["abilityRemaining"] = 0.0f;
						}
					}
				}
				version = 11;
				upgraded["schemaVersion"] = version;
				break;
			case 11:
                // 已完成12-2的旧玩家补领莲蓬，未通关与已有卡保持不变。
                if (kind == DocumentKind::Player && upgraded.value("adventureLevel", 0) >= 102
                    && upgraded.contains("havecards") && upgraded["havecards"].is_array()) {
                    const int reward = static_cast<int>(PlantType::PLANT_LOTUSPULT);
                    auto& cards = upgraded["havecards"];
                    if (std::find(cards.begin(), cards.end(), reward) == cards.end()) cards.push_back(reward);
                }
				if (kind == DocumentKind::Level) {
					// 关卡 v12 把压轴僵尸的永久提交态升级为从提交边沿开始的循环冷却。
					MigrateRepeatableFinaleCooldowns(upgraded);
				}
				version = 12;
				upgraded["schemaVersion"] = version;
				break;
			case 12:
                // 玩家v13补领已完成12-4的刺莲；不提前解锁、不推进关卡，重复迁移不重复发卡。
                if (kind == DocumentKind::Player && upgraded.value("adventureLevel", 0) >= 104
                    && upgraded.contains("havecards") && upgraded["havecards"].is_array()) {
                    const int reward = static_cast<int>(PlantType::PLANT_THORNLILY);
                    auto& cards = upgraded["havecards"];
                    if (std::find(cards.begin(), cards.end(), reward) == cards.end()) cards.push_back(reward);
                }
				// v13新增矿道存档；旧关的玩法字段保持原样，缺省行进格由 Zombie 加载时补 -1。
				version = 13;
				upgraded["schemaVersion"] = version;
				break;
			case 13:
                // 玩家v14补领已通关12-6的浮光葵，不推进进度且不重复发卡。
                if (kind == DocumentKind::Player && upgraded.value("adventureLevel", 0) >= 106
                    && upgraded.contains("havecards") && upgraded["havecards"].is_array()) {
                    const int reward = static_cast<int>(PlantType::PLANT_FLOATSUNFLOWER);
                    auto& cards = upgraded["havecards"];
                    if (std::find(cards.begin(), cards.end(), reward) == cards.end()) cards.push_back(reward);
                }
				// v14 按来源保存鼓舞，旧档没有已提交鼓舞或鼓手投放。
				if (kind == DocumentKind::Level) {
					if (!upgraded.contains("crystalDrummersSpawnedThisWave")) upgraded["crystalDrummersSpawnedThisWave"] = 0;
					if (upgraded.contains("zombies") && upgraded["zombies"].is_array())
						for (auto& zombie : upgraded["zombies"])
							if (zombie.is_object() && !zombie.contains("drumInspiration")) zombie["drumInspiration"] = nlohmann::json::array();
				}
				version = 14;
				upgraded["schemaVersion"] = version;
				break;
			case 14:
				// 玩家 v15 将工坊提示记录放到玩家档；旧基地的提醒进度在成功恢复后继承。
				if (kind == DocumentKind::Player && !upgraded.contains("workshopTutorialsSeen"))
					upgraded["workshopTutorialsSeen"] = nlohmann::json::array();
				// v15 冻结矿道布局版本；旧关继续旧矿道，重开才进入新布局。
				if (kind == DocumentKind::Level && upgraded.contains("mine") && upgraded["mine"].is_object())
					upgraded["mine"]["layoutRevision"] = 0;
				version = 15;
				upgraded["schemaVersion"] = version;
				break;
			case 15:
				if (kind == DocumentKind::Player && !upgraded.contains("workshopLayouts"))
					upgraded["workshopLayouts"] = nlohmann::json::array();
				// v16 可保存补强岩墙模板；保留旧布局字段，并让不认识版本2的旧程序拒绝新档。
				version = 16;
				upgraded["schemaVersion"] = version;
				break;
			case 16:
				if (!upgraded.contains("coldStorage")) upgraded["coldStorage"] = nlohmann::json::object();
				version = 17;
				upgraded["schemaVersion"] = version;
				break;
			case 17:
				// v18 保存总攻冷却与观望时长；旧档允许正常决策，不改已付款队伍和资源。
				if (upgraded.contains("coldStorage") && upgraded["coldStorage"].is_object() && !upgraded["coldStorage"].empty()) {
					upgraded["coldStorage"]["assaultCooldown"] = 0.0f;
					upgraded["coldStorage"]["dispatchQuietSeconds"] = 0.0f;
				}
				version = 18;
				upgraded["schemaVersion"] = version;
				break;
			case 18:
				// v19 保存双方技能事务；旧档没有减费或已付款清除，不能虚构扣款、目标或冷却。
				if (kind == DocumentKind::Level && upgraded.contains("coldStorage")
					&& upgraded["coldStorage"].is_object() && !upgraded["coldStorage"].empty()) {
					auto& ice = upgraded["coldStorage"];
					ice["discountRemaining"] = 0.0f;
					ice["strikeCooldownRemaining"] = 0.0f;
					ice["strikeTargetID"] = -1;
					ice["strikeAimRemaining"] = 0.0f;
				}
				version = 19;
				upgraded["schemaVersion"] = version;
				break;
			case 19:
				// v20 单局战前支援；旧档不追补增益，不重置钱包或已消耗的准备时间。
				if (kind == DocumentKind::Level && upgraded.contains("coldStorage")
					&& upgraded["coldStorage"].is_object() && !upgraded["coldStorage"].empty())
					upgraded["coldStorage"]["openingBonus"] = 0;
				version = 20;
				upgraded["schemaVersion"] = version;
				break;
			case 20:
				// v21 支援组合和完成状态；旧单选保留，不能把冷却编号3误解为两项位图。
				if (kind == DocumentKind::Level && upgraded.contains("coldStorage")
					&& upgraded["coldStorage"].is_object() && !upgraded["coldStorage"].empty()) {
					auto& ice = upgraded["coldStorage"];
					const int choice = ice.value("openingBonus", 0);
					ice["openingBonusMask"] = choice >= 1 && choice <= 3 ? 1 << (choice - 1) : 0;
					ice["openingBonusSelectionComplete"] = choice != -1;
					ice.erase("openingBonus");
				}
				version = 21;
				upgraded["schemaVersion"] = version;
				break;
			case 21:
				// v22 护体与修复独立持久化；旧档不能恢复更早版本已经删除的无敌。
				if (kind == DocumentKind::Level && upgraded.contains("plants") && upgraded["plants"].is_array()) {
					for (auto& plant : upgraded["plants"]) {
						if (!plant.is_object() || plant.value("type", -1) != static_cast<int>(PlantType::PLANT_ICESTORAGENUT)) continue;
						auto& extra = plant["extraData"];
						if (!extra.is_object()) extra = nlohmann::json::object();
						extra.erase("nutInvulnerableRemaining");
						extra["nutProtection"] = {{"invulnerable", 0.0f}, {"cooldown", 0.0f}, {"hits", nlohmann::json::array()}};
					}
				}
				version = 22;
				upgraded["schemaVersion"] = version;
				break;
			case 22:
				// v23 保留已消耗的精英累计次数；旧局没有已付费时间干扰。
				if (kind == DocumentKind::Level && upgraded.contains("coldStorage")
					&& upgraded["coldStorage"].is_object() && !upgraded["coldStorage"].empty()) {
					upgraded["coldStorage"]["interferenceRemaining"] = 0.0f;
					upgraded["coldStorage"]["interferenceCooldownRemaining"] = 0.0f;
				}
				version = 23;
				upgraded["schemaVersion"] = version;
				break;
			case 23:
				if (kind == DocumentKind::Level) upgraded["weatherStation"] = nlohmann::json::object();
				version = 24; upgraded["schemaVersion"] = version;
				break;

			case 24:
				// v25 旧局没有雷鸣花控制，目标抗性默认中性；电荷麻痹继续保留。
				if (kind == DocumentKind::Level && upgraded.contains("zombies") && upgraded["zombies"].is_array())
					for (auto& zombie : upgraded["zombies"]) if (zombie.is_object()) zombie["thunderResistanceTimer"] = 0.0f;
				version = 25; upgraded["schemaVersion"] = version;
				break;
			case 25:
				// v26 标记同批多目标已付款打击；旧档保留主目标与余时，不制造额外枪或收费。
				if(kind==DocumentKind::Level && upgraded.contains("coldStorage") && upgraded["coldStorage"].is_object() && !upgraded["coldStorage"].empty())
					upgraded["coldStorage"]["strikeAdditionalTargetIDs"]=nlohmann::json::array();
				version=26; upgraded["schemaVersion"]=version;
				break;
			case 26:
				// v27 旧局没有可核实的空场试攻历史；给予新观察窗口，不追溯扣费或直接全力进攻。
				if(kind==DocumentKind::Level && upgraded.contains("coldStorage") && upgraded["coldStorage"].is_object() && !upgraded["coldStorage"].empty()) {
					auto& ice=upgraded["coldStorage"];
					for(const auto* key:{"emptyWaitSeconds","stallProbeRounds","stallProbeSpent"})
						if(!ice.contains(key)) ice[key]=0;
					if(!ice.contains("stallStartWorkerIncome")) ice["stallStartWorkerIncome"]=ice.value("workerIncome",0);
					if(!ice.contains("stallStartKillIncome")) ice["stallStartKillIncome"]=ice.value("killIncome",0);
				}
				version=27; upgraded["schemaVersion"]=version;
				break;
            case 27:
                if(kind==DocumentKind::Level) {
                    for(auto& plant:upgraded["plants"]) if(plant.is_object()) plant["floodSlowRemaining"]=0.0f;
                    for(auto& bullet:upgraded["bullets"]) if(bullet.is_object()) {
                        bullet["bambooHitIDs"]=nlohmann::json::array();bullet["floodCharmed"]=false;
                    }
                }
                version=28;upgraded["schemaVersion"]=version;break;
			case 28:
				// v29 不从旧总击杀收入猜测部队战果；已付试攻和技能事务全部保留。
				if(kind==DocumentKind::Level && upgraded.contains("coldStorage") && upgraded["coldStorage"].is_object() && !upgraded["coldStorage"].empty()) {
					auto& ice=upgraded["coldStorage"];
					if(!ice.contains("troopPlantKills")) ice["troopPlantKills"]=0;
					if(!ice.contains("stallStartTroopPlantKills")) ice["stallStartTroopPlantKills"]=0;
				}
				version=29;upgraded["schemaVersion"]=version;break;
			case 29:
				// v30 旧试攻次数不再升级为全押权限；真实账本/队列原样保留，未知假设历史不伪造结果。
				if(kind==DocumentKind::Level && upgraded.contains("coldStorage") && upgraded["coldStorage"].is_object()
					&& !upgraded["coldStorage"].empty() && !upgraded["coldStorage"].contains("boundedTrials"))
					upgraded["coldStorage"]["boundedTrials"]={{"disabled",false},{"records",nlohmann::json::array()}};
				version=30;upgraded["schemaVersion"]=version;break;
			case 30:
				if(kind==DocumentKind::Level && upgraded.contains("coldStorage"))
					MigrateTrialPaidWaves(upgraded["coldStorage"]);
				version=31;upgraded["schemaVersion"]=version;break;
			case 31:
				// 旧档最多只保存90秒的全来源无击杀时间，不能从总局长臆测五分钟部队历史。
				if(kind==DocumentKind::Level && upgraded.contains("coldStorage") && upgraded["coldStorage"].is_object()
					&& !upgraded["coldStorage"].empty() && !upgraded["coldStorage"].contains("troopNoKillSeconds")) {
					auto& ice=upgraded["coldStorage"];
					const auto old=ice.find("plantKillIdleSeconds");
					const float seconds=old!=ice.end() && old->is_number() ? old->get<float>() : 0;
					ice["troopNoKillSeconds"]=std::isfinite(seconds) ? std::clamp(seconds,0.0f,90.0f) : 0;
				}
				version=32;upgraded["schemaVersion"]=version;break;
			case 32:
				// 旧星弹没有发射高度。null 明确表示未知，由创建入口按保存位置重建，不能猜原植物格位。
				if (kind == DocumentKind::Level && upgraded.contains("bullets") && upgraded["bullets"].is_array()) {
					for (auto& bullet : upgraded["bullets"]) {
						if (bullet.is_object() && bullet.value("type", -1) == static_cast<int>(BulletType::BULLET_STAR)
							&& !bullet.contains("starRoofReferenceY")) bullet["starRoofReferenceY"] = nullptr;
					}
				}
				version = 33; upgraded["schemaVersion"] = version; break;
			case 33:
				// 旧档未记录是否已点击，不能仅凭坐标推断；保持旧档的可领取语义。
				if (kind == DocumentKind::Level && upgraded.contains("suns") && upgraded["suns"].is_array()) {
					for (auto& sun : upgraded["suns"]) {
						if (sun.is_object() && !sun.contains("collected")) sun["collected"] = false;
					}
				}
				version = 34; upgraded["schemaVersion"] = version; break;
			case 34:
				// 旧局沿用原指挥官；不重置已经付款的部队、天气或技能，也不补发新局选择。
				if (kind == DocumentKind::Level && upgraded.contains("coldStorage")
					&& upgraded["coldStorage"].is_object() && !upgraded["coldStorage"].empty()) {
					auto& ice = upgraded["coldStorage"];
					ice["randomSpawns"] = false;
					ice["randomWeatherRemaining"] = 45.0f;
				}
				version = 35; upgraded["schemaVersion"] = version; break;
            case 35:
                // 旧档没有锚藕束缚；只填中性关系，不推测来源或补发控制。
                if (kind == DocumentKind::Level && upgraded.contains("zombies") && upgraded["zombies"].is_array()) {
                    for (auto& zombie : upgraded["zombies"]) if (zombie.is_object() && !zombie.contains("anchorRoot"))
                        zombie["anchorRoot"] = {{"plantID", -1024}, {"remaining", 0.0f}, {"immunity", 0.0f}};
                }
                version = 36; upgraded["schemaVersion"] = version; break;
            case 36:
                // 已在进行的旧局从原水岸开始，不回补历史降雨或受灾时间。
                if (kind == DocumentKind::Level) {
                    upgraded["watersideFlood"] = {{"water", 0.0f}};
                    if (upgraded.contains("plants") && upgraded["plants"].is_array())
                        for (auto& plant : upgraded["plants"]) if (plant.is_object())
                            plant["watersideHazard"] = {{"kind", 0}, {"elapsed", 0.0f}};
                }
                version = 37; upgraded["schemaVersion"] = version; break;
            case 37:
                // 保留旧水位，不回补历史溢流；花盆基座由恢复时的类型与地图资格重建。
                if (kind == DocumentKind::Level) {
                    auto& flood = upgraded["watersideFlood"];
                    if (!flood.is_object()) flood = {{"water", 0.0f}};
                    flood["overflow"] = 0.0f;
                    flood["warningRemaining"] = 0.0f;
                    flood["targets"] = nlohmann::json::array();
                    flood["surgeCount"] = 0;
                }
                version = 38; upgraded["schemaVersion"] = version; break;
            case 38:
                // 旧局没有打捞配额或莲子弹；只补零台账，不补生或改写其他在途弹丸。
                if (kind == DocumentKind::Level) upgraded["salvageZombiesSpawnedThisWave"] = 0;
                version = 39; upgraded["schemaVersion"] = version; break;
            case 39:
                // 旧工程船只续接已预警的单炮；不凭半血状态插入追击或补发历史增援。
                if (kind == DocumentKind::Level && upgraded.contains("zombies") && upgraded["zombies"].is_array()) {
                    for (auto& zombie : upgraded["zombies"]) {
                        if (!zombie.is_object() || zombie.value("type", -1) != static_cast<int>(ZombieType::ZOMBIE_ENGINEERING_SHIP)
                            || !zombie.contains("extraData") || !zombie["extraData"].is_object()) continue;
                        auto& extra = zombie["extraData"];
                        extra["shipVolleyShotsRemaining"] = extra.value("shipPhase", 0) == 1 ? 1 : 0;
                    }
                }
                version = 40; upgraded["schemaVersion"] = version; break;
			case 40:
                // 旧弹丸保持原伤害和弹型，不追溯补上机枪穿透或火炬增幅。
                if (kind == DocumentKind::Level && upgraded.contains("bullets") && upgraded["bullets"].is_array())
                    for (auto& bullet : upgraded["bullets"]) if (bullet.is_object()) {
                        bullet["workshopHeavyShot"] = false;
                        bullet["workshopFlamedShot"] = false;
                        bullet["workshopHitZombieIDs"] = nlohmann::json::array();
                    }
                version = 41; upgraded["schemaVersion"] = version; break;
			case 41:
				// 旧局保留现有阳光、波次与阵形；新加入的向阳空地从零积累，不补发历史收益。
				if (kind == DocumentKind::Level) upgraded["sunlitGround"] = nlohmann::json::array();
				version = 42; upgraded["schemaVersion"] = version; break;
			case 42:
				// 旧关卡没有玩家僵尸卡组与脑子；中性空值不能把旧冒险档变成解谜局。
				if (kind == DocumentKind::Level) upgraded["izombie"] = nullptr;
				version = 43; upgraded["schemaVersion"] = version; break;
			case 43:
				// 旧局不属于新小游戏，无进攻倾向。时钟继续使用 currentWave 和 zombieCountDown。
				if (kind == DocumentKind::Level) upgraded["stormPlan"] = nullptr;
				version = 44; upgraded["schemaVersion"] = version; break;
			default:
				error = std::string(documentName) + "存档缺少迁移路径";
				return false;
			}
		}
		document = std::move(upgraded);
		return true;
	}
}

bool SaveSchema::UpgradePlayerDocument(
	nlohmann::json& document, std::string& error)
{
	return UpgradeDocument(document, kCurrentPlayerVersion,
		"玩家", DocumentKind::Player, error);
}

bool SaveSchema::UpgradeLevelDocument(
	nlohmann::json& document, std::string& error)
{
	return UpgradeDocument(document, kCurrentLevelVersion,
		"关卡", DocumentKind::Level, error);
}
