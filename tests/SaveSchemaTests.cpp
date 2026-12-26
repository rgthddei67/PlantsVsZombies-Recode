#include "SaveSchema.h"
#include "Game/Plant/PlantType.h"
#include "Game/Zombie/ZombieType.h"
#include "Game/Bullet/BulletType.h"

#include <algorithm>
#include <iostream>
#include <nlohmann/json.hpp>
#include <string>

namespace {
	int gFailureCount = 0;

	void Expect(bool condition, const char* message) {
		if (!condition) {
			std::cerr << "FAILED: " << message << '\n';
			++gFailureCount;
		}
	}

	void TestLegacyPlayerUpgradePreservesFields() {
		nlohmann::json document = {
			{ "difficulty", 3 },
			{ "havecards", { 1, 2, 5 } },
			{ "nested", { { "kept", true } } }
		};
		const auto legacy = document;
		std::string error;

		Expect(SaveSchema::UpgradePlayerDocument(document, error),
			"无版本玩家旧档应升级成功");
		Expect(error.empty(), "成功迁移不应返回错误");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentPlayerVersion,
			"玩家旧档应写入当前版本");
		for (const auto& [key, value] : legacy.items()) {
			Expect(document[key] == value, "玩家旧字段必须原样保留");
		}
	}

	void TestMovedToxicRewardPlayerUpgrade() {
		const int toxicPea = static_cast<int>(PlantType::PLANT_TOXICPEASHOOTER);
		auto countToxicPea = [toxicPea](const nlohmann::json& document) {
			return static_cast<int>(std::count(
				document["havecards"].begin(), document["havecards"].end(), toxicPea));
		};
		std::string error;

		nlohmann::json beforeCompletion = {
			{ "schemaVersion", 1 },
			{ "adventureLevel", 26 },
			{ "havecards", { static_cast<int>(PlantType::PLANT_PEASHOOTER) } }
		};
		Expect(SaveSchema::UpgradePlayerDocument(beforeCompletion, error),
			"尚未通关3-8的玩家档应升级成功");
		Expect(countToxicPea(beforeCompletion) == 0,
			"尚未通关3-8时不得提前补发毒囊射手");

		nlohmann::json afterCompletion = {
			{ "schemaVersion", 1 },
			{ "adventureLevel", 27 },
			{ "havecards", { static_cast<int>(PlantType::PLANT_PEASHOOTER) } }
		};
		Expect(SaveSchema::UpgradePlayerDocument(afterCompletion, error),
			"已通关3-8的玩家档应升级成功");
		Expect(afterCompletion["schemaVersion"] == SaveSchema::kCurrentPlayerVersion,
			"奖励迁移后应写入当前玩家版本");
		Expect(countToxicPea(afterCompletion) == 1,
			"已通关3-8的旧档应补发一次毒囊射手");

		nlohmann::json alreadyOwned = {
			{ "schemaVersion", 1 },
			{ "adventureLevel", 36 },
			{ "havecards", {
				static_cast<int>(PlantType::PLANT_PEASHOOTER), toxicPea } }
		};
		Expect(SaveSchema::UpgradePlayerDocument(alreadyOwned, error),
			"已拥有毒囊射手的玩家档应升级成功");
		Expect(countToxicPea(alreadyOwned) == 1,
			"玩家档迁移不得重复已有毒囊射手");
	}

	void TestCurrentPlayerDocumentIsStable() {
		nlohmann::json document = {
			{ "schemaVersion", SaveSchema::kCurrentPlayerVersion },
			{ "adventureLevel", 27 },
			{ "havecards", { static_cast<int>(PlantType::PLANT_PEASHOOTER) } }
		};
		const auto before = document;
		std::string error;

		Expect(SaveSchema::UpgradePlayerDocument(document, error),
			"当前版本玩家档应通过");
		Expect(document == before, "当前版本玩家档不应重复执行历史迁移");
	}

	void TestVersionTwoPlayerUpgradeDefaultsToStrictPause() {
		nlohmann::json document = {
			{ "schemaVersion", 2 },
			{ "difficulty", 2 },
			{ "enableMonteCarloAI", false }
		};
		std::string error;

		Expect(SaveSchema::UpgradePlayerDocument(document, error),
			"v2 玩家档应升级到高级暂停设置版本");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentPlayerVersion,
			"v2 玩家档应写入当前玩家版本");
		Expect(document["advancedPauseEnabled"] == false,
			"旧玩家默认应关闭高级暂停");
		Expect(document["enableMonteCarloAI"] == false,
			"高级暂停迁移不得改写已有玩家设置");

		nlohmann::json prereleaseDocument = {
			{ "schemaVersion", 2 },
			{ "advancedPauseEnabled", true }
		};
		Expect(SaveSchema::UpgradePlayerDocument(prereleaseDocument, error),
			"已含高级暂停字段的 v2 玩家档应升级成功");
		Expect(prereleaseDocument["advancedPauseEnabled"] == true,
			"迁移不得覆盖玩家已有的高级暂停选择");
	}

	void TestVersionThreePlayerUpgradeAddsLastSelectedCards() {
		nlohmann::json document = {
			{ "schemaVersion", 3 },
			{ "advancedPauseEnabled", true },
			{ "havecards", { static_cast<int>(PlantType::PLANT_PEASHOOTER) } }
		};
		std::string error;

		Expect(SaveSchema::UpgradePlayerDocument(document, error),
			"v3 玩家档应升级到上次选卡版本");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentPlayerVersion,
			"v3 玩家档应写入当前玩家版本");
		Expect(document["lastSelectedCards"].is_array()
			&& document["lastSelectedCards"].empty(),
			"旧玩家没有历史选卡时应补为空数组");
		Expect(document["advancedPauseEnabled"] == true,
			"上次选卡迁移不得改写既有设置");

		nlohmann::json prereleaseDocument = {
			{ "schemaVersion", 3 },
			{ "lastSelectedCards", { "PLANT_SUNFLOWER", "PLANT_PEASHOOTER" } }
		};
		Expect(SaveSchema::UpgradePlayerDocument(prereleaseDocument, error),
			"已含上次选卡字段的 v3 玩家档应升级成功");
		Expect(prereleaseDocument["lastSelectedCards"] == nlohmann::json::array({
			"PLANT_SUNFLOWER", "PLANT_PEASHOOTER" }),
			"迁移不得覆盖预发布玩家已有的选卡记录");
	}

	void TestVersionFourPlayerUpgradeAddsCrazyDaveTutorialsSeen() {
		nlohmann::json document = {
			{ "schemaVersion", 4 },
			{ "lastSelectedCards", { "PLANT_SUNFLOWER" } }
		};
		std::string error;

		Expect(SaveSchema::UpgradePlayerDocument(document, error),
			"v4 玩家档应升级到戴夫闲聊已读版本");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentPlayerVersion,
			"v4 玩家档应写入当前玩家版本");
		Expect(document["crazyDaveTutorialsSeen"].is_array()
			&& document["crazyDaveTutorialsSeen"].empty(),
			"旧玩家没有戴夫闲聊记录时应补为空数组");
		Expect(document["lastSelectedCards"] == nlohmann::json::array({
			"PLANT_SUNFLOWER" }),
			"戴夫闲聊迁移不得改写既有选卡记录");

		nlohmann::json prereleaseDocument = {
			{ "schemaVersion", 4 },
			{ "crazyDaveTutorialsSeen", { 10, 29, 55 } }
		};
		Expect(SaveSchema::UpgradePlayerDocument(prereleaseDocument, error),
			"已含戴夫闲聊记录的 v4 玩家档应升级成功");
		Expect(prereleaseDocument["crazyDaveTutorialsSeen"]
			== nlohmann::json::array({ 10, 29, 55 }),
			"迁移不得覆盖预发布玩家已有的戴夫闲聊记录");
	}

	/** v33 不曾保存领取标志；兼容只能保留可领取态，已有承诺不能被覆盖。 */
	void TestSunCollectionMigration() {
		nlohmann::json document = {{"schemaVersion",33},{"suns", nlohmann::json::array({
			{{"id",1},{"x",160},{"y",10},{"small",false}},
			{{"id",2},{"x",400},{"y",300},{"small",true},{"collected",true}}
		})}};
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(document,error), "旧阳光档可以迁移");
		Expect(document["suns"][0]["collected"] == false, "不能凭计数器附近的位置推断已经领取");
		Expect(document["suns"][1]["collected"] == true && document["suns"][1]["small"] == true,
			"迁移保留已有领取承诺和小阳光类型");
		const auto once = document;
		Expect(SaveSchema::UpgradeLevelDocument(document,error) && document == once, "阳光迁移幂等");
	}

	/** 旧星弹缺少发射高度时显式标记未知，已有基准与其他弹种必须原样保留。 */
	void TestStarRoofReferenceMigration() {
		const int star = static_cast<int>(BulletType::BULLET_STAR);
		nlohmann::json document = {{"schemaVersion", 32}, {"bullets", {
			{{"type", star}, {"x", 650.0f}, {"y", 320.0f}, {"row", 2}},
			{{"type", star}, {"starRoofReferenceY", -5.0f}},
			{{"type", static_cast<int>(BulletType::BULLET_PEA)}}
		}}};
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(document, error), "星弹旧档迁移应成功");
		Expect(document["bullets"][0]["starRoofReferenceY"].is_null(), "旧星弹不猜测发射高度");
		Expect(document["bullets"][0]["x"] == 650.0f && document["bullets"][0]["row"] == 2,
			"迁移不移动在途星弹或修改碰撞行");
		Expect(document["bullets"][1]["starRoofReferenceY"] == -5.0f, "保留已经存在的星弹基准");
		Expect(!document["bullets"][2].contains("starRoofReferenceY"), "其他弹种不加入星弹字段");
		const auto once = document;
		Expect(SaveSchema::UpgradeLevelDocument(document, error) && document == once, "星弹迁移应幂等");
	}

	void TestCurrentLevelDocumentIsStable() {
		nlohmann::json document = {
			{ "schemaVersion", SaveSchema::kCurrentLevelVersion },
			{ "currentWave", 8 },
			{ "weatherTimer", 12.5f }
		};
		const auto before = document;
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"当前版本关卡档应通过");
		Expect(document == before, "当前版本关卡档不应被改写");
	}

	void TestLegacyLevelUpgradePreservesGameplayState() {
		nlohmann::json document = {
			{ "boardState", 1 },
			{ "currentWave", 20 },
			{ "weatherForecastReady", true },
			{ "zombies", nlohmann::json::array({ { { "id", 7 } } }) }
		};
		const auto legacy = document;
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"无版本关卡旧档应升级成功");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"关卡旧档应写入当前版本");
		for (const auto& [key, value] : legacy.items()) {
			auto migrated=document[key];
			if (key=="zombies") for (auto& zombie : migrated) {
				zombie.erase("drumInspiration"); zombie.erase("thunderResistanceTimer"); zombie.erase("anchorRoot");
			}
			Expect(migrated == value, "旧玩法字段必须保留；允许新增中性的鼓舞、雷鸣花抗性和锚藕字段");
		}
	}

	void TestVersionOneLevelUpgradeDefersFogInitializationToBoard() {
		nlohmann::json document = {
			{ "schemaVersion", 1 },
			{ "boardState", 1 },
			{ "weatherTimer", 12.5f }
		};
		const auto legacy = document;
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"v1 关卡档应升级到雾势结构版本");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"v1 关卡档应写入当前版本");
		Expect(!document.contains("fogWeatherInitialized"),
			"迁移层不能在缺少关卡上下文时伪造雾势初始化状态");
		for (const auto& [key, value] : legacy.items()) {
			if (key == "schemaVersion") continue;
			Expect(document[key] == value, "v1 关卡玩法字段必须原样保留");
		}
	}

	void TestVersionTwoLevelUpgradePreservesFogStrength() {
		nlohmann::json document = {
			{ "schemaVersion", 2 },
			{ "fogWeatherInitialized", true },
			{ "fogWeatherIntensity", 0 },
			{ "forecastFogWeatherIntensity", 1 },
			{ "actualForecastFogWeatherIntensity", 0 },
			{ "fogWeatherForecastReady", true }
		};
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"v2 关卡档应升级到四档雾势结构");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"v2 关卡档应写入当前版本");
		Expect(document["fogWeatherIntensity"] == 1,
			"旧 CLEAR 的双层扩展表现应迁移为小雾");
		Expect(document["forecastFogWeatherIntensity"] == 3,
			"旧 DENSE 预报应继续表示大雾");
		Expect(document["actualForecastFogWeatherIntensity"] == 1,
			"旧 CLEAR 真实预报应迁移为小雾");
		Expect(document["fogWeatherForecastReady"] == true,
			"雾势枚举迁移不得改变预报锁定状态");
	}

	void TestVersionThreeLevelUpgradeAddsIceCrackDrillState() {
		nlohmann::json document = {
			{ "schemaVersion", 3 },
			{ "currentWave", 7 },
			{ "zombies", nlohmann::json::array() }
		};
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"v3 关卡档应升级到冰裂钻机持久化结构");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"v3 关卡档应写入当前版本");
		Expect(document["iceCrackDrillsSpawnedThisWave"] == 0,
			"旧档没有冰裂钻机波次预算时应补零");
		Expect(document["groundRifts"].is_array() && document["groundRifts"].empty(),
			"旧档没有已提交地裂时应补空数组");
		Expect(document["currentWave"] == 7 && document["zombies"].empty(),
			"冰裂钻机迁移不得改写既有关卡状态");

		nlohmann::json prereleaseDocument = {
			{ "schemaVersion", 3 },
			{ "iceCrackDrillsSpawnedThisWave", 1 },
			{ "groundRifts", nlohmann::json::array({ {
				{ "row", 2 }, { "frontX", 720.0f }, { "nextColumn", 5 },
				{ "downstreamDamageMultiplier", 0.5f }
			} }) }
		};
		Expect(SaveSchema::UpgradeLevelDocument(prereleaseDocument, error),
			"已含冰裂钻机字段的 v3 预发布档应升级成功");
		Expect(prereleaseDocument["iceCrackDrillsSpawnedThisWave"] == 1,
			"迁移不得覆盖预发布档的钻机波次预算");
		Expect(prereleaseDocument["groundRifts"].size() == 1
			&& prereleaseDocument["groundRifts"][0]["nextColumn"] == 5,
			"迁移不得覆盖预发布档的地裂传播前沿");
	}

	void TestVersionFourLevelUpgradeAddsWeatherJammerState() {
		nlohmann::json document = {
			{ "schemaVersion", 4 },
			{ "currentWave", 3 },
			{ "weatherForecastReady", true },
			{ "fogWeatherForecastReady", true }
		};
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"v4 关卡档应升级到气象干扰持久化结构");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"v4 关卡档应写入当前版本");
		Expect(document["weatherForecastDisrupted"] == false,
			"旧档雨雪预报默认未受干扰");
		Expect(document["fogWeatherForecastDisrupted"] == false,
			"旧档雾势预报默认未受干扰");
		Expect(document["weatherJammersSpawnedThisWave"] == 0,
			"旧档没有气象干扰僵尸波次名额时应补零");
		Expect(document["currentWave"] == 3
			&& document["weatherForecastReady"] == true
			&& document["fogWeatherForecastReady"] == true,
			"气象干扰迁移不得改写既有预报与波次状态");

		nlohmann::json prereleaseDocument = {
			{ "schemaVersion", 4 },
			{ "weatherForecastDisrupted", true },
			{ "fogWeatherForecastDisrupted", true },
			{ "weatherJammersSpawnedThisWave", 1 }
		};
		Expect(SaveSchema::UpgradeLevelDocument(prereleaseDocument, error),
			"已含气象干扰字段的 v4 预发布档应升级成功");
		Expect(prereleaseDocument["weatherForecastDisrupted"] == true
			&& prereleaseDocument["fogWeatherForecastDisrupted"] == true
			&& prereleaseDocument["weatherJammersSpawnedThisWave"] == 1,
			"迁移不得覆盖预发布档已经提交的干扰与波次名额");
	}

	void TestVersionFiveLevelUpgradeAddsRedeyeWaveCapState() {
		nlohmann::json document = {
			{ "schemaVersion", 5 },
			{ "currentWave", 20 },
			{ "zombies", nlohmann::json::array() }
		};
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"v5 关卡档应升级到红眼波次上限结构");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"v5 关卡档应写入当前版本");
		Expect(document["redeyeGargantuarsSpawnedThisWave"] == 0,
			"旧档没有红眼波次计数时应补零");
		Expect(document["currentWave"] == 20 && document["zombies"].empty(),
			"红眼波次计数迁移不得改写既有关卡状态");

		nlohmann::json prereleaseDocument = {
			{ "schemaVersion", 5 },
			{ "redeyeGargantuarsSpawnedThisWave", 3 }
		};
		Expect(SaveSchema::UpgradeLevelDocument(prereleaseDocument, error),
			"已含红眼波次计数的 v5 预发布档应升级成功");
		Expect(prereleaseDocument["redeyeGargantuarsSpawnedThisWave"] == 3,
			"迁移不得覆盖预发布档已经消费的红眼名额");
	}

	void TestVersionSixLevelUpgradeDefaultsOpeningColdWaveUnconsumed() {
		nlohmann::json document = {
			{ "schemaVersion", 6 },
			{ "currentWave", 20 },
			{ "zombies", nlohmann::json::array() }
		};
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"v6 关卡档应升级到开幕寒潮标志结构");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"v6 关卡档应写入当前版本");
		Expect(document["openingColdWavePlanInitialized"] == false,
			"旧关卡档应保留一次尚未消费的 7-8/7-9 开幕寒潮");
		Expect(document["currentWave"] == 20 && document["zombies"].empty(),
			"开幕寒潮迁移不得改写既有关卡状态");

		nlohmann::json prereleaseDocument = {
			{ "schemaVersion", 6 },
			{ "openingColdWavePlanInitialized", true }
		};
		Expect(SaveSchema::UpgradeLevelDocument(prereleaseDocument, error),
			"已含开幕寒潮标志的 v6 预发布档应升级成功");
		Expect(prereleaseDocument["openingColdWavePlanInitialized"] == true,
			"迁移不得覆盖预发布档已经消费的开幕寒潮");
	}

	void TestVersionSevenLevelUpgradeAddsPolarNightState() {
		nlohmann::json document = {
			{ "schemaVersion", 7 },
			{ "currentWave", 9 },
			{ "zombies", nlohmann::json::array() }
		};
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"v7 关卡档应升级到极夜环境持久化结构");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"v7 关卡档应写入当前版本");
		Expect(document["polarNightInitialized"] == false,
			"旧关卡档的极夜导演应由目标背景首次初始化");
		Expect(document["snowHoles"].is_array() && document["snowHoles"].empty(),
			"旧关卡档没有雪穴时应补空数组");
		Expect(document["pendingSnowHoleSpawns"].is_array()
			&& document["pendingSnowHoleSpawns"].empty(),
			"旧关卡档没有雪穴出生事务时应补空数组");
		Expect(document["currentWave"] == 9 && document["zombies"].empty(),
			"极夜迁移不得改写既有波次和僵尸状态");

		nlohmann::json prereleaseDocument = {
			{ "schemaVersion", 7 },
			{ "polarNightInitialized", true },
			{ "snowHoles", nlohmann::json::array({ {
				{ "column", 5 }, { "phase", 2 }, { "timer", 0.0f }
			} }) },
			{ "pendingSnowHoleSpawns", nlohmann::json::array({ {
				{ "type", 0 }, { "row", 0 }, { "holeColumn", 5 },
				{ "spawnWave", 9 }, { "timer", 0.5f }
			} }) }
		};
		Expect(SaveSchema::UpgradeLevelDocument(prereleaseDocument, error),
			"已含极夜字段的 v7 预发布档应升级成功");
		Expect(prereleaseDocument["polarNightInitialized"] == true
			&& prereleaseDocument["snowHoles"].size() == 1
			&& prereleaseDocument["pendingSnowHoleSpawns"].size() == 1,
			"迁移不得覆盖预发布档已经提交的极夜事务");
	}

	void TestVersionEightLevelUpgradeAddsAdaptiveDamageOriginState() {
		nlohmann::json document = {
			{ "schemaVersion", 8 },
			{ "currentWave", 9 },
			{ "bullets", nlohmann::json::array({ {
				{ "type", 0 }, { "damage", 20 }
			} }) }
		};
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"v8 关卡档应升级到适应头盔与弹丸来源结构");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"v8 关卡档应写入当前版本");
		Expect(document["adaptiveHelmetsSpawnedThisWave"] == 0
			&& document["adaptiveHelmetTutorialWaveSpawned"] == false,
			"旧关卡档的适应头盔预算应从未消费单位元恢复");
		Expect(document["bullets"][0]["plantOriginKind"] == 0
			&& document["bullets"][0]["plantOriginLineage"]
				== static_cast<int>(PlantType::NUM_PLANT_TYPES),
			"旧在途弹丸应迁移为无植物来源");

		nlohmann::json prereleaseDocument = {
			{ "schemaVersion", 8 },
			{ "adaptiveHelmetsSpawnedThisWave", 2 },
			{ "adaptiveHelmetTutorialWaveSpawned", true },
			{ "bullets", nlohmann::json::array({ {
				{ "plantOriginKind", 1 },
				{ "plantOriginLineage", static_cast<int>(PlantType::PLANT_REPEATER) }
			} }) }
		};
		Expect(SaveSchema::UpgradeLevelDocument(prereleaseDocument, error),
			"已含适应字段的 v8 预发布档应升级成功");
		Expect(prereleaseDocument["adaptiveHelmetsSpawnedThisWave"] == 2
			&& prereleaseDocument["adaptiveHelmetTutorialWaveSpawned"] == true
			&& prereleaseDocument["bullets"][0]["plantOriginKind"] == 1
			&& prereleaseDocument["bullets"][0]["plantOriginLineage"]
				== static_cast<int>(PlantType::PLANT_REPEATER),
			"迁移不得覆盖预发布档已经提交的预算和弹丸来源");
	}

	void TestVersionTenLevelUpgradePreservesLegacyTemporalSemantics() {
		nlohmann::json document = {
			{ "schemaVersion", 10 },
			{ "temporalAnchors", nlohmann::json::array({ {
				{ "ownerZombieID", 17 },
				{ "targets", nlohmann::json::array({ {
					{ "zombieID", 23 }, { "specialActionSubmitted", true }
				} }) }
			} }) }
		};
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"v10 关卡档应升级到时间锚能力快照结构");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"v10 关卡档应写入当前版本");
		const auto& target = document["temporalAnchors"][0]["targets"][0];
		Expect(target["specialActionSubmitted"] == true,
			"旧锚已经记录的提交位不得被迁移覆盖");
		Expect(target["abilityStateValid"] == false
			&& target["abilityPhase"] == -1
			&& target["abilityRemaining"] == 0.0f,
			"旧锚不得凭空获得可返还的能力状态");
	}

	void TestVersionElevenLevelUpgradeStartsRepeatableFinaleCooldowns() {
		const int priestType = static_cast<int>(ZombieType::ZOMBIE_AURORA_PRIEST);
		const int clockType = static_cast<int>(ZombieType::ZOMBIE_POLAR_CLOCKMAKER);
		nlohmann::json document = {
			{ "schemaVersion", 11 },
			{ "zombies", nlohmann::json::array({
				{
					{ "type", priestType },
					{ "extraData", {
						{ "ritualPhase", 3 }, { "ritualRemaining", 0.0f }
					} }
				},
				{
					{ "type", clockType },
					{ "extraData", {
						{ "clockPhase", 3 }, { "clockRemaining", 0.0f }
					} }
				},
				{
					{ "type", priestType },
					{ "extraData", {
						{ "ritualPhase", 0 }, { "ritualRemaining", 2.5f }
					} }
				}
			}) },
			{ "temporalAnchors", nlohmann::json::array({ {
				{ "targets", nlohmann::json::array({
					{
						{ "type", priestType }, { "abilityStateValid", true },
						{ "abilityPhase", 3 }, { "abilityRemaining", 0.0f }
					},
					{
						{ "type", clockType }, { "abilityStateValid", true },
						{ "abilityPhase", 3 }, { "abilityRemaining", 0.0f }
					},
					{
						{ "type", clockType }, { "abilityStateValid", false },
						{ "abilityPhase", 3 }, { "abilityRemaining", 0.0f }
					}
				}) }
			} }) }
		};
		std::string error;

		Expect(SaveSchema::UpgradeLevelDocument(document, error),
			"v11 关卡档应升级到压轴僵尸循环冷却结构");
		Expect(document["schemaVersion"] == SaveSchema::kCurrentLevelVersion,
			"v11 关卡档应写入当前版本");
		Expect(document["zombies"][0]["extraData"]["ritualPhase"] == 5
			&& document["zombies"][0]["extraData"]["ritualRemaining"] == 5.0f,
			"旧祭司永久提交态应迁移为完整五秒循环冷却");
		Expect(document["zombies"][1]["extraData"]["clockPhase"] == 5
			&& document["zombies"][1]["extraData"]["clockRemaining"] == 10.0f,
			"旧钟匠永久提交态应迁移为完整十秒循环冷却");
		Expect(document["zombies"][2]["extraData"]["ritualPhase"] == 0
			&& document["zombies"][2]["extraData"]["ritualRemaining"] == 2.5f,
			"迁移不得改写尚未提交的祭司阶段与剩余时间");
		const auto& targets = document["temporalAnchors"][0]["targets"];
		Expect(targets[0]["abilityPhase"] == 5
			&& targets[0]["abilityRemaining"] == 5.0f,
			"祭司有效能力快照的旧提交态应迁移为完整冷却");
		Expect(targets[1]["abilityPhase"] == 5
			&& targets[1]["abilityRemaining"] == 10.0f,
			"钟匠有效能力快照的旧提交态应迁移为完整冷却");
		Expect(targets[2]["abilityPhase"] == 3
			&& targets[2]["abilityRemaining"] == 0.0f,
			"无效的旧能力快照必须保留仅认 submitted 的兼容语义");
	}

	void TestFutureVersionIsRejectedTransactionally() {
		nlohmann::json document = {
			{ "schemaVersion", SaveSchema::kCurrentLevelVersion + 1 },
			{ "currentWave", 99 }
		};
		const auto before = document;
		std::string error;

		Expect(!SaveSchema::UpgradeLevelDocument(document, error),
			"未来版本关卡档必须拒绝");
		Expect(!error.empty(), "拒绝未来版本时应说明原因");
		Expect(document == before, "迁移失败不得修改原文档");
	}

	void TestInvalidRootAndVersionAreRejected() {
		nlohmann::json arrayDocument = nlohmann::json::array({ 1, 2 });
		const auto beforeArray = arrayDocument;
		std::string error;
		Expect(!SaveSchema::UpgradePlayerDocument(arrayDocument, error),
			"非对象根节点必须拒绝");
		Expect(arrayDocument == beforeArray, "根节点校验失败不得修改输入");

		nlohmann::json invalidVersion = {
			{ "schemaVersion", "one" },
			{ "difficulty", 1 }
		};
		const auto beforeVersion = invalidVersion;
		Expect(!SaveSchema::UpgradePlayerDocument(invalidVersion, error),
			"非整数版本必须拒绝");
		Expect(invalidVersion == beforeVersion, "版本校验失败不得修改输入");

		nlohmann::json negativeVersion = {
			{ "schemaVersion", -1 },
			{ "difficulty", 1 }
		};
		const auto beforeNegative = negativeVersion;
		Expect(!SaveSchema::UpgradePlayerDocument(negativeVersion, error),
			"负版本号必须拒绝");
		Expect(negativeVersion == beforeNegative, "负版本校验失败不得修改输入");
	}
}

/** 旧档不凭空生成缠绕；再次加载新档保持已提交的剩余控制与免疫。 */
void TestAnchorRootMigration() {
    nlohmann::json document = {{"schemaVersion",35},{"zombies",nlohmann::json::array({{{"id",1},{"bodyHealth",3000}}})}};
    std::string error;
    Expect(SaveSchema::UpgradeLevelDocument(document,error), "v35 root migration succeeds");
    Expect(document["zombies"][0]["anchorRoot"]["remaining"] == 0, "old zombie is not rooted");
    document["zombies"][0]["anchorRoot"] = {{"plantID",7},{"remaining",1.25f},{"immunity",0.0f}};
    const auto snapshot = document;
    Expect(SaveSchema::UpgradeLevelDocument(document,error) && document == snapshot, "root snapshot upgrade is idempotent");
}

int main() {
    {
        nlohmann::json old = {{"schemaVersion",43},{"currentWave",8},{"zombieCountDown",3.25}};
        std::string error;
        Expect(SaveSchema::UpgradeLevelDocument(old,error) && old.at("stormPlan").is_null()
            && old["currentWave"] == 8 && old["zombieCountDown"] == 3.25, "v43 migration preserves non-storm timing");
        old["stormPlan"] = 3;
        Expect(SaveSchema::UpgradeLevelDocument(old,error) && old["stormPlan"] == 3, "current storm plan is preserved");
    }
    {
        nlohmann::json old = {{"schemaVersion",42},{"sun",125},{"boardState",1}};
        std::string error;
        Expect(SaveSchema::UpgradeLevelDocument(old,error),"IZombie migration succeeds");
        Expect(old["izombie"].is_null() && old["sun"]==125,"old mode and wallet remain intact");
        const auto saved=old;
        Expect(SaveSchema::UpgradeLevelDocument(old,error) && old==saved,"IZombie migration is idempotent");
    }

    {
        std::string error;
        nlohmann::json level = {{"schemaVersion", 40}, {"bullets", nlohmann::json::array({{{"damage", 40}, {"type", 0}}})}};
        Expect(SaveSchema::UpgradeLevelDocument(level, error) && level["bullets"][0]["damage"] == 40
            && level["bullets"][0]["workshopHeavyShot"] == false && level["bullets"][0]["workshopFlamedShot"] == false
            && level["bullets"][0]["workshopHitZombieIDs"].empty(), "old projectiles receive neutral workshop state without damage changes");
    }
    {
        std::string error;
        nlohmann::json player = {{"schemaVersion", 14}, {"adventureLevel", 1}};
        Expect(SaveSchema::UpgradePlayerDocument(player, error) && player["workshopTutorialsSeen"] == nlohmann::json::array(),
            "old players get empty workshop history for later base import");
        Expect(player["workshopLayouts"] == nlohmann::json::array(), "v15 players start with an empty layout library");
        player["workshopLayouts"] = nlohmann::json::array({nullptr});
        player["workshopTutorialsSeen"] = {"practice:intro", "machine:grower"};
        const auto saved = player;
        Expect(SaveSchema::UpgradePlayerDocument(player, error) && player == saved,
            "current workshop history remains unchanged by migration");
    }
    TestAnchorRootMigration();
	{
		nlohmann::json previous={{"schemaVersion",17},{"coldStorage",{{"enemyIce",73},{"spent",500},
			{"pending",nlohmann::json::array({{{"type",34},{"row",2},{"cost",16},{"remaining",2.5}}})}}}};
		const auto pending = previous["coldStorage"]["pending"];
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(previous,error),"v17 可恢复指挥官节奏字段");
		Expect(previous["coldStorage"]["enemyIce"]==73 && previous["coldStorage"]["spent"]==500,"指挥官升级不能增删冰块");
		Expect(previous["coldStorage"]["pending"]==pending,"指挥官升级保留已付款队伍与倒计时");
		Expect(previous["coldStorage"]["assaultCooldown"]==0 && previous["coldStorage"]["dispatchQuietSeconds"]==0,"旧档从中性决策状态接续");
		const auto migrated = previous;
		Expect(SaveSchema::UpgradeLevelDocument(previous,error) && previous==migrated,"指挥官迁移幂等");
	}
	{
		nlohmann::json oldPlayer={{"schemaVersion",5},{"adventureLevel",82}};
		std::string error;
		Expect(SaveSchema::UpgradePlayerDocument(oldPlayer,error),"旧玩家档可迁移冷藏站习惯字段");
		Expect(oldPlayer["coldStorageHabits"]==nlohmann::json({0.0,0.0,0.0,0.0}),"旧档没有虚构玩家偏好");
		Expect(oldPlayer["adventureLevel"]==82,"迁移保持冒险解锁进度");
		nlohmann::json oldLevel={{"schemaVersion",16},{"sun",123},{"level",81}};
		Expect(SaveSchema::UpgradeLevelDocument(oldLevel,error),"旧关卡档可迁移冷藏站字段");
		Expect(oldLevel["coldStorage"].is_object() && oldLevel["coldStorage"].empty(),"旧地图没有冰块事务");
		Expect(oldLevel["sun"]==123,"迁移不改变阳光");
	}

	{
		nlohmann::json previous={{"schemaVersion",15},{"mine",{{"layoutRevision",1},{"rocks",{true,false,true}},{"wavePlan",{{52,0}}}}}};
		const auto mine = previous["mine"];
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(previous,error),"v15 矿道应兼容补墙版本");
		Expect(previous["mine"]==mine,"版本升级必须保留旧布局、开挖结果和预报");
	}
	{
		nlohmann::json previous={{"schemaVersion",14},{"mine",{{"rocks",{true,false,true}},{"wavePlan",{{52,1}}}}}};
		const auto mine = previous["mine"];
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(previous,error),"v14 矿道应迁移布局版本");
		Expect(previous["mine"]["layoutRevision"]==0,"旧档保留原矿道");
		Expect(previous["mine"]["rocks"]==mine["rocks"] && previous["mine"]["wavePlan"]==mine["wavePlan"],"迁移不重画地形或重抽预报");
	}
	{
		nlohmann::json previous={{"schemaVersion",13},{"zombies",nlohmann::json::array({{{"bodyHealth",270}}})}};
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(previous,error),"v13 应迁移鼓舞单位元");
		Expect(previous["crystalDrummersSpawnedThisWave"]==0,"旧档不凭空消耗鼓手名额");
		Expect(previous["zombies"][0]["drumInspiration"].empty(),"旧目标没有已提交鼓舞");
		Expect(previous["zombies"][0]["bodyHealth"]==270,"迁移保持旧目标生命");
	}
	TestLegacyPlayerUpgradePreservesFields();
	{
		nlohmann::json oldLevel={{"schemaVersion",18},{"coldStorage",{{"enemyIce",80},{"playerIce",27},
			{"pending",nlohmann::json::array({{{"type",1},{"remaining",2}}})}}}};
		const auto queue = oldLevel["coldStorage"]["pending"];
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(oldLevel,error),"旧档可迁移双方技能事务");
		const auto& ice = oldLevel["coldStorage"];
		Expect(ice["discountRemaining"]==0 && ice["strikeTargetID"]==-1
			&& ice["strikeAimRemaining"]==0 && ice["strikeCooldownRemaining"]==0,"旧档不虚构减费、瞄准或扣款");
		Expect(ice["enemyIce"]==80 && ice["playerIce"]==27 && ice["pending"]==queue,"技能迁移保留双方钱包及已付款出兵");
		const auto migrated = oldLevel;
		Expect(SaveSchema::UpgradeLevelDocument(oldLevel,error) && oldLevel==migrated,"技能迁移幂等");
	}
	TestMovedToxicRewardPlayerUpgrade();
	{
		nlohmann::json oldLevel = {{"schemaVersion",19},{"coldStorage",{
			{"enemyIce",1500},{"playerIce",42},{"decisionRemaining",33.0f},{"strikeTargetID",12}}}};
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(oldLevel,error),"旧档可迁移战前支援");
		const auto& ice = oldLevel["coldStorage"];
		Expect(ice["openingBonusMask"]==0 && ice["openingBonusSelectionComplete"]==true,"旧局默认无增益，不重新领取战前支援");
		Expect(ice["enemyIce"]==1500 && ice["playerIce"]==42 && ice["decisionRemaining"]==33.0f
			&& ice["strikeTargetID"]==12,"支援迁移保留钱包、准备时间和在途技能");
		oldLevel["coldStorage"]["openingBonusMask"] = 3;
		Expect(SaveSchema::UpgradeLevelDocument(oldLevel,error) && oldLevel["coldStorage"]["openingBonusMask"]==3,
			"新档迁移不覆盖已选择的支援");
	}
	{
		for (int choice = -1; choice <= 3; ++choice) {
			nlohmann::json previous = {{"schemaVersion",20},{"coldStorage",{{"openingBonus",choice},
				{"decisionRemaining",91.0f},{"enemyIce",850}}}};
			std::string error;
			Expect(SaveSchema::UpgradeLevelDocument(previous,error),"单选支援可升级为组合存档");
			const auto& ice = previous["coldStorage"];
			Expect(ice["openingBonusMask"] == (choice > 0 ? 1 << (choice - 1) : 0)
				&& ice["openingBonusSelectionComplete"] == (choice != -1),"旧单选不误发第二项或第三项");
			Expect(ice["decisionRemaining"]==91.0f && ice["enemyIce"]==850,"单选迁移不重置准备时间或资源");
		}
	}
	{
		nlohmann::json previous={{"schemaVersion",22},{"eliteScaredyShroomsPlanted",10},
			{"coldStorage",{{"openingBonusMask",1},{"playerIce",123}}}};
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(previous,error),"时间干扰旧档可迁移");
		Expect(previous["eliteScaredyShroomsPlanted"]==10 && previous["coldStorage"]["playerIce"]==123,
			"迁移不重置已消耗补种次数或钱包");
		Expect(previous["coldStorage"]["interferenceRemaining"]==0 && previous["coldStorage"]["interferenceCooldownRemaining"]==0,
			"旧档不会凭空获得已发动的时间干扰");
	}
	TestCurrentPlayerDocumentIsStable();
	{
		nlohmann::json previous = {{"schemaVersion",21},{"plants",nlohmann::json::array({
			{{"type",static_cast<int>(PlantType::PLANT_ICESTORAGENUT)}, {"health",7200},
			 {"extraData",{{"nutRepairCooldown",3.0f},{"nutAutomatic",true},{"nutInvulnerableRemaining",99.0f}}}},
			{{"type",static_cast<int>(PlantType::PLANT_WALLNUT)},{"health",4000}}
		})}};
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(previous,error),"旧冰坚果档可升级为独立护体状态");
		const auto& extra = previous["plants"][0]["extraData"];
		Expect(extra["nutProtection"]["invulnerable"]==0 && extra["nutProtection"]["cooldown"]==0
			&& extra["nutProtection"]["hits"].empty() && !extra.contains("nutInvulnerableRemaining"),
			"旧档不继承废弃无敌，不虚构护体或历史伤害");
		Expect(previous["plants"][0]["health"]==7200 && extra["nutRepairCooldown"]==3.0f && extra["nutAutomatic"]==true,
			"迁移保留本体生命和付费修复状态");
		Expect(!previous["plants"][1].contains("extraData"),"护体迁移不触碰其他植物");
	}

	{
		nlohmann::json previous={{"schemaVersion",24},{"zombies", {{{"type",0},{"paralysisTimer",1.2f}}}}};
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(previous,error),"v24局面能迁移雷鸣花抗性");
		Expect(previous["zombies"][0]["thunderResistanceTimer"]==0 && previous["zombies"][0]["paralysisTimer"]==1.2f,
			"旧局默认无雷鸣花抗性，同时保留电荷麻痹");
	}

	{
		nlohmann::json previous={{"schemaVersion",25},{"coldStorage",{{"strikeTargetID",123},{"strikeAimRemaining",1.5f},
			{"strikeCooldownRemaining",29.5f},{"enemyIce",17},{"spent",60}}}};
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(previous,error),"v25单目标已付款技能能迁移到多目标版本");
		const auto& ice=previous["coldStorage"];
		Expect(ice["strikeTargetID"]==123 && ice["strikeAimRemaining"]==1.5f && ice["strikeCooldownRemaining"]==29.5f
			&& ice["enemyIce"]==17 && ice["spent"]==60 && ice["strikeAdditionalTargetIDs"].is_array() && ice["strikeAdditionalTargetIDs"].empty(),
			"迁移保留单枪身份、余时和实际账本，不补枪、不再收费");
	}

	{
		std::string error;
		nlohmann::json previous={{"schemaVersion",7},{"adventureLevel",96},{"havecards",{0,1}}};
		Expect(SaveSchema::UpgradePlayerDocument(previous,error),"已通关11-2的旧玩家补领雷鸣花");
		Expect(previous["havecards"].size()==5 && previous["havecards"][2]==static_cast<int>(PlantType::PLANT_THUNDERFLOWER)
            && previous["havecards"][3]==static_cast<int>(PlantType::PLANT_MENDINGCOTTON)
            && previous["havecards"][4]==static_cast<int>(PlantType::PLANT_RAINBAMBOO),"已完成对应关卡的三项新奖励各追加一次");
		Expect(SaveSchema::UpgradePlayerDocument(previous,error) && previous["havecards"].size()==5,"重复加载不会重复补领");
        nlohmann::json early={{"schemaVersion",8},{"adventureLevel",94},{"havecards",{0,1}}};
        Expect(SaveSchema::UpgradePlayerDocument(early,error) && early["havecards"].size()==2,"未通关11-4不提前发棉花");
	}
	TestVersionTwoPlayerUpgradeDefaultsToStrictPause();
	{
		std::string error;
		nlohmann::json old={{"schemaVersion",26},{"coldStorage",{{"enemyIce",1013},{"spent",60},{"workerIncome",20},{"killIncome",12}}}};
		Expect(SaveSchema::UpgradeLevelDocument(old,error),"v26冷库局升级到有限试攻状态");
		const auto& ice=old["coldStorage"];
		Expect(ice["emptyWaitSeconds"]==0 && ice["stallProbeRounds"]==0 && ice["stallProbeSpent"]==0
			&& ice["stallStartWorkerIncome"]==20 && ice["stallStartKillIncome"]==12 && ice["enemyIce"]==1013 && ice["spent"]==60,
			"迁移不推定旧局失败，不预扣试攻钱，保留实际账本");
		old["schemaVersion"]=26; old["coldStorage"]["stallProbeRounds"]=1;
		Expect(SaveSchema::UpgradeLevelDocument(old,error) && old["coldStorage"]["stallProbeRounds"]==1,
			"已有明确试攻记录不因重复迁移重置");
	}
	{
		std::string error;
		nlohmann::json old={{"schemaVersion",28},{"coldStorage",{{"enemyIce",940},{"spent",60},
			{"killIncome",300},{"workerIncome",20},{"emptyWaitSeconds",89.0f},{"stallProbeRounds",2},
			{"stallProbeSpent",44},{"strikeTargetID",123},{"strikeAimRemaining",3.0f},
			{"strikeAdditionalTargetIDs",{124}},{"strikeCooldownRemaining",0.0f},
			{"pending",nlohmann::json::array({{{"type",0},{"row",1},{"cost",4},{"remaining",5.0f}}})}}}};
		const auto previous=old["coldStorage"];
		Expect(SaveSchema::UpgradeLevelDocument(old,error),"v28技能/试攻中的存档可迁移地面进展归因");
		const auto& ice=old["coldStorage"];
		Expect(ice["troopPlantKills"]==0 && ice["stallStartTroopPlantKills"]==0,
			"旧总击杀收入不能被猜成地面战果");
		for(const auto& [key,value]:previous.items()) Expect(ice[key]==value,
			"迁移保留试攻次数、已付队列、技能目标余时和钱包");
		old["coldStorage"]["troopPlantKills"]=7;
		old["coldStorage"]["stallStartTroopPlantKills"]=5;
		const auto current=old;
		Expect(SaveSchema::UpgradeLevelDocument(old,error) && old==current,
			"新档重复加载不清地面进展或再次迁移事务");
	}
	TestVersionThreePlayerUpgradeAddsLastSelectedCards();
	{
		std::string error;
		nlohmann::json old={{"schemaVersion",29},{"coldStorage",{{"enemyIce",230},{"initialEnemyIce",750},
			{"supplied",140},{"spent",742},{"workerIncome",32},{"stallProbeRounds",3},{"stallProbeSpent",602},
			{"strikeTargetID",60},{"strikeAimRemaining",2.5f},
			{"pending",nlohmann::json::array({{{"type",0},{"row",1},{"cost",4},{"remaining",5.0f},{"wave",11}}})}}}};
		const auto prior=old["coldStorage"];
		Expect(SaveSchema::UpgradeLevelDocument(old,error) && old["schemaVersion"]==SaveSchema::kCurrentLevelVersion,
			"v29试攻记录迁移到有界假设账本");
		for(const auto& [key,value]:prior.items()) Expect(old["coldStorage"][key]==value,
			"v30迁移不清旧试攻费用/次数，不重复付款，不修改钱包、技能和已付队列");
		Expect(old["coldStorage"]["boundedTrials"]["disabled"]==false
			&& old["coldStorage"]["boundedTrials"]["records"].empty(),
			"旧次数3不能变成新假设的盈利证明或采购权");
		old["coldStorage"]["boundedTrials"]={{"disabled",true},{"records",nlohmann::json::array()}};
		const auto saved=old;
		Expect(SaveSchema::UpgradeLevelDocument(old,error) && old==saved,
			"新格式重复迁移不得清除已禁用的风险账本");
	}
	{
		std::string error;
		const nlohmann::json record={{"signature",std::uint64_t{510001}},{"latestPaidWave",10},
			{"cost",48},{"production",60},{"unresolved",true},{"startedAt",100.0f}};
		nlohmann::json old={{"schemaVersion",30},{"coldStorage",{{"enemyIce",612},{"initialEnemyIce",600},
			{"spent",48},{"workerIncome",60},{"decisions",10},{"elapsed",120.0f},
			{"boundedTrials",{{"disabled",false},{"records",nlohmann::json::array({record})}}}}}};
		const auto original=old;
		Expect(SaveSchema::UpgradeLevelDocument(old,error) && old["schemaVersion"]==SaveSchema::kCurrentLevelVersion,
			"v30试验历史迁移到永久付费波身份");
		const auto& migrated=old["coldStorage"]["boundedTrials"]["records"][0];
		Expect(migrated["paidWaves"]==nlohmann::json::array({10}) && migrated["latestPaidWave"]==10
			&& migrated["cost"]==48 && migrated["production"]==60 && migrated["unresolved"]==false,
			"仅迁移旧档可知最新波，保留累计账；真钱已回本可释放未决位");
		for(const auto* key:{"enemyIce","initialEnemyIce","spent","workerIncome","decisions","elapsed"})
			Expect(old["coldStorage"][key]==original["coldStorage"][key],"迁移不改变真钱与真实时钟");
		const auto once=old;
		Expect(SaveSchema::UpgradeLevelDocument(old,error) && old==once,"v31重复迁移不清paidWaves或生产");
		for(int defect=0;defect<4;++defect) {
			auto broken=original;
			auto& ice=broken["coldStorage"];auto& saved=ice["boundedTrials"]["records"][0];
			if(defect==0) saved.erase("cost");
			else if(defect==1) saved["paidWaves"]=nlohmann::json::array({9,10});
			else if(defect==2) ice["spent"]=47;
			else ice["elapsed"]="120";
			const auto badRecord=saved;
			Expect(SaveSchema::UpgradeLevelDocument(broken,error)
				&& broken["coldStorage"]["boundedTrials"]["disabled"]==true,
				"损坏v30试验或账本只禁用后续试验，仍允许正常关卡读档");
			Expect(broken["coldStorage"]["boundedTrials"]["records"][0]==badRecord,
				"非法旧记录不得被修剪为空历史或凭空补成新波证明");
		}
	}
	{
		std::string error;
		nlohmann::json previous={{"schemaVersion",31},{"coldStorage",{{"elapsed",3600},{"plantKillIdleSeconds",90},
			{"enemyIce",2602},{"playerIce",422},{"troopPlantKills",5}}}};
		Expect(SaveSchema::UpgradeLevelDocument(previous,error) && previous["coldStorage"]["troopNoKillSeconds"]==90,
			"旧档只继承可核实无击杀下界，不由总时长追溯判负");
		Expect(previous["coldStorage"]["enemyIce"]==2602 && previous["coldStorage"]["troopPlantKills"]==5,
			"久守迁移保留钱包和实际击杀");
		previous["coldStorage"]["troopNoKillSeconds"]=321.5f;
		const auto once=previous;
		Expect(SaveSchema::UpgradeLevelDocument(previous,error) && previous==once,"久守倒计时重复加载不重置");
		previous={{"schemaVersion",31},{"coldStorage",{{"elapsed",3600}}}};
		Expect(SaveSchema::UpgradeLevelDocument(previous,error) && previous["coldStorage"]["troopNoKillSeconds"]==0,
			"无可信击杀时间的旧档从零计时");
	}
	{
		std::string error;
		nlohmann::json old = {{ "schemaVersion", 9 }, { "adventureLevel", 82 },
			{ "crazyDaveTutorialsSeen", { 82 } }};
		Expect(SaveSchema::UpgradePlayerDocument(old, error), "v9 玩家档应新增入场提示记录");
		Expect(old["firstAreaEntryChoiceMade"] == false && old["coldStorageEntryNoticeSeen"] == false
			&& old["weatherStationEntryNoticeSeen"] == false,
			"进度与戴夫已读不能代替尚未做出的入场选择");
		old["firstAreaEntryChoiceMade"] = true;
		old["coldStorageEntryNoticeSeen"] = true;
		old["weatherStationEntryNoticeSeen"] = true;
		old["schemaVersion"] = 9;
		Expect(SaveSchema::UpgradePlayerDocument(old, error)
			&& old["firstAreaEntryChoiceMade"] == true && old["coldStorageEntryNoticeSeen"] == true
			&& old["weatherStationEntryNoticeSeen"] == true,
			"迁移必须保留已有入场选择与确认记录");
		const auto saved = old;
		Expect(SaveSchema::UpgradePlayerDocument(old, error) && old == saved,
			"再次升级玩家档不能重置一次性提示");
	}
	TestVersionFourPlayerUpgradeAddsCrazyDaveTutorialsSeen();
    {
        nlohmann::json player={{"schemaVersion",10},{"adventureLevel",96},{"havecards",nlohmann::json::array()}};
        std::string error;
        Expect(SaveSchema::UpgradePlayerDocument(player,error),"rain bamboo player migration");
        Expect(player["havecards"].size()==1 && player["havecards"][0]==static_cast<int>(PlantType::PLANT_RAINBAMBOO),"completed 11-5 grants missing bamboo once");
        Expect(SaveSchema::UpgradePlayerDocument(player,error) && player["havecards"].size()==1,"bamboo reward migration is idempotent");
    }

    {
        std::string error;
        nlohmann::json old={{"schemaVersion",36},{"rainIntensity",3},{"plants",nlohmann::json::array({{{"id",17},{"health",120}}})}};
        Expect(SaveSchema::UpgradeLevelDocument(old,error), "v36 flood migration");
        Expect(old["watersideFlood"]["water"]==0 && old["plants"][0]["watersideHazard"]["elapsed"]==0,
            "old saves gain no historic flood or drowning debt");
        old["watersideFlood"]["water"]=53.5f;
        old["plants"][0]["watersideHazard"]={{"kind",1},{"elapsed",12.0f}};
        const auto saved=old;
        Expect(SaveSchema::UpgradeLevelDocument(old,error) && old==saved, "current flood save is stable");
    }
    {
        std::string error;
        nlohmann::json old = {{"schemaVersion",37},{"watersideFlood",{{"water",91.5f}}},
            {"plants",nlohmann::json::array({{{"id",17},{"health",120}}})}};
        const auto plants = old["plants"];
        Expect(SaveSchema::UpgradeLevelDocument(old,error), "v37 overflow migration");
        Expect(old["watersideFlood"]["water"]==91.5f && old["watersideFlood"]["overflow"]==0
            && old["watersideFlood"]["targets"].empty() && old["plants"]==plants,
            "overflow migration preserves water and plant identity without historic surge debt");
        old["watersideFlood"]["overflow"]=12.5f;
        old["watersideFlood"]["warningRemaining"]=2.5f;
        old["watersideFlood"]["targets"]={17,18};
        const auto saved=old;
        Expect(SaveSchema::UpgradeLevelDocument(old,error) && old==saved, "pending surge snapshot remains stable");
    }
    {
        std::string error;
        for (int progress : {103, 104, 105}) {
            nlohmann::json player = {{"schemaVersion", 12}, {"adventureLevel", progress},
                {"havecards", nlohmann::json::array({static_cast<int>(PlantType::PLANT_PEASHOOTER)})}};
            Expect(SaveSchema::UpgradePlayerDocument(player, error), "thorn lily reward migration succeeds");
            Expect(player["adventureLevel"] == progress && player["havecards"].size() == (progress > 103 ? 2 : 1),
                "thorn lily migration requires completed 12-4 and preserves progress");
            const auto once = player;
            Expect(SaveSchema::UpgradePlayerDocument(player, error) && player == once,
                "thorn lily reward migration is idempotent");
        }
    }
    {
        std::string error;
        for (int progress : {105, 106, 107}) {
            nlohmann::json player = {{"schemaVersion", 13}, {"adventureLevel", progress},
                {"havecards", nlohmann::json::array({static_cast<int>(PlantType::PLANT_PEASHOOTER)})}};
            Expect(SaveSchema::UpgradePlayerDocument(player, error), "floating sunflower migration succeeds");
            Expect(player["adventureLevel"] == progress && player["havecards"].size() == (progress >= 106 ? 2 : 1),
                "floating sunflower requires completed 12-6 without changing progress");
            const auto once = player;
            Expect(SaveSchema::UpgradePlayerDocument(player, error) && player == once, "floating sunflower reward is idempotent");
        }
    }
	TestCurrentLevelDocumentIsStable();
    {
        std::string error;
        for (int progress : {101, 102}) {
            nlohmann::json player = {{"schemaVersion", 11}, {"adventureLevel", progress},
                {"havecards", nlohmann::json::array({static_cast<int>(PlantType::PLANT_PEASHOOTER)})}};
            Expect(SaveSchema::UpgradePlayerDocument(player, error), "lotus reward migration succeeds");
            Expect(player["havecards"].size() == (progress == 102 ? 2 : 1),
                "only completed 12-2 players receive lotus reward");
            const auto saved = player;
            Expect(SaveSchema::UpgradePlayerDocument(player, error) && player == saved,
                "lotus reward migration does not duplicate cards");
        }
        nlohmann::json level = {{"schemaVersion", 38},
            {"bullets", nlohmann::json::array({{{"type", 0}, {"damage", 47}}})}};
        Expect(SaveSchema::UpgradeLevelDocument(level, error)
            && level["salvageZombiesSpawnedThisWave"] == 0 && level["bullets"][0]["damage"] == 47
            && level["bullets"][0]["type"] == 0 && level["bullets"][0]["workshopHeavyShot"] == false,
            "salvage migration initializes quota without altering existing projectiles");
        level["salvageZombiesSpawnedThisWave"] = 1;
        const auto saved = level;
        Expect(SaveSchema::UpgradeLevelDocument(level, error) && level == saved,
            "current salvage quota remains consumed after migration");
    }
	{
		std::string error;
		nlohmann::json old = {{"schemaVersion", 34}, {"coldStorage", {
			{"enemyIce", 400}, {"playerIce", 250}, {"decisions", 8},
			{"pending", nlohmann::json::array({{{"type", 0}, {"cost", 4}, {"remaining", 2}}})}}}};
		const auto economy = old["coldStorage"];
		Expect(SaveSchema::UpgradeLevelDocument(old, error), "v34 出怪模式迁移成功");
		Expect(old["coldStorage"]["randomSpawns"] == false
			&& old["coldStorage"]["randomWeatherRemaining"] == 45.0f, "旧局继续指挥官，不随机切换");
		for (const auto& [key, value] : economy.items())
			Expect(old["coldStorage"][key] == value, "模式迁移不改钱包、波号和已付队列");
		old["coldStorage"]["randomSpawns"] = true;
		old["coldStorage"]["randomWeatherRemaining"] = 13.5f;
		const auto current = old;
		Expect(SaveSchema::UpgradeLevelDocument(old, error) && old == current, "新档保留随机模式与天气倒计时");
	}
	TestStarRoofReferenceMigration();
    {
        std::string error;
        for (int phase : {0, 1, 2, 3}) {
            nlohmann::json level = {{"schemaVersion", 39}, {"zombies", nlohmann::json::array({
                {{"type", static_cast<int>(ZombieType::ZOMBIE_ENGINEERING_SHIP)},
                 {"extraData", {{"shipPhase", phase}, {"shipPhaseRemaining", 1.25f},
                     {"shipReinforced", true}, {"shipReinforcementCount", 6}}}}})}};
            Expect(SaveSchema::UpgradeLevelDocument(level, error), "engineering ship volley migration succeeds");
            auto& extra = level["zombies"][0]["extraData"];
            Expect(extra["shipVolleyShotsRemaining"] == (phase == 1 ? 1 : 0)
                && extra["shipPhaseRemaining"] == 1.25f && extra["shipReinforced"] == true
                && extra["shipReinforcementCount"] == 6, "old ship preserves phase and consumed guards without adding a followup");
            extra["shipVolleyShotsRemaining"] = 2;
            const auto saved = level;
            Expect(SaveSchema::UpgradeLevelDocument(level, error) && level == saved,
                "current volley is not reset on repeated load");
        }
    }
	{
		nlohmann::json old = {{"schemaVersion", 41}, {"level", 9}, {"sun", 1200}, {"currentWave", 18}};
		std::string error;
		Expect(SaveSchema::UpgradeLevelDocument(old, error), "sunlit ground migration succeeds");
		Expect(old["sunlitGround"].empty() && old["sun"] == 1200 && old["currentWave"] == 18,
			"old gardens start empty without rewriting the player's economy or wave");
		old["sunlitGround"] = {{{"row", 1}, {"column", 3}, {"elapsed", 20.0f}}};
		const auto saved = old;
		Expect(SaveSchema::UpgradeLevelDocument(old, error) && old == saved,
			"current sunlit progress survives repeated upgrades");
	}
	TestSunCollectionMigration();
	TestLegacyLevelUpgradePreservesGameplayState();
	TestVersionOneLevelUpgradeDefersFogInitializationToBoard();
	TestVersionTwoLevelUpgradePreservesFogStrength();
	TestVersionThreeLevelUpgradeAddsIceCrackDrillState();
	TestVersionFourLevelUpgradeAddsWeatherJammerState();
	TestVersionFiveLevelUpgradeAddsRedeyeWaveCapState();
	TestVersionSixLevelUpgradeDefaultsOpeningColdWaveUnconsumed();
	TestVersionSevenLevelUpgradeAddsPolarNightState();
	TestVersionEightLevelUpgradeAddsAdaptiveDamageOriginState();
	TestVersionTenLevelUpgradePreservesLegacyTemporalSemantics();
	TestVersionElevenLevelUpgradeStartsRepeatableFinaleCooldowns();
	TestFutureVersionIsRejectedTransactionally();
	TestInvalidRootAndVersionAreRejected();

	if (gFailureCount == 0) {
		std::cout << "SaveSchemaTests passed\n";
	}
	return gFailureCount == 0 ? 0 : 1;
}
