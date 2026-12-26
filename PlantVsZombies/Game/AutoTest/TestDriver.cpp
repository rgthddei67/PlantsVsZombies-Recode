#include "FrameworkProbe.h"
#include "AnimationFilterProbe.h"
#include <exception>
#include "Utf8.h"
#include <chrono>
#include <cstdlib>
#include <mutex>
#if defined(_WIN32)
#include <Windows.h>
#endif
#include "GameRandom.h"
#include "Game/AI/ColdStoragePolicy.h"
#include "Game/AI/ColdStoragePlanner.h"
#include "Game/AI/ColdStoragePlanEvaluator.h"
#include "TestDriver.h"
#include "CobSparringVisibility.h"
#include "Game/AI/ColdStorageSearch.h"
#include "Game/AI/ColdStorageFormationSeeds.h"
#include "../../GameApp.h"
#include "Game/IZombieCardBar.h"
#include "Game/Plant/AnchorLotus.h"
#include "Game/Zombie/HeavyDiverZombie.h"
#include "Game/Zombie/SalvageZombie.h"
#include "Game/Plant/LotusPult.h"
#include "Game/Plant/ThornLily.h"
#include "Game/Zombie/SludgeZombie.h"
#include "Game/Zombie/ZombieIdentityVisuals.h"
#include "Game/Zombie/LotusParasolZombie.h"
#include "Game/Plant/FloatSunflower.h"
#include "Game/Plant/MendingCotton.h"
#include "Game/Plant/RainBamboo.h"
#include "Game/Zombie/FloodMortarZombie.h"
#include "Game/Zombie/FogFerryZombie.h"
#include "Game/Zombie/PressureShooterZombie.h"
#include "../../GameInfoSaver.h"
#include "Game/Workshop/WorkshopGuide.h"
#include "../../Renderer/VulkanRenderer.h"
#include "../../Renderer/VulkanContext.h"
#include "../../Renderer/OpenGLRenderer.h"
#include "../../DeltaTime.h"
#include "../../Logger.h"
#include "../../ResourceKeys.h"
#include "../../CursorManager.h"
#include "../../UI/Button.h"
#include "../../UI/GameMessageBox.h"
#include "../SceneManager.h"
#include "../GameScene.h"
#include "../CrazyDaveDialog.h"
#include "../GameObjectManager.h"
#include "../AdventureProgression.h"
#include "../AnimatedObject.h"
#include "../GameSelectScene.h"
#include "../MainMenuScene.h"
#include "../ZombieAlmanacScene.h"
#include "../PlantAlmanacScene.h"
#include "../ChooseCardUI.h"
#include "Game/Board/Board.h"
#include "Game/Board/ColdStorageDeploymentRules.h"
#include "Game/Board/ColdStorageSkillRules.h"
#include "../Ladder.h"
#include "../IceWall.h"
#include "../GroundRift.h"
#include "../Sun.h"
#include "../LawnMower.h"
#include "../AudioSystem.h"
#include "../AdaptiveMusicPlayer.h"
#include "../Card.h"
#include "../CardSlotManager.h"
#include "../ShadowComponent.h"
#include "../Plant/GameDataManager.h"
#include "../Plant/PlantType.h"
#include "../Plant/PlantUpgradeRules.h"
#include "../Plant/Plant.h"
#include "../Plant/Imitater.h"
#include "../Plant/SunFlower.h"
#include "../Plant/Plantern.h"
#include "../Plant/WallNut.h"
#include "../Plant/SnowAnchorNut.h"
#include "../Plant/LilyPad.h"
#include "../Plant/Squash.h"
#include "../Plant/ThreePeater.h"
#include "../Plant/TangleKelp.h"
#include "../Plant/Caltrop.h"
#include "../Plant/Shooter.h"
#include "../Plant/EliteScaredyShroom.h"
#include "../Plant/ScaredyShroom.h"
#include "../Plant/Cactus.h"
#include "../Plant/Blover.h"
#include "../Plant/SplitPea.h"
#include "../Plant/StarFruit.h"
#include "../Plant/PumpkinShell.h"
#include "../Plant/MagnetShroom.h"
#include "../Plant/FlowerPot.h"
#include "../Plant/CabbagePult.h"
#include "../Plant/MeltSnowPult.h"
#include "../Plant/FrostMine.h"
#include "../Plant/AlarmBellFlower.h"
#include "../Plant/FurnaceCoreFlower.h"
#include "../Plant/ListeningGrass.h"
#include "../Plant/IceMint.h"
#include "../Plant/ColdPineapple.h"
#include "../Plant/IceStorageNut.h"
#include "../Zombie/ColdChainGuardZombie.h"
#include "../Zombie/PressureGuardZombie.h"
#include "../Zombie/BoilerZombie.h"
#include "../Zombie/IceWorkerZombie.h"
#include "../Zombie/DisasterEngineerZombie.h"
#include "../Plant/ThunderFlower.h"
#include "../Plant/NorthStarFlower.h"
#include "../Plant/IceMirrorGrass.h"
#include "../Plant/BoundaryFlower.h"
#include "../Plant/PrismFlower.h"
#include "../Zombie/SunThiefZombie.h"
#include "../Zombie/CrystalDrummerZombie.h"
#include "../Plant/DawnLotus.h"
#include "../Plant/CherryBomb.h"
#include "../Plant/Jalapeno.h"
#include "../Plant/KernelPult.h"
#include "../Plant/MelonPult.h"
#include "../Plant/GloomShroom.h"
#include "../Plant/CoffeeBean.h"
#include "../Plant/Garlic.h"
#include "../Plant/CobCannon.h"
#include "../Plant/PlantFootprint.h"
#include "../Bullet/Bullet.h"
#include "../Zombie/ZombieType.h"
#include "../Zombie/Zombie.h"
#include "../Zombie/ZombieCharred.h"
#include "../Zombie/ZamboniCharred.h"
#include "../Zombie/ZamboniZombie.h"
#include "../Zombie/GildedZamboniZombie.h"
#include "../Zombie/BobsledTeamZombie.h"
#include "../Zombie/IceWallEngineerZombie.h"
#include "../Zombie/IceCrackDrillZombie.h"
#include "../Zombie/WeatherJammerZombie.h"
#include "../Zombie/ExcavatorZombie.h"
#include "../Zombie/IceStatueExecutionerZombie.h"
#include "../Zombie/SnowBurrowZombie.h"
#include "../Zombie/AdaptiveHelmetZombie.h"
#include "../Zombie/ThermalSniperZombie.h"
#include "../Zombie/AuroraPriestZombie.h"
#include "../Zombie/PolarClockmakerZombie.h"
#include "../Zombie/EliteDancerZombie.h"
#include "../Zombie/BackupDancerZombie.h"
#include "../Zombie/Polevaulter.h"
#include "../Zombie/DolphinRiderZombie.h"
#include "../Zombie/CrystalHornMinerZombie.h"
#include "../Zombie/JackInTheBoxZombie.h"
#include "../Zombie/EliteJackInTheBoxZombie.h"
#include "../Zombie/BalloonZombie.h"
#include "../Zombie/DiggerZombie.h"
#include "../Zombie/EliteDiggerZombie.h"
#include "../Zombie/PogoZombie.h"
#include "../Zombie/ElitePogoZombie.h"
#include "../Zombie/BungeeZombie.h"
#include "../Zombie/LadderZombie.h"
#include "../Zombie/EliteLadderZombie.h"
#include "../Zombie/CatapultCharred.h"
#include "../Zombie/CatapultZombie.h"
#include "../Zombie/EliteCatapultZombie.h"
#include "../Zombie/GargantuarCharred.h"
#include "../Zombie/GargantuarZombie.h"
#include "../Zombie/ImpCharred.h"
#include "../Zombie/ImpZombie.h"
#include "../Zombie/PoolNormalZombie.h"
#include "../Zombie/RoofMarshalZombie.h"
#include "../Zombie/EngineeringShipZombie.h"
#include "../Zombie/InsulatorZombie.h"
#include "../Zombie/HijackerZombie.h"
#include "../Zombie/HealerZombie.h"
#include "../Trophy.h"   // dump_state 输出奖杯坐标
#include "../WorkshopScene.h"
#include "../Crater.h"   // dump_state 输出毁灭菇弹坑
#include "../../Reanimation/Animator.h"   // dump_state 查询轨道可见性（如铁门僵尸手臂）
#include "../../ResourceManager.h"
#include "../../ParticleSystem/ParticleSystem.h"
#include <filesystem>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <unordered_map>
#include <SDL2/SDL.h>

namespace {
	/** 信息试探的假设上界与原最坏评分并列，不能把假想产出显示为实战回款。 */
	nlohmann::json TrialDecisionJson(const ColdStorageSearch::TrialDiagnostics& value) {
		return {{"signature",value.signature},{"bill",value.bill},{"cap",value.cap},{"removedCounters",value.removedCounters},
			{"robustScore",value.robustScore},{"robustCash",value.robustCash},{"robustPlantAssets",value.robustPlantAssets},
			{"potentialCash",value.potentialCash},{"potentialPlantAssets",value.potentialPlantAssets},
			{"robustBreach",value.robustBreach},{"potentialBreach",value.potentialBreach},
			{"complete",value.complete},{"selected",value.selected},
			{"reason",ColdStorageSearch::TrialRejectReasonName(value.reason)},
			{"historyReason",ColdStorageTrials::ReasonName(value.historyReason)}};
	}
	/** 公开机会的完整适用包络；逐卡覆盖档必须保留，不能只看全场总兵价。 */
	nlohmann::json ObservedContextJson(const ColdStorageResponse::Context& value) {
		return {{"readyPaidAreaMask",value.readyPaidAreaMask},{"exposedCapitalBand",value.exposedCapitalBand},
			{"nearestThreatBand",value.nearestThreatBand},{"readyFreeAreaCount",value.readyFreeAreaCount},
			{"economicPresent",value.economicPresent},{"complexPresent",value.complexPresent},
			{"coveredCapitalBands",value.coveredCapitalBands},{"legalPaidAreaMask",value.readyPaidAreaMask},
			{"learnablePaidAreaMask",value.learnablePaidAreaMask},{"uncoveredCapitalBand",value.uncoveredCapitalBand},
			{"uncoveredCoveredCapitalBands",value.uncoveredCoveredCapitalBands},
			{"committedCoveragePresent",value.committedCoveragePresent}};
	}
	/** 当前和搜索捕获的证据使用同一格式，只读导出，不推进窗口或补造非响应样本。 */
	nlohmann::json ObservedResponseJson(const ColdStorageResponse::Forecast& value) {
		nlohmann::json out={{"revision",value.revision},{"sampledAt",value.sampledAt},
			{"currentExposureSeconds",value.currentExposureSeconds},{"currentOpportunity",value.currentOpportunity},
			{"sourceExposureSeconds",value.sourceExposureSeconds},{"currentContext",ObservedContextJson(value.currentContext)},
			{"profiles",nlohmann::json::array()}};
		for(const auto& profile:value.profiles) out["profiles"].push_back({{"context",ObservedContextJson(profile.context)},
			{"windowSeconds",profile.windowSeconds},{"weight",profile.weight},{"encounters",profile.encounters},
			{"nonResponses",profile.nonResponses},{"allowWeakTransfer",profile.allowWeakTransfer}});
		return out;
	}
	/** 行为排序单列诊断；保留原完整最坏世界差额，无证据和未完成也明确输出失败原因。 */
	nlohmann::json ObservedDecisionJson(const ColdStorageSearch::ObservedDecisionDiagnostics& value) {
        nlohmann::json candidate=nlohmann::json::array();
        for(const auto& member:value.candidate) candidate.push_back({{"type",member.type},{"row",member.row},{"cost",member.cost},
            {"delay",member.delay},{"future",member.future}});
		nlohmann::json reasons=nlohmann::json::array();
		if(value.profiles==0) reasons.push_back("no_profile");
		if(value.incomplete>0) reasons.push_back("incomplete");
		if(value.valueRejected>0) reasons.push_back("value");
		if(value.capitalRejected>0) reasons.push_back("capital");
		if(value.allowanceRejected>0) reasons.push_back("risk_allowance");
		if(value.profiles>0 && value.evaluated==0 && value.incomplete==0) reasons.push_back("not_evaluated");
		return {{"candidate",std::move(candidate)},{"profiles",value.profiles},{"evaluated",value.evaluated},{"incomplete",value.incomplete},
			{"valueRejected",value.valueRejected},{"capitalRejected",value.capitalRejected},{"allowanceRejected",value.allowanceRejected},
			{"selected",value.selected},{"phased",value.phased},{"revision",value.revision},
			{"outcome",value.selected ? "selected" : value.evaluated>0 ? "incumbent_retained" : "not_evaluated"},
			{"rejectReasons",std::move(reasons)},{"windowSeconds",value.windowSeconds},{"weight",value.weight},
			{"riskCap",value.riskCap},{"plannedBill",value.plannedBill},{"robustDelta",value.robustDelta},
			{"behaviorDelta",value.behaviorDelta},{"combinedDelta",value.combinedDelta},{"incumbentDelta",value.incumbentDelta},
			{"behaviorFutureWorldsPurchased",value.behaviorFutureWorldsPurchased},
            {"robustDelayedWorlds",value.robustDelayedWorlds},{"behaviorDelayedWorlds",value.behaviorDelayedWorlds},
			{"behaviorFutureSpent",value.behaviorFutureSpent},{"behaviorFuturePurchasedAt",value.behaviorFuturePurchasedAt}};
	}
	/** 同局面诊断和实战取证共用完整进攻覆盖，生成过但未积分的候选不计数。 */
	nlohmann::json AssaultTimingJson(const ColdStorageSearch::AssaultSearchDiagnostics& value) {
		return {{"continuationEvaluated",value.continuationEvaluated},{"continuationUnavailable",value.continuationUnavailable},{"continuationValueRejected",value.continuationValueRejected},
			{"continuationCapitalRejected",value.continuationCapitalRejected},{"timingEvaluated",value.timingEvaluated},{"jointEvaluated",value.jointEvaluated},
			{"jointLargestPlan",value.jointLargestPlan},{"jointAfterStrike",value.jointAfterStrike},
			{"jointValueRejected",value.jointValueRejected},{"jointRegroupRejected",value.jointRegroupRejected},
			{"jointCapitalRejected",value.jointCapitalRejected},{"jointDeepSearches",value.jointDeepSearches},
			{"jointProposalsRetained",value.jointProposalsRetained}};
	}
	/** 导出实际现金估值输入，供脚本独立复算；不把算法自行报告的倍率当成验证依据。 */
	nlohmann::json CapitalInputsJson(const ColdStorageSearch::CapitalUtilityInputs& inputs) {
		return {{"budget",inputs.budget},{"capacity",inputs.capacity},{"recoveryReserve",inputs.recoveryReserve},
			{"highestAffordableTroopCost",inputs.highestAffordableTroopCost},
			{"fundableUnlockTroopCost",inputs.fundableUnlockTroopCost},{"weatherStation",inputs.weatherStation}};
	}
	const char* ObjectTypeName(ObjectType type)
	{
		switch (type) {
		case ObjectType::OBJECT_UI: return "UI";
		case ObjectType::OBJECT_PLANT: return "PLANT";
		case ObjectType::OBJECT_ZOMBIE: return "ZOMBIE";
		case ObjectType::OBJECT_BULLET: return "BULLET";
		case ObjectType::OBJECT_COIN: return "COIN";
		case ObjectType::OBJECT_LAWNMOWER: return "LAWNMOWER";
		case ObjectType::OBJECT_PARTICLE: return "PARTICLE";
		default: return "NONE";
		}
	}

	const char* EliteJackTargetingModeName(
		EliteJackInTheBoxZombie::PlantTargetingMode mode)
	{
		using Mode = EliteJackInTheBoxZombie::PlantTargetingMode;
		switch (mode) {
		case Mode::FORCED: return "FORCED";
		case Mode::GREEDY: return "GREEDY";
		case Mode::MONTE_CARLO: return "MONTE_CARLO";
		case Mode::CHARMED_RANDOM: return "CHARMED_RANDOM";
		default: return "NONE";
		}
	}

	const char* DiggerPhaseName(DiggerZombie::Phase phase)
	{
		using Phase = DiggerZombie::Phase;
		switch (phase) {
		case Phase::TUNNELING: return "TUNNELING";
		case Phase::RISING: return "RISING";
		case Phase::STUNNED: return "STUNNED";
		case Phase::WALKING_WITH_PICKAXE: return "WALKING_WITH_PICKAXE";
		case Phase::TUNNELING_PAUSE_WITHOUT_PICKAXE:
			return "TUNNELING_PAUSE_WITHOUT_PICKAXE";
		case Phase::RISING_WITHOUT_PICKAXE: return "RISING_WITHOUT_PICKAXE";
		case Phase::WALKING_WITHOUT_PICKAXE: return "WALKING_WITHOUT_PICKAXE";
		default: return "UNKNOWN";
		}
	}

	const char* GargantuarPhaseName(GargantuarZombie::Phase phase)
	{
		switch (phase) {
		case GargantuarZombie::Phase::WALKING: return "WALKING";
		case GargantuarZombie::Phase::SMASHING: return "SMASHING";
		case GargantuarZombie::Phase::THROWING: return "THROWING";
		default: return "UNKNOWN";
		}
	}

	const char* GargantuarWeaponName(GargantuarZombie::WeaponVariant variant)
	{
		switch (variant) {
		case GargantuarZombie::WeaponVariant::TELEPHONE_POLE: return "TELEPHONE_POLE";
		case GargantuarZombie::WeaponVariant::DUCK_SIGN: return "DUCK_SIGN";
		case GargantuarZombie::WeaponVariant::ZOMBIE: return "ZOMBIE";
		default: return "UNKNOWN";
		}
	}

	const char* ImpPhaseName(ImpZombie::Phase phase)
	{
		switch (phase) {
		case ImpZombie::Phase::WALKING: return "WALKING";
		case ImpZombie::Phase::THROWN: return "THROWN";
		case ImpZombie::Phase::LANDING: return "LANDING";
		default: return "UNKNOWN";
		}
	}

	const char* JackPhaseName(JackInTheBoxZombie::Phase phase)
	{
		switch (phase) {
		case JackInTheBoxZombie::Phase::RUNNING: return "RUNNING";
		case JackInTheBoxZombie::Phase::POPPING: return "POPPING";
		case JackInTheBoxZombie::Phase::DISARMED: return "DISARMED";
		default: return "UNKNOWN";
		}
	}

	const char* PogoPhaseName(PogoZombie::Phase phase)
	{
		switch (phase) {
		case PogoZombie::Phase::BOUNCING: return "BOUNCING";
		case PogoZombie::Phase::HIGH_BOUNCE: return "HIGH_BOUNCE";
		case PogoZombie::Phase::FORWARD_BOUNCE: return "FORWARD_BOUNCE";
		case PogoZombie::Phase::WALKING: return "WALKING";
		default: return "UNKNOWN";
		}
	}

	const char* BungeePhaseName(BungeeZombie::Phase phase)
	{
		switch (phase) {
		case BungeeZombie::Phase::DIVING: return "DIVING";
		case BungeeZombie::Phase::AT_BOTTOM: return "AT_BOTTOM";
		case BungeeZombie::Phase::GRABBING: return "GRABBING";
		case BungeeZombie::Phase::RISING: return "RISING";
		default: return "UNKNOWN";
		}
	}

	const char* BungeeTargetModeName(BungeeZombie::TargetMode mode)
	{
		return mode == BungeeZombie::TargetMode::MONTE_CARLO
			? "MONTE_CARLO" : "RANDOM";
	}

	const char* LadderClimbPhaseName(LadderClimbPhase phase)
	{
		switch (phase) {
		case LadderClimbPhase::NONE: return "NONE";
		case LadderClimbPhase::CLIMBING: return "CLIMBING";
		case LadderClimbPhase::FALLING: return "FALLING";
		default: return "UNKNOWN";
		}
	}

	const char* CursorTypeName(CursorType type)
	{
		switch (type) {
		case CursorType::ARROW: return "ARROW";
		case CursorType::HAND: return "HAND";
		case CursorType::IBEAM: return "IBEAM";
		case CursorType::CROSSHAIR: return "CROSSHAIR";
		case CursorType::WAIT: return "WAIT";
		case CursorType::SIZE_ALL: return "SIZE_ALL";
		case CursorType::NO: return "NO";
		case CursorType::CUSTOM: return "CUSTOM";
		}
		return "UNKNOWN";
	}

	const char* CobCannonPhaseName(CobCannon::Phase phase)
	{
		switch (phase) {
		case CobCannon::Phase::ARMING: return "ARMING";
		case CobCannon::Phase::CHARGING: return "CHARGING";
		case CobCannon::Phase::READY: return "READY";
		case CobCannon::Phase::FIRING: return "FIRING";
		default: return "UNKNOWN";
		}
	}

	const char* HealerTreatmentStateName(HealerZombie::TreatmentState state)
	{
		switch (state) {
		case HealerZombie::TreatmentState::IDLE: return "IDLE";
		case HealerZombie::TreatmentState::AREA: return "AREA";
		case HealerZombie::TreatmentState::FOCUSED: return "FOCUSED";
		case HealerZombie::TreatmentState::DISABLED: return "DISABLED";
		default: return "UNKNOWN";
		}
	}

	const char* HealerDecisionModeName(HealerZombie::DecisionMode mode)
	{
		return mode == HealerZombie::DecisionMode::MONTE_CARLO
			? "MONTE_CARLO" : "DETERMINISTIC";
	}

	const char* HealerDecisionActionName(HealerZombie::DecisionAction action)
	{
		switch (action) {
		case HealerZombie::DecisionAction::NONE: return "NONE";
		case HealerZombie::DecisionAction::AREA: return "AREA";
		case HealerZombie::DecisionAction::FOCUSED: return "FOCUSED";
		case HealerZombie::DecisionAction::WAIT: return "WAIT";
		default: return "UNKNOWN";
		}
	}

	const char* ZombieHelmTypeName(HelmType type)
	{
		switch (type) {
		case HelmType::HELMTYPE_NONE: return "HELMTYPE_NONE";
		case HelmType::HELMTYPE_TRAFFIC_CONE: return "HELMTYPE_TRAFFIC_CONE";
		case HelmType::HELMTYPE_BUCKET: return "HELMTYPE_BUCKET";
		case HelmType::HELMTYPE_FOOTBALL: return "HELMTYPE_FOOTBALL";
		case HelmType::HELMTYPE_DIGGER: return "HELMTYPE_DIGGER";
		case HelmType::HELMTYPE_BOBSLED: return "HELMTYPE_BOBSLED";
		case HelmType::HELMTYPE_WALLNUT: return "HELMTYPE_WALLNUT";
		case HelmType::HELMTYPE_TALLNUT: return "HELMTYPE_TALLNUT";
		case HelmType::HELMTYPE_INSULATOR: return "HELMTYPE_INSULATOR";
		case HelmType::HELMTYPE_CRYSTAL_HORN: return "HELMTYPE_CRYSTAL_HORN";
		case HelmType::HELMTYPE_PRESSURE_SHIELD: return "HELMTYPE_PRESSURE_SHIELD";
		case HelmType::HELMTYPE_ICE_SHIELD: return "HELMTYPE_ICE_SHIELD";
		case HelmType::HELMTYPE_ADAPTIVE: return "HELMTYPE_ADAPTIVE";
		case HelmType::HELMTYPE_AURORA_DEVICE: return "HELMTYPE_AURORA_DEVICE";
		case HelmType::HELMTYPE_CLOCK_DISK: return "HELMTYPE_CLOCK_DISK";
		default: return "UNKNOWN";
		}
	}

	const char* CatapultPhaseName(CatapultZombie::Phase phase)
	{
		switch (phase) {
		case CatapultZombie::Phase::WALKING: return "WALKING";
		case CatapultZombie::Phase::SHOOTING: return "SHOOTING";
		case CatapultZombie::Phase::RELOADING: return "RELOADING";
		case CatapultZombie::Phase::CALTROP_DYING: return "CALTROP_DYING";
		default: return "UNKNOWN";
		}
	}

	const char* PlantBungeeStateName(PlantBungeeState state)
	{
		switch (state) {
		case PlantBungeeState::NONE: return "NONE";
		case PlantBungeeState::GRABBING: return "GRABBING";
		case PlantBungeeState::RISING: return "RISING";
		default: return "UNKNOWN";
		}
	}

	const char* AirborneDefenseStateName(AirborneDefenseState state)
	{
		switch (state) {
		case AirborneDefenseState::INACTIVE: return "INACTIVE";
		case AirborneDefenseState::ACTIVATING: return "ACTIVATING";
		case AirborneDefenseState::REFLECTING: return "REFLECTING";
		default: return "UNKNOWN";
		}
	}

	bool BoundsIntersect(const SDL_FRect& a, const SDL_FRect& b)
	{
		return a.x <= b.x + b.w && a.x + a.w >= b.x
			&& a.y <= b.y + b.h && a.y + a.h >= b.y;
	}

#define PT(n) { #n, PlantType::n }
	const std::unordered_map<std::string, PlantType> kPlantNames = {
		PT(PLANT_PEASHOOTER), PT(PLANT_SUNFLOWER), PT(PLANT_CHERRYBOMB), PT(PLANT_WALLNUT),
		PT(PLANT_POTATOMINE), PT(PLANT_SNOWPEA), PT(PLANT_CHOMPER), PT(PLANT_REPEATER),
		PT(PLANT_PUFFSHROOM), PT(PLANT_SUNSHROOM), PT(PLANT_FUMESHROOM),
		PT(PLANT_HYPNOSHROOM), PT(PLANT_SCAREDYSHROOM), PT(PLANT_ICESHROOM), PT(PLANT_ICEFUMESHROOM),
		PT(PLANT_DOOMSHROOM),
		PT(PLANT_LILYPAD), PT(PLANT_SQUASH), PT(PLANT_THREEPEATER), PT(PLANT_TANGLEKELP),
		PT(PLANT_JALAPENO), PT(PLANT_SPIKEWEED), PT(PLANT_TORCHWOOD), PT(PLANT_TALLNUT),
		PT(PLANT_SEASHROOM), PT(PLANT_PLANTERN), PT(PLANT_CACTUS), PT(PLANT_BLOVER),
		PT(PLANT_SPLITPEA), PT(PLANT_STARFRUIT), PT(PLANT_PUMPKINSHELL), PT(PLANT_MAGNETSHROOM),
		PT(PLANT_CABBAGEPULT), PT(PLANT_FLOWERPOT), PT(PLANT_KERNELPULT), PT(PLANT_INSTANT_COFFEE),
		PT(PLANT_GARLIC), PT(PLANT_UMBRELLA), PT(PLANT_MARIGOLD), PT(PLANT_MELONPULT),
		PT(PLANT_GATLINGPEA), PT(PLANT_TWINSUNFLOWER), PT(PLANT_GLOOMSHROOM), PT(PLANT_CATTAIL),
		PT(PLANT_WINTERMELON), PT(PLANT_GOLD_MAGNET), PT(PLANT_SPIKEROCK), PT(PLANT_COBCANNON),
		PT(PLANT_IMITATER), PT(PLANT_EXPLODE_O_NUT), PT(PLANT_GIANT_WALLNUT), PT(PLANT_SPROUT),
		PT(PLANT_LEFTPEATER), PT(PLANT_ELITE_SCAREDYSHROOM), PT(PLANT_TOXICPEASHOOTER),
		PT(PLANT_GROUNDINGSHROOM), PT(PLANT_LIGHTNINGRODPOT),
		PT(PLANT_SNOWANCHORNUT), PT(PLANT_DEEPWINTERMELON),
		PT(PLANT_MELTSNOWPULT),
		PT(PLANT_FROSTMINE),
		PT(PLANT_ALARMBELLFLOWER),
		PT(PLANT_FURNACECOREFLOWER),
		PT(PLANT_LISTENINGGRASS),
		PT(PLANT_AURORATORCHWOOD),
		PT(PLANT_NORTHSTARFLOWER), PT(PLANT_ICEMIRRORGRASS),
		PT(PLANT_BOUNDARYFLOWER), PT(PLANT_DAWNLOTUS), PT(PLANT_CARRYVINE), PT(PLANT_ECHOSHROOM), PT(PLANT_PRISMFLOWER), PT(PLANT_AMBERLICHEN), PT(PLANT_ICEMINT), PT(PLANT_COLDPINEAPPLE), PT(PLANT_ICESTORAGENUT), PT(PLANT_ICEVOUCHER), PT(PLANT_THUNDERFLOWER), PT(PLANT_MENDINGCOTTON), PT(PLANT_ANCHORLOTUS), PT(PLANT_LOTUSPULT), PT(PLANT_THORNLILY), PT(PLANT_FLOATSUNFLOWER), PT(PLANT_RAINBAMBOO),
	};
#undef PT
#define BT(n) { #n, BulletType::n }
	const std::unordered_map<std::string, BulletType> kBulletNames = {
		BT(BULLET_PEA), BT(BULLET_SNOWPEA), BT(BULLET_CABBAGE), BT(BULLET_MELON), BT(BULLET_PUFF), BT(BULLET_WINTERMELON), BT(BULLET_FIREBALL),
		BT(BULLET_SPIKE), BT(BULLET_STAR), BT(BULLET_BASKETBALL), BT(BULLET_KERNEL), BT(BULLET_BUTTER),
		BT(BULLET_TOXICPEA), BT(BULLET_TOXICFIREBALL),
		BT(BULLET_MELT_SNOW), BT(BULLET_SALT_CRYSTAL),
		BT(BULLET_AURORA_PEA),
		BT(BULLET_THERMAL_PULSE), BT(BULLET_THUNDER_SEED), BT(BULLET_PRESSURE), BT(BULLET_SLUDGE), BT(BULLET_RAIN_BAMBOO), BT(BULLET_FLOOD_MORTAR), BT(BULLET_LOTUS_SEED), BT(BULLET_LOTUS_FRAGMENT),
	};
#undef BT
#define ZT(n) { #n, ZombieType::n }
	const std::unordered_map<std::string, ZombieType> kZombieNames = {
		ZT(ZOMBIE_NORMAL), ZT(ZOMBIE_TRAFFIC_CONE), ZT(ZOMBIE_POLEVAULTER), ZT(ZOMBIE_ELITE_POLEVAULTER), ZT(ZOMBIE_BUCKET),
		ZT(ZOMBIE_FASTBUCKET), ZT(ZOMBIE_NEWSPAPER), ZT(ZOMBIE_FASTPAPER), ZT(ZOMBIE_DOOR),
		ZT(ZOMBIE_FOOTBALL), ZT(ZOMBIE_DANCER), ZT(ZOMBIE_BACKUP_DANCER), ZT(ZOMBIE_ELITE_DANCER), ZT(ZOMBIE_PINK_FOOTBALL),
		ZT(ZOMBIE_REINFORCED_DOOR),
		ZT(ZOMBIE_POOL_NORMAL), ZT(ZOMBIE_POOL_CONE), ZT(ZOMBIE_POOL_BUCKET),
		ZT(ZOMBIE_ZAMBONI), ZT(ZOMBIE_GILDED_ZAMBONI), ZT(ZOMBIE_DOLPHIN_RIDER), ZT(ZOMBIE_ELITE_DOLPHIN_RIDER),
		ZT(ZOMBIE_JACK_IN_THE_BOX), ZT(ZOMBIE_ELITE_JACK_IN_THE_BOX), ZT(ZOMBIE_BALLOON),
		ZT(ZOMBIE_DIGGER), ZT(ZOMBIE_ELITE_DIGGER), ZT(ZOMBIE_POGO), ZT(ZOMBIE_ELITE_POGO),
		ZT(ZOMBIE_BUNGEE), ZT(ZOMBIE_LADDER), ZT(ZOMBIE_ELITE_LADDER), ZT(ZOMBIE_CATAPULT), ZT(ZOMBIE_ELITE_CATAPULT),
		ZT(ZOMBIE_YETI),
		ZT(ZOMBIE_GARGANTUAR), ZT(ZOMBIE_IMP), ZT(ZOMBIE_BOSS), ZT(ZOMBIE_PEA_HEAD),
		ZT(ZOMBIE_WALLNUT_HEAD), ZT(ZOMBIE_JALAPENO_HEAD), ZT(ZOMBIE_GATLING_HEAD),
		ZT(ZOMBIE_SQUASH_HEAD), ZT(ZOMBIE_TALLNUT_HEAD), ZT(ZOMBIE_REDEYE_GARGANTUAR), ZT(ZOMBIE_ROOF_MARSHAL),
		ZT(ZOMBIE_INSULATOR), ZT(ZOMBIE_HIJACKER), ZT(ZOMBIE_HEALER),
		ZT(ZOMBIE_GROUNDING), ZT(ZOMBIE_BOBSLED_TEAM), ZT(ZOMBIE_ICE_WALL_ENGINEER),
		ZT(ZOMBIE_ICE_CRACK_DRILL), ZT(ZOMBIE_WEATHER_JAMMER),
		ZT(ZOMBIE_ICE_STATUE_EXECUTIONER),
		ZT(ZOMBIE_SNOW_BURROW),
		ZT(ZOMBIE_ADAPTIVE_HELMET),
		ZT(ZOMBIE_THERMAL_SNIPER),
		ZT(ZOMBIE_RIVET_SHIELD), ZT(ZOMBIE_LINE_CUTTER), ZT(ZOMBIE_WALL_BREAKER),
		ZT(ZOMBIE_OVERDRIVE_FOREMAN), ZT(ZOMBIE_ARMORED_FORKLIFT), ZT(ZOMBIE_FURNACE_GIANT),
		ZT(ZOMBIE_LEGION_MARSHAL),
		ZT(ZOMBIE_AURORA_PRIEST), ZT(ZOMBIE_POLAR_CLOCKMAKER),
		ZT(ZOMBIE_EXCAVATOR), ZT(ZOMBIE_CRYSTAL_HORN_MINER), ZT(ZOMBIE_SUN_THIEF), ZT(ZOMBIE_CRYSTAL_DRUMMER), ZT(ZOMBIE_ICE_WORKER), ZT(ZOMBIE_BOILER), ZT(ZOMBIE_COLD_CHAIN_GUARD), ZT(ZOMBIE_DISASTER_ENGINEER), ZT(ZOMBIE_PRESSURE_SHOOTER), ZT(ZOMBIE_FLOOD_MORTAR), ZT(ZOMBIE_FOG_FERRY), ZT(ZOMBIE_HEAVY_DIVER), ZT(ZOMBIE_SALVAGE), ZT(ZOMBIE_SLUDGE), ZT(ZOMBIE_LOTUS_PARASOL), ZT(ZOMBIE_ENGINEERING_SHIP), ZT(ZOMBIE_PRESSURE_GUARD),
	};
#undef ZT
#define PK(n) { #n, PerkType::n }
	const std::unordered_map<std::string, PerkType> kPerkNames = {
		PK(PLANT_DAMAGE_UP), PK(ZOMBIE_HEALTH_UP), PK(ZOMBIE_DAMAGE_RESIST),
		PK(ZOMBIE_DAMAGE_UP), PK(ZOMBIE_INVULN_HITS), PK(PLANT_REGEN),
		PK(PLANT_ATTACK_SPEED), PK(PLANT_DAMAGE_REDUCTION), PK(PLANT_SUN_BONUS),
		PK(PLANT_CARD_RECHARGE), PK(PLANT_MIST_REFINING),
		PK(PLANT_CORROSIVE_TOXIN), PK(PLANT_UNYIELDING_ROOTS),
		PK(PLANT_DAMAGE_ECHO), PK(ZOMBIE_FOG_BREAKOUT), PK(ZOMBIE_DEATH_RELAY),
		PK(ZOMBIE_DEVOUR_REPAIR), PK(ZOMBIE_ARMOR_BREAK_RUSH),
	};
#undef PK
	const std::unordered_map<std::string, BoardState> kBoardStateNames = {
		{ "CHOOSE_CARD", BoardState::CHOOSE_CARD }, { "GAME", BoardState::GAME },
		{ "LOSE_GAME", BoardState::LOSE_GAME }, { "WIN", BoardState::WIN },
		{ "NONE", BoardState::NONE },
	};
	const std::unordered_map<std::string, DamageSource> kDamageSourceNames = {
		{ "PLANT", DamageSource::PLANT }, { "ZOMBIE", DamageSource::ZOMBIE },
		{ "OTHER", DamageSource::OTHER },
	};
	const std::unordered_map<std::string, RainIntensity> kRainIntensityNames = {
		{ "CLEAR", RainIntensity::CLEAR }, { "LIGHT", RainIntensity::LIGHT },
		{ "MEDIUM", RainIntensity::MEDIUM }, { "HEAVY", RainIntensity::HEAVY },
        { "TORRENT", RainIntensity::TORRENT },
	};
	const std::unordered_map<std::string, ColdWavePhase> kColdWavePhaseNames = {
		{ "CALM", ColdWavePhase::CALM }, { "COOLING", ColdWavePhase::COOLING },
		{ "COLD", ColdWavePhase::COLD }, { "THAWING", ColdWavePhase::THAWING },
	};
	const std::unordered_map<std::string, ColdWaveStrength> kColdWaveStrengthNames = {
		{ "WEAK", ColdWaveStrength::WEAK }, { "NORMAL", ColdWaveStrength::NORMAL },
		{ "STRONG", ColdWaveStrength::STRONG },
	};
	const std::unordered_map<std::string, FogWeatherIntensity> kFogWeatherIntensityNames = {
		{ "DEFAULT", FogWeatherIntensity::DEFAULT },
		{ "SMALL", FogWeatherIntensity::SMALL },
		{ "NORMAL", FogWeatherIntensity::NORMAL },
		{ "DENSE", FogWeatherIntensity::DENSE },
	};
	const std::unordered_map<std::string, PlanternGear> kPlanternGearNames = {
		{ "OFF", PlanternGear::OFF }, { "0", PlanternGear::OFF },
		{ "LOW", PlanternGear::LOW }, { "I", PlanternGear::LOW },
		{ "MEDIUM", PlanternGear::MEDIUM }, { "II", PlanternGear::MEDIUM },
		{ "HIGH", PlanternGear::HIGH }, { "III", PlanternGear::HIGH },
	};
	const std::unordered_map<std::string, TyphoonStrength> kTyphoonStrengthNames = {
		{ "NONE", TyphoonStrength::NONE }, { "TYPHOON", TyphoonStrength::TYPHOON },
		{ "SEVERE", TyphoonStrength::SEVERE }, { "SUPER", TyphoonStrength::SUPER },
	};
	const std::unordered_map<std::string, WindDirection> kWindDirectionNames = {
		{ "NONE", WindDirection::NONE }, { "HOUSE", WindDirection::TOWARD_HOUSE },
		{ "FRONT", WindDirection::TOWARD_FRONT },
	};
	const std::unordered_map<std::string, RoofRunoffPhase> kRoofRunoffPhaseNames = {
		{ "IDLE", RoofRunoffPhase::IDLE },
		{ "WARNING", RoofRunoffPhase::WARNING },
		{ "FLOWING", RoofRunoffPhase::FLOWING },
	};
	const std::unordered_map<std::string, NightRoofChargePhase> kNightRoofChargePhaseNames = {
		{ "CHARGING", NightRoofChargePhase::CHARGING },
		{ "WARNING", NightRoofChargePhase::WARNING },
		{ "DISCHARGING", NightRoofChargePhase::DISCHARGING },
	};
	const std::unordered_map<std::string, PolarNightPhase> kPolarNightPhaseNames = {
		{ "DORMANT", PolarNightPhase::DORMANT },
		{ "BUILDUP", PolarNightPhase::BUILDUP },
		{ "DANGER_HOLD", PolarNightPhase::DANGER_HOLD },
		{ "RECOVERY", PolarNightPhase::RECOVERY },
		{ "WHITEOUT_RAMP", PolarNightPhase::WHITEOUT_RAMP },
		{ "SNOW_BLIND", PolarNightPhase::SNOW_BLIND },
		{ "FADE", PolarNightPhase::FADE },
	};
	const std::unordered_map<std::string, VerticalWindDirection>
		kVerticalWindDirectionNames = {
			{ "NONE", VerticalWindDirection::NONE },
			{ "UP", VerticalWindDirection::UP },
			{ "DOWN", VerticalWindDirection::DOWN },
		};

	const std::unordered_map<std::string, Uint8> kMouseButtonNames = {
		{ "left", SDL_BUTTON_LEFT }, { "right", SDL_BUTTON_RIGHT },
		{ "middle", SDL_BUTTON_MIDDLE },
	};

	// 按键名 → SDL_Keycode。初始覆盖常用集，按需加行（与植物/僵尸名表同惯例）。
	const std::unordered_map<std::string, SDL_Keycode> kKeyNames = {
		{ "a", SDLK_a }, { "b", SDLK_b }, { "c", SDLK_c }, { "d", SDLK_d },
		{ "e", SDLK_e }, { "f", SDLK_f }, { "g", SDLK_g }, { "h", SDLK_h },
		{ "i", SDLK_i }, { "j", SDLK_j }, { "k", SDLK_k }, { "l", SDLK_l },
		{ "m", SDLK_m }, { "n", SDLK_n }, { "o", SDLK_o }, { "p", SDLK_p },
		{ "q", SDLK_q }, { "r", SDLK_r }, { "s", SDLK_s }, { "t", SDLK_t },
		{ "u", SDLK_u }, { "v", SDLK_v }, { "w", SDLK_w }, { "x", SDLK_x },
		{ "y", SDLK_y }, { "z", SDLK_z },
		{ "0", SDLK_0 }, { "1", SDLK_1 }, { "2", SDLK_2 }, { "3", SDLK_3 },
		{ "4", SDLK_4 }, { "5", SDLK_5 }, { "6", SDLK_6 }, { "7", SDLK_7 },
		{ "8", SDLK_8 }, { "9", SDLK_9 },
		{ "space", SDLK_SPACE }, { "enter", SDLK_RETURN }, { "return", SDLK_RETURN },
		{ "escape", SDLK_ESCAPE }, { "esc", SDLK_ESCAPE }, { "tab", SDLK_TAB },
		{ "backspace", SDLK_BACKSPACE }, { "rshift", SDLK_RSHIFT },
		// 方向键：这里的 "left"/"right" 是键盘方向键，与 kMouseButtonNames 的 "left"/"right"
		// 是各自独立的表（key 命令查此表，click 命令查鼠标表），不冲突。
		{ "up", SDLK_UP }, { "down", SDLK_DOWN }, { "left", SDLK_LEFT }, { "right", SDLK_RIGHT },
		{ "f1", SDLK_F1 }, { "f2", SDLK_F2 }, { "f3", SDLK_F3 }, { "f4", SDLK_F4 },
		{ "f5", SDLK_F5 }, { "f6", SDLK_F6 }, { "f7", SDLK_F7 }, { "f8", SDLK_F8 },
		{ "f9", SDLK_F9 }, { "f10", SDLK_F10 }, { "f11", SDLK_F11 }, { "f12", SDLK_F12 },
	};

	std::string PlantTypeName(PlantType t) {
		for (const auto& [k, v] : kPlantNames) if (v == t) return k;
		return "UNKNOWN_PLANT_" + std::to_string(static_cast<int>(t));
	}
	std::string ZombieTypeName(ZombieType t) {
		for (const auto& [k, v] : kZombieNames) if (v == t) return k;
		return "UNKNOWN_ZOMBIE_" + std::to_string(static_cast<int>(t));
	}
	std::string BulletTypeName(BulletType t) {
		for (const auto& [k, v] : kBulletNames) if (v == t) return k;
		return "UNKNOWN_BULLET_" + std::to_string(static_cast<int>(t));
	}
	std::string BoardStateName(BoardState s) {
		for (const auto& [k, v] : kBoardStateNames) if (v == s) return k;
		return "UNKNOWN";
	}
	std::string RainIntensityName(RainIntensity intensity) {
		for (const auto& [k, v] : kRainIntensityNames) if (v == intensity) return k;
		return "UNKNOWN";
	}
	std::string ColdWavePhaseName(ColdWavePhase phase) {
		for (const auto& [k, v] : kColdWavePhaseNames) if (v == phase) return k;
		return "UNKNOWN";
	}
	std::string ColdWaveStrengthName(ColdWaveStrength strength) {
		for (const auto& [k, v] : kColdWaveStrengthNames) if (v == strength) return k;
		return "UNKNOWN";
	}
	std::string FogWeatherIntensityName(FogWeatherIntensity intensity) {
		switch (intensity) {
		case FogWeatherIntensity::DEFAULT: return "DEFAULT";
		case FogWeatherIntensity::SMALL:  return "SMALL";
		case FogWeatherIntensity::NORMAL: return "NORMAL";
		case FogWeatherIntensity::DENSE:  return "DENSE";
		}
		return "UNKNOWN";
	}
	std::string PlanternGearName(PlanternGear gear) {
		switch (gear) {
		case PlanternGear::OFF:    return "OFF";
		case PlanternGear::LOW:    return "LOW";
		case PlanternGear::MEDIUM: return "MEDIUM";
		case PlanternGear::HIGH:   return "HIGH";
		}
		return "UNKNOWN";
	}
	std::string TyphoonStrengthName(TyphoonStrength strength) {
		for (const auto& [k, v] : kTyphoonStrengthNames) if (v == strength) return k;
		return "UNKNOWN";
	}
	std::string WindDirectionName(WindDirection direction) {
		for (const auto& [k, v] : kWindDirectionNames) if (v == direction) return k;
		return "UNKNOWN";
	}
	std::string RoofRunoffPhaseName(RoofRunoffPhase phase) {
		for (const auto& [k, v] : kRoofRunoffPhaseNames) if (v == phase) return k;
		return "UNKNOWN";
	}
	std::string NightRoofChargePhaseName(NightRoofChargePhase phase) {
		for (const auto& [k, v] : kNightRoofChargePhaseNames) if (v == phase) return k;
		return "UNKNOWN";
	}
	std::string PolarNightPhaseName(PolarNightPhase phase) {
		for (const auto& [k, v] : kPolarNightPhaseNames) if (v == phase) return k;
		return "UNKNOWN";
	}
	std::string VerticalWindDirectionName(VerticalWindDirection direction) {
		for (const auto& [k, v] : kVerticalWindDirectionNames) {
			if (v == direction) return k;
		}
		return "UNKNOWN";
	}
	std::string SnowHolePhaseName(SnowHolePhase phase) {
		switch (phase) {
		case SnowHolePhase::NONE: return "NONE";
		case SnowHolePhase::FORMING: return "FORMING";
		case SnowHolePhase::ACTIVE: return "ACTIVE";
		}
		return "UNKNOWN";
	}
	std::string PlayStateName(PlayState s) {
		switch (s) {
		case PlayState::PLAY_NONE:    return "PLAY_NONE";
		case PlayState::PLAY_REPEAT:  return "PLAY_REPEAT";
		case PlayState::PLAY_ONCE:    return "PLAY_ONCE";
		case PlayState::PLAY_ONCE_TO: return "PLAY_ONCE_TO";
		}
		return "UNKNOWN";
	}
	std::string BackgroundName(Background background) {
		switch (background) {
		case Background::GROUND_DAY:       return "GROUND_DAY";
		case Background::GROUND_NIGHT:     return "GROUND_NIGHT";
		case Background::WATER_POOL:       return "WATER_POOL";
		case Background::NIGHT_WATER_POOL: return "NIGHT_WATER_POOL";
		case Background::ROOF:             return "ROOF";
		case Background::NIGHT_ROOF:       return "NIGHT_ROOF";
		case Background::WINTER_GARDEN:    return "WINTER_GARDEN";
		case Background::GLOOMCRYSTAL_MINE: return "GLOOMCRYSTAL_MINE";
		case Background::WATERSIDE_GARDEN: return "WATERSIDE_GARDEN";
		case Background::WEATHER_STATION: return "WEATHER_STATION";
		case Background::HOT_COLD_STORAGE: return "HOT_COLD_STORAGE";
		case Background::POLAR_NIGHT_SNOWFIELD: return "POLAR_NIGHT_SNOWFIELD";
		}
		return "UNKNOWN";
	}
	bool IsBackgroundName(const std::string& name) {
		return name == "GROUND_DAY"
			|| name == "GROUND_NIGHT"
			|| name == "WATER_POOL"
			|| name == "NIGHT_WATER_POOL"
			|| name == "ROOF"
			|| name == "NIGHT_ROOF"
			|| name == "WINTER_GARDEN"
			|| name == "POLAR_NIGHT_SNOWFIELD" || name == "GLOOMCRYSTAL_MINE" || name == "HOT_COLD_STORAGE" || name == "WEATHER_STATION" || name == "WATERSIDE_GARDEN";
	}
	const char* BossSlotName(AdventureProgression::BossSlot slot) {
		switch (slot) {
		case AdventureProgression::BossSlot::NONE:         return "NONE";
		case AdventureProgression::BossSlot::ROOF_MARSHAL: return "ROOF_MARSHAL";
		case AdventureProgression::BossSlot::ENGINEERING_SHIP: return "ENGINEERING_SHIP";
		}
		return "UNKNOWN";
	}
	const char* MowerTypeName(MowerType type) {
		switch (type) {
		case MowerType::LAWN:  return "LAWN";
		case MowerType::WATER: return "WATER";
		case MowerType::ROOF:  return "ROOF";
		}
		return "UNKNOWN";
	}
	const char* MowerHeightName(MowerHeight height) {
		switch (height) {
		case MowerHeight::LAND:     return "LAND";
		case MowerHeight::ENTERING: return "ENTERING";
		case MowerHeight::IN_POOL:  return "IN_POOL";
		case MowerHeight::EXITING:  return "EXITING";
		}
		return "UNKNOWN";
	}

	GameScene* CurrentGameScene() {
		return dynamic_cast<GameScene*>(SceneManager::GetInstance().GetCurrentScene());
	}

    Board* CurrentGameplayBoard() {
        if (auto* gs = CurrentGameScene()) return gs->GetBoard();
        auto* factory = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
        return factory ? factory->GetBoard() : nullptr;
    }

	// 只接受不含路径语义的短名，确保快照始终落在 TestDriver 构造的 snapshots 目录。
	bool IsSafeSnapshotName(const std::string& name) {
		if (name.empty()) return false;
		return std::all_of(name.begin(), name.end(), [](unsigned char c) {
			return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
				|| (c >= '0' && c <= '9') || c == '_' || c == '-';
			});
	}

	// 用 error_code 完成最终落盘校验，避免文件系统异常越过 AutoTest 的 Fail 契约。
	bool IsNonEmptyRegularFile(const std::filesystem::path& path) {
		std::error_code ec;
		if (!std::filesystem::is_regular_file(path, ec) || ec) return false;
		const auto size = std::filesystem::file_size(path, ec);
		return !ec && size > 0;
	}
}

TestDriver& TestDriver::GetInstance() {
	static TestDriver instance;
	return instance;
}

bool TestDriver::LoadScript(const std::string& path) {
	std::ifstream f(path);
	if (!f) {
		LOG_ERROR("AutoTest") << "无法打开脚本: " << path;
		return false;
	}
	nlohmann::json j;
	try {
		f >> j;
	}
	catch (const std::exception& e) {
		LOG_ERROR("AutoTest") << "脚本 JSON 解析失败: " << e.what();
		return false;
	}
	if (!j.contains("commands") || !j["commands"].is_array() || j["commands"].empty()) {
		LOG_ERROR("AutoTest") << "脚本缺少非空 commands 数组";
		return false;
	}
	for (const auto& c : j["commands"]) mCommands.push_back(c);
	mPlayTestMusic = j.value("playMusic", false);
	mMuteAudio = j.value("muteAudio",false) || std::any_of(mCommands.begin(),mCommands.end(),
		[](const auto& command) { return command.value("op",std::string()) == "commander_episode"; });
	mInteractive = j.value("interactive", false);
	mHumanObservation = j.value("humanObservation",false);
	mColdStorageBonusSelection = j.value("coldStorageBonusSelection",mHumanObservation);
	mDefaultColdStorageBonusSelection = mColdStorageBonusSelection;
	mAdventureEntryNotices = j.value("adventureEntryNotices", false);
	mRendererStartupNotice = j.value("rendererStartupNotice", false);
	mWorkshopDifficultyDialog = j.value("workshopDifficultyDialog", false);
	mWorkshopTutorials = j.value("workshopTutorials", false);
	mBackgroundCommander = j.value("backgroundCommander",mHumanObservation);
	mCommanderForecastTrace = j.value("commanderForecastTrace",false);
    mCommanderObservedRisk = j.value("commanderObservedRisk",true);
    mCommanderRawWorldCache = j.value("commanderRawWorldCache",true);
	mCommanderCombatTrace = j.value("commanderCombatTrace",false);
	const int combatLimit=j.value("commanderCombatRecordLimit",50000);
	if(combatLimit<1 || combatLimit>200000) return false;
	mCommanderCombatLimit=static_cast<std::size_t>(combatLimit);
	// 仅保留运行器声明的启动种子，不把 GameRandom::GetSeed 当作实际随机流状态。
	mCommanderDeclaredRunnerSeed=j.value("commanderRunnerSeed",nlohmann::json{});
	if(!mCommanderDeclaredRunnerSeed.is_null() && !mCommanderDeclaredRunnerSeed.is_number_unsigned()
		&& !mCommanderDeclaredRunnerSeed.is_number_integer()) return false;
	const auto capture=j.value("commanderCombatCapture",nlohmann::json::object());
	if(!capture.is_object()) return false;
	mCommanderCaptureMinimumJacks=capture.value("minimumEliteJacks",0);
	mCommanderCaptureMinimumEconomicUnits=capture.value("minimumEconomicUnits",0);
	mCommanderCaptureMinimumCost=capture.value("minimumCost",0);
	mCommanderCaptureMaximum=capture.value("maxCaptures",0);
	if(mCommanderCaptureMinimumJacks<0 || mCommanderCaptureMinimumEconomicUnits<0 || mCommanderCaptureMinimumCost<0
		|| mCommanderCaptureMaximum<0 || mCommanderCaptureMaximum>8
		|| (mCommanderCaptureMaximum>0 && (!mCommanderCombatTrace
			|| (mCommanderCaptureMinimumJacks<1 && mCommanderCaptureMinimumEconomicUnits<1)
			|| (mCommanderCaptureMinimumEconomicUnits>0 && !mCommanderForecastTrace)))) return false;
	mCommanderFuelAwareLamp = j.value("commanderFuelAwareLamp",true);
	mCommanderExperiencedFormations=j.value("commanderExperiencedFormations",true);
	mCommanderPreservePaidQueue = j.value("commanderPreservePaidQueue",false);
	if (mHumanObservation && !mInteractive) return false;
	mBatchSteps = j.value("batchStepsPerFrame", 0);
	if (mBatchSteps < 0 || mBatchSteps > 32 || (mInteractive && mBatchSteps != 0)) return false;
	mMineLayoutRevision = j.value("mineLayoutRevision",MineGrid::CurrentLayoutRevision);

	mOutDir = (std::filesystem::path("./autotest/out") /
		std::filesystem::path(path).stem()).string();
	std::error_code ec;
	std::filesystem::create_directories(mOutDir, ec);
	if (ec) {
		LOG_ERROR("AutoTest") << "无法创建输出目录 " << mOutDir << ": " << ec.message();
		return false;
	}
	mRunLog.open(mOutDir + "/run.log", std::ios::trunc);
	if (!mRunLog.is_open()) {
		LOG_ERROR("AutoTest") << "无法创建 " << mOutDir << "/run.log（权威日志，缺失即盲跑）";
		return false;
	}

	mActive = true;
	// 批量实战会触及普通短脚本未覆盖的路径；未捕获 C++ 异常需落盘，不能只留下系统 abort。
	if (mBatchSteps > 0) std::set_terminate([] {
		auto& driver = TestDriver::GetInstance();
		try {
			if (auto error = std::current_exception()) std::rethrow_exception(error);
			driver.Log("unhandled termination without C++ exception");
		} catch (const std::exception& error) { driver.Log(std::string("unhandled C++ exception: ") + error.what()); }
		catch (...) { driver.Log("unhandled nonstandard C++ exception"); }
#if defined(_WIN32)
		void* frames[32]{};
		const auto count = CaptureStackBackTrace(0, 32, frames, nullptr);
		const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
		for (USHORT i = 0; i < count; ++i)
			driver.mRunLog << "terminate frame RVA: 0x" << std::hex << (reinterpret_cast<std::uintptr_t>(frames[i]) - base) << std::dec << '\n';
		driver.mRunLog.flush();
#endif
		driver.Fail("unhandled exception; see run.log and matching EXE/PDB");
		std::_Exit(1);
	});
	WriteStatus("running");
	Log("script loaded: " + path + " (" + std::to_string(mCommands.size()) + " commands)");
	if (GameAPP::mAutoTestLoadSave)
		Log("level save loading enabled (read-only): ./saves");
	return true;
}

void TestDriver::Log(const std::string& msg) {
	if (mRunLog.is_open()) {
		mRunLog << "[f" << mFrame << "] " << msg << "\n";
		mRunLog.flush();
	}
	LOG_INFO("AutoTest") << msg;   // Release 编译期裁掉，run.log 才是权威记录
}

void TestDriver::WriteStatus(const char* status, const std::string& detail) {
	nlohmann::json value = {
		{ "status", status ? status : "unknown" },
		{ "exitCode", mExitCode },
		{ "frame", mFrame },
		{ "commandIndex", mIndex },
	};
	if (!detail.empty()) value["detail"] = detail;
	if(mCommanderCombatTrace) value["combatTrace"]={{"enabled",true},{"truncated",mCommanderCombatTruncated},
		{"recordingFailed",mCommanderCombatFailed},{"records",mCommanderCombatRecordCount},
		{"path","commander_combat_trace.json"}};
	if (mInteractiveReady) {
		value["humanObservation"] = mHumanObservation;
		value["humanRecordingFailed"] = mHumanRecordingFailed;
		value["session"] = mSession;
		value["liveDir"] = mLiveDir;
		value["lastRequestId"] = mRequestId;
	}
	std::ofstream output(mOutDir + "/status.json", std::ios::trunc);
	if (output) output << value.dump(2);
}

void TestDriver::Fail(const std::string& reason) {
	FlushCommanderCombatTrace();
	const std::string op = (mIndex < mCommands.size())
		? mCommands[mIndex].value("op", "?") : "?";
	Log("FAIL at cmd#" + std::to_string(mIndex) + " (" + op + "): " + reason);
	LOG_ERROR("AutoTest") << "FAIL at cmd#" << mIndex << " (" << op << "): " << reason;
	mExitCode = 1;
	WriteStatus("failed", reason);
	mActive = false;
	GameAPP::GetInstance().SetRunning(false);
}

void TestDriver::Finish() {
	FlushCommanderCombatTrace();
	Log("script finished OK");
	mExitCode = 0;
	WriteStatus("passed");
	mActive = false;
	GameAPP::GetInstance().SetRunning(false);
}

void TestDriver::ResetTestState() {
	ColdStoragePolicy::ResetExperiment();
	DeltaTime::SetTimeScale(1.0f);
	GameAPP::GetInstance().Difficulty = 3;
	GameAPP::mDevNoCooldown = false;
	GameAPP::mDevFreePlant = false;
	GameAPP::mDevSpawnPaused = false;
	GameAPP::GetInstance().mEnableMonteCarloAI = true;
	GameAPP::GetInstance().mAdvancedPauseEnabled = false;
	GameAPP::GetInstance().mHxyModeEnabled = false;
	GameAPP::GetInstance().mOpeningTyphoonProtectionEnabled = true;
	GameAPP::GetInstance().mTyphoonWeatherEnabled = true;
	GameAPP::GetInstance().mCrazyDaveTutorialsSeen.clear();
	GameAPP::GetInstance().mColdStorageHabits.fill(0.0f);
}

void TestDriver::Update() {
	if (!mActive) return;
	if (mInteractiveReady && !mInteractiveBusy) {
		PollInteractive();
		if (!mInteractiveBusy) return;
	}
	++mFrame;
	if (mFrame == 1) {
		// 把实际能力路径写入权威 run.log；Release 构建不会保留普通 Logger 信息，
		// 兼容矩阵仍需能证明每次运行确实走了目标分支。
		GameAPP& app = GameAPP::GetInstance();
		Log(std::string("renderer requested=")
			+ pvz::RendererPreferenceName(GameAPP::mRendererPreference)
			+ " selected=" + pvz::RendererBackendName(app.GetSelectedRenderer())
			+ " noInstance=" + (GameAPP::mDisableInstancePath ? "yes" : "no")
			+ " testVulkanInitFailure=" + (GameAPP::mTestForceVulkanInitFailure ? "yes" : "no"));
		Log(std::string("sdl video driver=")
			+ (SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "unknown"));
		if (!app.GetVulkanStartupError().empty()) {
			Log("vulkan fallback error=" + app.GetVulkanStartupError());
		}
		if (auto* context = app.GetVulkanContext()) {
			Log("vulkan api=" + std::to_string(VK_VERSION_MAJOR(context->ApiVersion())) + "."
				+ std::to_string(VK_VERSION_MINOR(context->ApiVersion()))
				+ " dynamicRendering=" + context->DynamicRenderingPathName()
				+ " synchronization=" + context->SynchronizationPathName());
		}
		else if (auto* renderer = app.GetOpenGLRenderer()) {
			Log("opengl vendor=" + renderer->Vendor() + " renderer=" + renderer->RendererName()
				+ " version=" + renderer->Version() + " glsl=" + renderer->ShadingLanguageVersion()
				+ " framebuffer=" + std::to_string(renderer->DrawableWidth()) + "x"
				+ std::to_string(renderer->DrawableHeight())
				+ " vsync=" + (renderer->IsVsyncEnabled() ? "on" : "off")
				+ " batchPath=" + renderer->BatchPathName());
#if defined(_WIN32)
			Log(std::string("opengl vulkanLoaderLoaded=")
				+ (GetModuleHandleW(L"vulkan-1.dll") ? "yes" : "no"));
#endif
		}
	}
	mBreakFrame = false;
	int guard = 0;
	while (mActive && !mBreakFrame && mIndex < mCommands.size()) {
		if (!ExecuteCurrent()) break;          // 等待中，下帧重试
		Log("done cmd#" + std::to_string(mIndex) + " (" +
			mCommands[mIndex].value("op", "?") + ")");
		++mIndex;
		mWaitAccum = 0.0f;
		mFramesLeft = -1;
		mTimeoutAccum = 0.0f;
		mInputPhase = -1;
		mCaptureTicket = 0;
		if (++guard > 64) break;               // 单帧推进上限，防脚本自旋
	}
	if (mActive && mIndex >= mCommands.size()) {
		if (mInteractiveReady) CompleteInteractive();
		else if (mInteractive) BeginInteractive();
		else Finish();
	}
}

/** 使用正式序列化导出测试局面；只读棋盘，不取消规划或改变资金。 */
bool TestDriver::SaveLevelSnapshot(const std::string& name) {
	if (!IsSafeSnapshotName(name)) {
		Fail("save_level_snapshot: name 只允许 ASCII 字母、数字、_、-，且不能为空");
		return false;
	}
	GameScene* gs = CurrentGameScene();
	if (!gs || !gs->GetBoard() || !gs->GetCardSlotManager()) {
		Fail("save_level_snapshot: GameScene、Board 或 CardSlotManager 无效");
		return false;
	}
	const std::string path = (std::filesystem::path(mOutDir) / "snapshots"
		/ (name + ".json")).string();
	auto& saver = GameAPP::GetInstance().mGameInfoSaver;
	if (!saver.SaveAutoTestLevelSnapshot(
		gs->GetBoard(), gs->GetCardSlotManager(), path)) {
		Fail("save_level_snapshot: 正式序列化或写盘失败");
		return false;
	}
	if (!IsNonEmptyRegularFile(Utf8::ToPath(path))) {
		Fail("save_level_snapshot: 快照不存在或为空");
		return false;
	}
	Log("snapshot saved: " + path);
	return true;
}

bool TestDriver::ExecuteCurrent() {
	const auto& cmd = mCommands[mIndex];
	const std::string op = cmd.value("op", "");
	if (mInteractiveReady && op != "screenshot") return ExecuteInteractive(cmd);

	// 图纸属于玩家，模拟重启时只读写测试输出目录，保持正式 PlayerInfo 的读写禁令。
	if (op == "workshop_layout_history") {
		auto& library = GameAPP::GetInstance().mWorkshopLayouts;
		const auto path = FileManager::CombinePath(mOutDir, "layout-history.json");
		const auto action = cmd.value("action", "save");
		if (action == "clear") library = nlohmann::json::array();
		else if (action == "save") {
			if (!FileManager::SaveJsonFile(path, {{"workshopLayouts", library}})) Fail("方案库隔离保存失败");
		} else if (action == "load") {
			nlohmann::json document;
			if (!FileManager::LoadJsonFile(path, document)) Fail("方案库隔离读取失败");
			else library = Workshop::ReadLayoutLibrary(document);
		} else Fail("未知方案库操作");
		return true;
	}

	// 仅对玩家教程字段做隔离往返，正式 PlayerInfo 的读写禁令保持不变。
	if (op == "workshop_tutorial_history") {
		auto& history = GameAPP::GetInstance().mWorkshopTutorialsSeen;
		const auto path = FileManager::CombinePath(mOutDir, "tutorial-history.json");
		const auto action = cmd.value("action", "save");
		if (action == "clear") history.clear();
		else if (action == "save") {
			if (!FileManager::SaveJsonFile(path, {{"workshopTutorialsSeen", history}})) Fail("教程记录隔离保存失败");
		} else if (action == "load") {
			nlohmann::json document;
			if (!FileManager::LoadJsonFile(path, document)) Fail("教程记录隔离读取失败");
			else history = Workshop::ReadTutorialHistory(document);
		} else Fail("未知教程记录操作");
		return true;
	}

	// 工坊夹具只使用本脚本的隔离文件，随后走玩家的正式恢复入口；不修改真人基地。
	if (op == "workshop_snapshot") {
		auto* scene = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
		const std::string name = cmd.value("name", "");
		if (!scene || !IsSafeSnapshotName(name)) { Fail("workshop_snapshot: 场景或快照名无效"); return false; }
		const auto path = FileManager::CombinePath(mOutDir, name + ".json");
		if (cmd.value("action", "save") == "save") {
			const auto document = scene->GetBoard()->SaveWorkshopDocument();
			if (!document.is_object() || !FileManager::SaveJsonFile(path, document)) Fail("workshop_snapshot: 保存失败");
		} else {
			const auto isolatedPath = FileManager::CombinePath(mOutDir, "workshop.json");
			bool saved = false;
			if (cmd.contains("rawContent")) {
				// 只损坏本脚本隔离档，以真实读取/确认入口覆盖空档、截断及非法 JSON 的恢复。
				saved = FileManager::SaveFile(isolatedPath, cmd.at("rawContent").get<std::string>());
			} else {
				nlohmann::json document;
				if (!FileManager::LoadJsonFile(path, document)) { Fail("workshop_snapshot: 读取失败"); return false; }
				if (cmd.contains("patch")) document = document.patch(cmd.at("patch"));
				saved = FileManager::SaveJsonFile(isolatedPath, document);
			}
			if (!saved) { Fail("workshop_snapshot: 写入隔离夹具失败"); return false; }
			if (scene->ReloadBase() != cmd.value("expectedSuccess", true)) Fail("workshop_snapshot: 恢复结果不符");
		}
		return true;
	}

	if (op == "workshop" || op == "try_workshop_purchase") {
		auto* scene = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
		if (!scene) { Fail("workshop: 当前不在工坊场景"); return false; }
		const auto action = cmd.at("action").get<std::string>();
		const bool optional = op == "try_workshop_purchase";
		if (optional && action != "build" && action != "plant" && action != "upgrade_machine" && action != "fill_power"
			&& action != "wire_power" && action != "route" && action != "filter") {
			Fail("try_workshop_purchase 仅允许正常购买和配套接线配置"); return false;
		}
		const bool success = scene->Act(action, cmd.value("index", -1), cmd.value("type", ""), cmd.value("value", 0));
		if (optional && !success) {
			Log(std::format("跳过当前无法执行的工坊操作 {} [{}]", action, cmd.value("index", -1)));
			return true;
		}
		if (success != cmd.value("expectedSuccess", true)) { Fail("workshop: 操作结果不符"); return false; }
		return true;
	}

	// 等待型命令的超时看门狗（墙钟语义，不受 timescale 影响）
	mTimeoutAccum += DeltaTime::GetUnscaledDeltaTime();
	const float timeout = cmd.value("timeout", 15.0f);
	if (mTimeoutAccum > timeout) {
		Fail("timeout (" + std::to_string(timeout) + "s)");
		return false;
	}

    if (op == "probe_rejected_level_load") {
        auto* scene = CurrentGameScene();
        std::string error;
        if (!scene || !GameAPP::GetInstance().mGameInfoSaver.ProbeRejectedLevelLoad(
            scene->GetBoard(), scene->GetCardSlotManager(), cmd.value("path", ""), cmd.at("value"), error)) {
            Fail("probe_rejected_level_load: " + error);
        }
        return true;
    }
	if (op == "probe_framework") {
		std::string error;
		if (!RunFrameworkProbe(cmd, error)) Fail(error);
		return true;
	}
	if (op == "probe_animation_filters") {
		std::string error;
		if (!RunAnimationFilterProbe(error)) Fail(error);
		return true;
	}
	if (op == "inject_vulkan_frame_failure") {
		auto* renderer = GameAPP::GetInstance().GetVulkanRenderer();
		const auto stage = cmd.value("stage", "");
		using Point = pvz::VulkanRenderer::FrameFailurePoint;
		const Point point = stage == "begin" ? Point::Begin : stage == "end" ? Point::End
			: stage == "submit" ? Point::Submit : Point::None;
		if (!renderer || point == Point::None) {
			Fail("inject_vulkan_frame_failure requires Vulkan and begin/end/submit stage");
			return true;
		}
		renderer->FailNextFrameForTesting(point);
		mBreakFrame = true;
		return true;
	}
	if (op == "commander_experiment") {
		if (!ColdStoragePolicy::SetExperiment(cmd.value("weights", nlohmann::json()),
			cmd.value("allZombies", false), cmd.contains("preferences") ? &cmd.at("preferences") : nullptr,
			cmd.contains("productionCalibration") ? &cmd.at("productionCalibration") : nullptr,
			cmd.contains("stateModel") ? &cmd.at("stateModel") : nullptr,cmd.value("netEconomy",false),cmd.value("anticipateBuilding",false),cmd.value("searchVersion",1),cmd.value("opponentWeight",0.0f),cmd.value("anticipateEconomy",false))) {
			Fail("commander_experiment: invalid weights"); return false;
		}
		if (cmd.contains("seed")) GameRandom::SetSeed(cmd.at("seed").get<unsigned>());
		return true;
	}
	if (op == "compare_commander_search") {
		// 一次主线程采样供所有分支重用；计算期间不推进游戏，也不提交任何采购。
		auto* scene = CurrentGameScene(); auto* board = scene ? scene->GetBoard() : nullptr;
		const std::string name = cmd.value("name", "search_comparison");
		if (!board || !IsSafeSnapshotName(name)) { Fail("compare_commander_search: invalid board/name"); return false; }
		nlohmann::json before;
		if (!BuildStateJson(op,before)) return false;
		ColdStorageSearch::Probe probe;
		board->PlanColdStorageAttack(false,&probe);
		if (!probe.captured) { Fail("compare_commander_search: no learned snapshot"); return false; }
		probe.seed += cmd.value("seedOffset",0u); // 同局面的采样敏感性诊断，不消耗正式战斗随机流。
		nlohmann::json report = {{"seed",probe.seed},{"weights",probe.weights},
			{"budget",probe.snapshot.budget},{"capitalRiskAllowance",probe.snapshot.capitalRiskAllowance},
			{"options",probe.snapshot.options.size()},{"branches",nlohmann::json::array()}};
		report["observedResponse"]=ObservedResponseJson(probe.snapshot.observedResponse);
		report["groundFallback"]={{"probeBudget",probe.snapshot.fallbackProbeBudget},{"allIn",probe.snapshot.fallbackAllIn},
			{"troopActivity",board->HasColdStorageTroopActivity()}};
		// 暴露本次数值快照的反制时序与生产边界，用于重载真实局面后定位预测误差。
		report["playerResources"]={{"sun",probe.snapshot.playerSun},{"ice",probe.snapshot.playerIce},
			{"incomingIce",probe.snapshot.incomingIce},{"incomingIceAt",probe.snapshot.incomingIceAt}};
		report["counterSources"]=nlohmann::json::array();
		float cannonAimRight=0;
		for(const auto& counter:probe.snapshot.counters) if(!counter.consumesPlant && !counter.blast.committed)
			cannonAimRight=std::max(cannonAimRight,counter.blast.x);
		report["cannonAimRight"]=cannonAimRight;
		std::vector<int> reportedCounterSources;
		for(const auto& counter:probe.snapshot.counters) if(std::find(reportedCounterSources.begin(),reportedCounterSources.end(),counter.source)==reportedCounterSources.end()) {
			reportedCounterSources.push_back(counter.source);
			report["counterSources"].push_back({{"source",counter.source},{"ready",counter.blast.ready},{"recharge",counter.recharge},
				{"windup",counter.windup},{"sunCost",counter.sunCost},{"iceCost",counter.iceCost},{"committed",counter.blast.committed},{"clearsCell",counter.clearsCell},
				{"plantID",counter.plantID},{"consumesPlant",counter.consumesPlant},{"flightSeconds",counter.flightSeconds}});
		}
		report["rowStrikes"]=nlohmann::json::array();
		report["futureRowStrikeCells"]=std::count_if(probe.snapshot.construction.begin(),probe.snapshot.construction.end(),
			[](const auto& c){return c.strike.damage>0;});
		report["futurePlanternCells"]=std::count_if(probe.snapshot.construction.begin(),probe.snapshot.construction.end(),
			[](const auto& c){return c.plant.plantern;});
		for(const auto& strike:probe.snapshot.rowStrikes) report["rowStrikes"].push_back({{"source",strike.plantID},
			{"ready",strike.ready},{"recharge",strike.recharge},{"damage",strike.damage},{"splashDamage",strike.splashDamage}});
		report["economicUnits"]=nlohmann::json::array();
		for(const auto& unit:probe.snapshot.current) if(unit.body.economic) report["economicUnits"].push_back({{"id",unit.id},
			{"row",unit.body.row},{"health",unit.body.health},{"spawnAt",unit.body.spawnAt},{"productionStopHealth",unit.productionStopHealth},
			{"remaining",unit.productionRemaining},{"yield",unit.nextYield}});
		const bool compareWorkers=cmd.value("workerComparison",false);
		const int repeats=compareWorkers ? std::clamp(cmd.value("repeats",5),1,10) : 1;
		const std::vector<double> budgets=compareWorkers ? std::vector<double>{600}
			: cmd.value("budgetsMs",std::vector<double>{300,600,900,1800,0});
		if(std::any_of(budgets.begin(),budgets.end(),[](double value){return !std::isfinite(value) || value<0;})) {
			Fail("compare_commander_search: invalid budget"); return false;
		}
		const std::vector<bool> riskModes=compareWorkers ? std::vector<bool>{false} : std::vector<bool>{false,true};
		// 相同快照/种子/截止比较计算量，交替运行顺序；不混入资本放宽或新旧胜率比较。
		for (int repeat=0;repeat<repeats;++repeat) for (const double milliseconds : budgets)
		for (const bool relaxRisk : riskModes) for (int order=0;order<(compareWorkers ? 2 : 1);++order) {
			const int workers=compareWorkers ? (repeat%2 ? 2-order : 1+order) : 1;
			const auto seed=probe.seed+static_cast<unsigned>(repeat)*31;
			auto state = probe.snapshot;
			if(!cmd.value("cobRebuild",true)) std::erase_if(state.construction,[](const auto& card){return card.cob.damage>0;});
			state.experiencedFormations=cmd.value("experiencedFormations",probe.snapshot.experiencedFormations);
			if (relaxRisk) state.capitalRiskAllowance = (std::numeric_limits<float>::max)();
			const auto begin = std::chrono::steady_clock::now();
			const auto duration = std::chrono::microseconds(static_cast<long long>(milliseconds*1000));
			state.timeLimitedSearch = milliseconds>0;
			std::unique_ptr<ColdStorageSearch::PlanEvaluator> evaluator;
			if (workers==2) evaluator=std::make_unique<ColdStorageSearch::PlanEvaluator>();
			state.searchDeadline = begin+duration/6;
			auto queue = ColdStorageSearch::ReplanCommitted(state,probe.weights,seed ^ 0x91A7u);
			state.searchDeadline = begin+duration;
			const auto result = ColdStorageSearch::Search(state,probe.weights,seed,evaluator.get());
			const int parallelPlans=evaluator ? evaluator->Submitted() : 0;
			evaluator.reset(); // 与正式后台一样先回收辅助线程，再记录完整任务耗时。
			const double elapsed = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
			nlohmann::json actions = nlohmann::json::array();
			for (const auto& action : result.actions) {
				const auto& option = state.options[action.option];
				actions.push_back({{"type",option.type},{"row",option.row},{"cost",option.cost},{"delay",action.delay}});
			}
			report["branches"].push_back({{"budgetMs",milliseconds},{"relaxCumulativeRisk",relaxRisk},
				{"workers",workers},{"repeat",repeat},{"seed",seed},{"parallelPlans",parallelPlans},
				{"elapsedMs",elapsed},{"timeLimited",result.timeLimited},{"evaluated",result.evaluated},
				{"capitalRejected",result.capitalRejected},{"largestPlan",result.largestPlan},
				{"routeEvaluated",result.routeEvaluated},{"combinationEvaluated",result.combinationEvaluated},
				{"assaultEvaluated",result.assaultEvaluated},{"proposalEvaluated",result.proposalEvaluated},
				{"experiencedEvaluated",result.experiencedEvaluated},{"experiencedSelected",result.experiencedSelected},
				{"experiencedAshEvaluated",result.experiencedAshEvaluated},{"experiencedAshSelected",result.experiencedAshSelected},
				{"reinforcementEvaluated",result.reinforcementEvaluated},
				{"spreadCohortEvaluated",result.spreadCohortEvaluated},
				{"precisionTargetID",result.precisionTargetID},
				{"precisionAdditionalTargetIDs",result.precisionAdditionalTargetIDs},
				{"forecastPrecisionTargetID",result.forecastPrecisionTargetID},
				{"forecastPrecisionAdditionalTargetIDs",result.forecastPrecisionAdditionalTargetIDs},
				{"forecastPrecisionIce",result.forecastPrecisionIce},
				{"forecastPrecisionAimStartSeconds",result.forecastPrecisionAimStartSeconds},
				{"score",result.score},{"features",result.features},{"baselineFeatures",result.baselineFeatures},
				{"opponentAssets",result.opponentAssets},{"baselineOpponentAssets",result.baselineOpponentAssets},
				{"expanded",result.expandedForecast},{"precisionEvaluated",result.precisionEvaluated},
				{"assaultTiming",AssaultTimingJson(result.assaultDiagnostics)},
				{"observedDecision",ObservedDecisionJson(result.observedDecision)},{"trialDecision",TrialDecisionJson(result.trialDiagnostics)},
				{"widestComposition",result.widestComposition},
				{"queueEvaluated",queue.evaluated},{"actions",actions}});
		}
        report["pressureGuards"]=nlohmann::json::array();
        for(const auto& u:probe.snapshot.current) if(u.pressureGuard)
            report["pressureGuards"].push_back({{"id",u.id},{"row",u.body.row},{"spawnAt",u.body.spawnAt},
                {"shield",u.helmHealth},{"windowUsed",u.pressureWindow.Used(0)},{"health",u.body.health}});
        report["ferryCurrent"]=nlohmann::json::array();
        const auto watersideProfile=[](const ColdStorageSearch::Unit& u) {
            return nlohmann::json{{"id",u.id},{"row",u.body.row},{"spawnAt",u.body.spawnAt},
                {"diver",u.diver.present},{"inWater",u.diver.inWater},{"breathing",u.diver.breathing},{"airRemaining",u.diver.airRemaining},
                {"smashRemaining",u.diver.smashRemaining},{"smashDamage",u.diver.damage},
                {"salvage",u.salvage.present},{"hook",u.salvage.hasHook},{"salvageTarget",u.salvage.targetID},
                {"salvageWindup",u.salvage.windup},{"salvageCooldown",u.salvage.cooldown},
                {"sludge",u.sludge.present},{"sludgeTarget",u.sludge.targetID},{"sludgeWindup",u.sludge.windup},{"sludgeReload",u.sludge.reload},
                {"parasol",u.parasol},{"parasolHealth",u.parasolHealth},{"helm",u.helmHealth},{"health",u.body.health}};
        };
        report["watersideCurrent"]=nlohmann::json::array();
        for(const auto& u:probe.snapshot.current) if(u.diver.present || u.salvage.present || u.sludge.present || u.parasol)
            report["watersideCurrent"].push_back(watersideProfile(u));
        report["sludgeRays"]=probe.snapshot.sludgeRays.size();
        report["watersidePlants"]=nlohmann::json::array();
        for(const auto& p:probe.snapshot.plants) report["watersidePlants"].push_back({{"id",p.id},{"row",p.row},{"column",p.column},
            {"foundation",p.foundationKind},{"salvageable",p.salvageable},{"sludgeUntil",p.sludgeUntil},
            {"magnetRemaining",p.magnetRemaining},{"magnetRecharge",p.magnetRecharge},
            {"diverResisted",p.diverResisted},{"parasolInterceptable",p.parasolInterceptable}});
        for(const auto& u:probe.snapshot.current) if(u.ferry.present)
            report["ferryCurrent"].push_back({{"id",u.id},{"row",u.body.row},{"spawnAt",u.body.spawnAt},
                {"enabled",u.ferry.enabled},{"winding",u.ferry.winding},{"remaining",u.ferry.remaining},
                {"stopHealth",u.ferry.stopBodyHealth},{"health",u.body.health}});
		// 按实际生成器取完整配方作只读诊断，不将人工重写的近似时序冒充经验候选。
		auto candidateRequests=cmd.value("candidatePlans",nlohmann::json::array());
		if(cmd.contains("experiencedPlansWith")) {
			const std::string filter=cmd.at("experiencedPlansWith");
			const auto& state=probe.snapshot;
			// 此处枚举全容量配方并用完整时域评分，不代表限时搜索每轮都评估了全部配方。
			report["experiencedPlanScope"]={{"actionLimit",state.capacity},{"budget",state.budget},{"searchVersion",2}};
			int index=0;
			for(const auto& plan:ColdStorageSearch::BuildExperiencedFormations(state,state.capacity,state.budget)) {
				nlohmann::json actions=nlohmann::json::array();bool matches=false;
				for(const auto& a:plan) {
					const auto& o=state.options[a.option];
					const std::string type=GameDataManager::GetInstance().ZombieTypeToEnumName(static_cast<ZombieType>(o.type));
					matches|=type==filter;actions.push_back({{"type",type},{"row",o.row},{"delay",a.delay}});
				}
				if(matches) candidateRequests.push_back({{"name","experienced_"+std::to_string(index)},
					{"searchVersion",2},{"actions",std::move(actions)}});
				++index;
			}
		}
		// 显式购物车仅作同局面反事实，不加入正式搜索或改变真实采购。
		if(cmd.contains("candidatePlans") || cmd.contains("experiencedPlansWith")) {
			report["candidatePlans"]=nlohmann::json::array();
			report["legalOptions"]=nlohmann::json::array();
			report["cobConstructionOptions"]=nlohmann::json::array();
			for(const auto& card:probe.snapshot.construction) if(card.cob.damage>0 || card.plant.cobBaseEligible)
				report["cobConstructionOptions"].push_back({{"type",card.plant.actualType},{"row",card.plant.row},{"column",card.plant.column},
					{"source",card.source},{"sunCost",card.sunCost},{"iceCost",card.iceCost},{"ready",card.ready},{"recharge",card.recharge},
					{"firstReady",card.cob.firstReady},{"footprintColumns",card.plant.footprintColumns},{"requiresBase",card.requiredBaseKind}});

			for(const auto& option:probe.snapshot.options) if(option.device<0)
				report["legalOptions"].push_back({{"type",GameDataManager::GetInstance().ZombieTypeToEnumName(static_cast<ZombieType>(option.type))},
					{"row",option.row},{"cost",option.cost},{"birthCenterX",option.unit.body.x},{"waterside",watersideProfile(option.unit)},
					{"birthObjectX",option.unit.body.x+option.unit.body.blastAnchorOffset},
					{"birthHealth",option.unit.body.health},{"boundsWidth",option.unit.body.boundsWidth},
					{"birthBodyHealth",option.unit.body.health-option.unit.helmHealth-option.unit.shieldHealth-(option.unit.balloon.present ? option.unit.balloon.health : 0)},
					{"birthHelmHealth",option.unit.helmHealth},{"birthShieldHealth",option.unit.shieldHealth},
					{"birthBiteDps",option.unit.biteDps},{"birthBalloonHealth",option.unit.balloon.present ? option.unit.balloon.health : 0},{"birthSlowFactor",option.unit.body.slowFactor},
					{"birthCanChill",option.unit.body.canBeChilled},{"birthCanParalyze",option.unit.paralysisAllowed},
					{"birthLadder",option.unit.ladder.present},{"birthLadderPlacementSeconds",option.unit.ladder.placementSeconds},
					{"birthCanClimb",option.unit.ladderClimb.eligible},
					{"birthHeadThreshold",option.unit.temporalStopHealth},
                    {"birthPressureGuard",option.unit.pressureGuard},{"birthFerry",option.unit.ferry.present},{"birthFerryRemaining",option.unit.ferry.remaining},
                    {"birthFerryStopHealth",option.unit.ferry.stopBodyHealth}});
			for(const auto& request:candidateRequests) {
					auto state=probe.snapshot; state.traceEconomy=request.value("trace",false);
				state.traceCombat=request.value("combatTrace",false);
                state.visibleCounterResponse=request.value("visibleCounterResponse",true);
                state.diagnosticJackTargetMode=request.value("diagnosticJackTargetMode",0);
                state.diagnosticVisibleCounterWitness=request.value("diagnosticVisibleCounterWitness",false);
                if(state.diagnosticJackTargetMode<0 || state.diagnosticJackTargetMode>2) {
                    Fail("compare_commander_search: invalid diagnostic jack mode"); return false;
                }
				// 只读因果对照仅移除升级响应；不写正式策略，也不改变真实玩家或对局。
				if(!request.value("cobRebuild",true)) std::erase_if(state.construction,[](const auto& card){return card.cob.damage>0;});
				// 编队诊断默认明确采用完整时域；可显式选小队阶段，报告中保留阶段避免混比。
				state.searchVersion=request.value("searchVersion",2);
				if(state.searchVersion!=1 && state.searchVersion!=2) {
					Fail("compare_commander_search: invalid candidate searchVersion"); return false;
				}
				std::vector<ColdStorageSearch::Action> plan;
				int cost=0; std::string unavailable;
				for(const auto& member:request.at("actions")) {
					const std::string type=member.at("type"); const int row=member.at("row");
					const auto found=std::find_if(state.options.begin(),state.options.end(),[&](const auto& option) {
						return option.row==row && option.device<0
							&& GameDataManager::GetInstance().ZombieTypeToEnumName(static_cast<ZombieType>(option.type))==type;
					});
					const int count=member.value("count",1); const float delay=member.value("delay",0.0f);
					if(count<1 || count>ColdStorageDeploymentRules::MaximumCapacity || !std::isfinite(delay) || delay<0 || delay>60) {
						Fail("compare_commander_search: illegal candidate member"); return false;
					}
					if(found==state.options.end()) { unavailable=type; break; }
					for(int n=0;n<count;++n) plan.push_back({static_cast<int>(found-state.options.begin()),delay});
					cost+=found->cost*count;
				}
				if(!unavailable.empty() || cost>state.budget || plan.size()>static_cast<size_t>(state.capacity)) {
					report["candidatePlans"].push_back({{"name",request.value("name","")},{"legal",false},
						{"unavailableType",unavailable},{"cost",cost},{"members",plan.size()}});
					continue;
				}
				const auto result=ColdStorageSearch::EvaluateCandidate(state,probe.weights,plan);
				nlohmann::json item={{"name",request.value("name","")},{"actions",request.at("actions")},{"legal",true},{"expanded",result.expandedForecast},{"score",result.score},
					{"observedDecision",ObservedDecisionJson(result.observedDecision)},{"trialDecision",TrialDecisionJson(result.trialDiagnostics)},
					{"searchVersion",result.expandedForecast ? 2 : state.searchVersion},{"cobRebuild",request.value("cobRebuild",true)},
					{"defenseVictorySeconds",result.construction.defenseVictorySeconds},
                    {"visibleCounterResponseEnabled",state.visibleCounterResponse},{"visibleCounterResponseSelected",result.construction.visibleCounterResponse},
                    {"diagnosticJackTargetMode",state.diagnosticJackTargetMode},{"diagnosticVisibleCounterWitness",state.diagnosticVisibleCounterWitness},
                    {"effectiveWeights",result.effectiveWeights},{"opponentWeight",state.opponentWeight},
					{"features",result.features},{"baselineFeatures",result.baselineFeatures},
					{"opponentAssets",result.opponentAssets},{"baselineOpponentAssets",result.baselineOpponentAssets},
					{"engineerBlocks",result.construction.engineerBlocks},{"clockRevivals",result.construction.clockRevivals},
					{"dancerSummons",result.construction.dancerSummons},
					{"ladderPlaced",result.construction.ladderPlaced},{"ladderClimbs",result.construction.ladderClimbs},
					{"ladderRemoved",result.construction.ladderRemoved},{"siegeAccessProgress",result.construction.siegeAccessProgress},
                    {"jackExplosions",result.construction.jackExplosions},{"jackThrows",result.construction.jackThrows},
                    {"jackBoxHits",result.construction.jackBoxHits},{"magneticExtractions",result.construction.magneticExtractions},
                    {"healerCasts",result.construction.healerCasts},{"healerRecipients",result.construction.healerRecipients},
                    {"healerAmount",result.construction.healerAmount},
					{"cobUpgrades",result.construction.cobUpgrades},{"constructedCobShots",result.construction.constructedCobShots},
					{"cobTransferredAssets",result.construction.cobTransferredAssets},
					{"catapultShots",result.construction.catapultShots},{"catapultHits",result.construction.catapultHits},
					{"catapultBlocks",result.construction.catapultBlocks},
					{"ferryTransfers",result.construction.ferryTransfers},{"ferryPassengers",result.construction.ferryPassengers},
                    {"diverSmashes",result.construction.diverSmashes},{"salvages",result.construction.salvages},
                    {"sludgeShots",result.construction.sludgeShots},{"sludgeHits",result.construction.sludgeHits},
                    {"sludgeRepaired",result.construction.sludgeRepaired},{"parasolBlocks",result.construction.parasolBlocks},
                    {"parasolAbsorbed",result.construction.parasolAbsorbed},
                    {"clockRewinds",result.construction.clockRewinds},{"interferences",result.construction.interferences},
					{"protectionProgress",result.construction.workerProtectionProgress},
					{"paidCounterCasts",result.construction.paidCounterCasts},{"rawProduction",result.rawProduction},
					{"counterHoldSeconds",result.counterHoldSeconds},
					{"playerEconomy",{{"planted",result.construction.planted},{"exchanges",result.construction.exchanges},
						{"orders",result.construction.orders},{"sunSpent",result.construction.sunSpent},{"iceSpent",result.construction.iceSpent},
						{"exchangeSun",result.construction.exchangeSun},{"exchangeIce",result.construction.exchangeIce},
						{"orderSun",result.construction.orderSun},{"orderIce",result.construction.orderIce},{"pendingIce",result.construction.pendingIce},
						{"counterSpaceReserved",result.construction.counterSpaceReserved},{"counterShovels",result.construction.counterShovels},
						{"counterShovelAssets",result.construction.counterShovelAssets},{"paidDefensesRetained",result.construction.paidDefensesRetained}}},
					{"capitalRejected",ColdStorageSearch::ShouldConserveCapital(result,state.budget,state.recoveryReserve,state.capitalRiskAllowance)}};
				if(state.traceCombat) item["combatTrace"]=CommanderCombatForecast(result.construction);
				item["workerTrace"]=nlohmann::json::array();
				for(const auto& point:result.construction.workerTrace)
					item["workerTrace"].push_back({{"id",point.id},{"row",point.row},{"time",point.at},{"x",point.x},{"health",point.health},{"income",point.income}});
				item["counterTrace"]=nlohmann::json::array();
				for(const auto& point:result.construction.counterTrace)
					item["counterTrace"].push_back({{"time",point.at},{"x",point.x},{"damage",point.damage},
						{"row",point.row},{"column",point.column},{"clearsCell",point.clearsCell}});
				if(request.value("compareConstructionResponse",false)) {
					ColdStorageSearch::ConstructionStats response;
					const auto features=ColdStorageSearch::Evaluate(state,plan,&response);
					item["constructionResponse"]={{"features",features},{"opponentAssets",response.opponentAssets},
						{"planted",response.planted},{"cobUpgrades",response.cobUpgrades},{"constructedCobShots",response.constructedCobShots},
						{"transferredAssets",response.cobTransferredAssets},{"sunSpent",response.sunSpent},{"iceSpent",response.iceSpent}};
				}
				if(request.value("compareReservedFreeCounter",false)) {
					// 只读完整响应诊断：不替正式搜索选择世界，也不修改玩家或AI的资金。
					ColdStorageSearch::ConstructionStats response;
					const auto features=ColdStorageSearch::Evaluate(state,plan,&response,0,0,0,true,false,-1,true,false,true);
					item["reservedFreeCounter"]={{"features",features},{"opponentAssets",response.opponentAssets},
						{"planted",response.planted},{"exchanges",response.exchanges},{"orders",response.orders},
						{"paidCounterCasts",response.paidCounterCasts},{"sunSpent",response.sunSpent},{"iceSpent",response.iceSpent},
						{"exchangeSun",response.exchangeSun},{"exchangeIce",response.exchangeIce},{"orderSun",response.orderSun},
						{"orderIce",response.orderIce},{"pendingIce",response.pendingIce}};
				}
                if(request.contains("responseMatrix")) {
                    // 仅显式诊断逐个完整世界。原始特征不冒充生产校准后的正式评分。
                    if(request.at("responseMatrix").size()>64) { Fail("compare_commander_search: too many responses"); return false; }
                    item["responseMatrix"]=nlohmann::json::array();
                    for(const auto& setting:request.at("responseMatrix")) {
                        ColdStorageSearch::ConstructionStats response;
                        auto responseState=state;
                        if(setting.value("preserveFutureInterference",false)) responseState.interferenceAvailable=false;
                        const auto features=ColdStorageSearch::Evaluate(responseState,plan,&response,
                            setting.value("counterHold",0.0f),setting.value("storedHold",0.0f),setting.value("strikeHold",0.0f),
                            setting.value("reserve",false),setting.value("clearFog",false),setting.value("lampGear",-1),
                            setting.value("manualHold",false),setting.value("shovel",false),setting.value("paidHold",false),
                            setting.value("interferenceFirst",false));
                        nlohmann::json world={{"settings",setting},{"rawFeatures",features},{"opponentAssets",response.opponentAssets},
                            {"jackThrows",response.jackThrows},{"jackBoxHits",response.jackBoxHits},{"paidCounterCasts",response.paidCounterCasts},
                            {"clockRewinds",response.clockRewinds},{"clockRevivals",response.clockRevivals},{"interferences",response.interferences},
                            {"planted",response.planted},{"cobUpgrades",response.cobUpgrades},{"counterShovels",response.counterShovels},
                            {"sunSpent",response.sunSpent},{"iceSpent",response.iceSpent},{"productionAfterWindow",response.productionAfterWindow},
                            {"counterSpaceReserved",response.counterSpaceReserved},{"paidDefensesRetained",response.paidDefensesRetained}};
                        if(state.traceCombat) world["combatTrace"]=CommanderCombatForecast(response);
                        item["responseMatrix"].push_back(std::move(world));
                    }
                }
				report["candidatePlans"].push_back(std::move(item));
			}
		}
		nlohmann::json after;
		if (!BuildStateJson(op,after)) return false;
		// 音乐解码和已启动规划器均可按墙钟完成；这里只读就绪标志，不领取或提交结果。
		// 对局冻结期间的自然完成不是数值探针改动，钱包/实体/队列仍须逐项相等。
		report["backgroundComputingBefore"]=before["coldStorage"].value("planningComputing",false);
		report["backgroundComputingAfter"]=after["coldStorage"].value("planningComputing",false);
		before.erase("adaptiveMusic"); after.erase("adaptiveMusic");
		before["coldStorage"].erase("planningComputing"); after["coldStorage"].erase("planningComputing");
		if (before != after) {
			std::ofstream changes(std::filesystem::path(mOutDir)/(name+"_state_diff.json"));
			changes << nlohmann::json::diff(before,after).dump(2);
			Fail("compare_commander_search: mutated board state"); return false;
		}
		report["boardUnchanged"] = true;
		std::ofstream output(std::filesystem::path(mOutDir)/(name+".json"));
		output << report.dump(2); output.flush();
		if (!output) { Fail("compare_commander_search: write failed"); return false; }
		return true;
	}
	if (op == "commander_forecast_options") {
		mCommanderFuelAwareLamp = cmd.value("fuelAwareLamp",mCommanderFuelAwareLamp);
		mCommanderPreservePaidQueue = cmd.value("preservePaidQueue",mCommanderPreservePaidQueue);
		return true;
	}
	if (op == "commander_roster") {
		auto* scene = CurrentGameScene(); auto* board = scene ? scene->GetBoard() : nullptr;
		if (!board || !board->IsColdStorage()) { Fail("commander_roster requires cold storage"); return false; }
		std::vector<ZombieType> pool;
		const auto available = ColdStoragePolicy::AllUnits() ? GameDataManager::GetInstance().GetAllZombieTypes() : board->GetSpawnZombieList();
		for (auto type : available) {
			if (!cmd.value("workers", true) && type == ZombieType::ZOMBIE_ICE_WORKER) continue;
			// 水路专用、召唤附属和未完成视觉样机不属于独立陆地训练动作。
			if (type == ZombieType::ZOMBIE_POOL_NORMAL || type == ZombieType::ZOMBIE_POOL_CONE
				|| type == ZombieType::ZOMBIE_POOL_BUCKET || type == ZombieType::ZOMBIE_DOLPHIN_RIDER
				|| type == ZombieType::ZOMBIE_ELITE_DOLPHIN_RIDER || type == ZombieType::ZOMBIE_IMP
				|| type == ZombieType::ZOMBIE_BACKUP_DANCER || type == ZombieType::ZOMBIE_ROOF_MARSHAL) continue;
			pool.push_back(type);
		}
		std::sort(pool.begin(), pool.end());
		// 受限卡池在注册表过滤之后取交集，不能借训练白名单引入水路或附属单位。
		if (cmd.contains("units")) {
			const auto& names = cmd.at("units");
			if (!names.is_array() || names.empty()) { Fail("commander_roster: empty or invalid units"); return false; }
			std::vector<ZombieType> selected;
			for (const auto& name : names) {
				if (!name.is_string()) { Fail("commander_roster: invalid unit name"); return false; }
				const auto it = std::find_if(pool.begin(),pool.end(),[&](auto type) {
					return GameDataManager::GetInstance().ZombieTypeToEnumName(type) == name.get<std::string>();
				});
				if (it == pool.end()) { Fail("commander_roster: unsupported unit"); return false; }
				selected.push_back(*it);
			}
			std::sort(selected.begin(),selected.end()); selected.erase(std::unique(selected.begin(),selected.end()),selected.end());
			pool = std::move(selected);
		}
		board->SetZombieSpawnList(pool);
		Log("training roster: " + std::to_string(pool.size()) + " registered land units");
		return true;
	}
	if (op == "commander_episode") return ExecuteCommanderEpisode(cmd);
	if (op == "wait_seconds") {
		// 失守界面冻结游戏时间，这个等待再也无法达标。
		if (auto* scene = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
			scene && scene->GetBoard() && scene->GetBoard()->GetWorkshop().State() == Workshop::Phase::Dead) {
			Fail("工坊基地已失守，不能继续等待游戏时间"); return false;
		}
		mWaitAccum += DeltaTime::GetDeltaTime();
		return mWaitAccum >= cmd.value("value", 0.0f);
	}
	// 工坊可以提前失守。只读正式波次字段，避免等待已不可能到达的胜利状态以及逐帧序列化全厂。
	if (op == "wait_workshop_wave") {
		auto* scene = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
		if (!scene || !scene->GetBoard()) { Fail("wait_workshop_wave 需要工坊基地"); return false; }
		const auto& world = scene->GetBoard()->GetWorkshop();
		if (world.State() == Workshop::Phase::Dead) {
			if (cmd.value("allowDefeat", false)) return true;
			Fail(std::format("工坊第{}波失守，剩余生命为零", world.CompletedWaves() + 1));
			return false;
		}
		return world.CompletedWaves() >= cmd.at("wave").get<int>();
	}
	if (op == "wait_value") {
		// 只等待正式状态到达断言边沿，不推进动画、不直接触发能力。
		if (!cmd.contains("equals")) { Fail("wait_value: 缺少 equals。区间检查请使用 assert_state"); return false; }
		nlohmann::json state;
		if (!BuildStateJson("wait_value",state)) return false;
		std::string path = "/" + cmd.value("path","");
		std::replace(path.begin(),path.end(),'.','/');
		const nlohmann::json::json_pointer pointer(path);
		return state.contains(pointer) && state.at(pointer) == cmd.at("equals");
	}
	if (op == "wait_frames") {
		if (mFramesLeft < 0) mFramesLeft = cmd.value("value", 0);
		if (mFramesLeft == 0) return true;   // value=0 或已数完：立即完成
		--mFramesLeft;
		return mFramesLeft == 0;
	}
	if (op == "goto_level") {
		ResetCommanderCombatScope();
		if (!cmd.contains("level")) { Fail("goto_level 缺 level 字段"); return false; }
		const int mineRevision = cmd.value("mineLayoutRevision",mMineLayoutRevision);
		if (mineRevision < 0 || mineRevision > MineGrid::CurrentLayoutRevision) { Fail("mineLayoutRevision 超出支持范围"); return false; }
		if (cmd.value("resetTestState", false)) ResetTestState();
		mColdStorageBonusSelection = cmd.value("coldStorageBonusSelection",mDefaultColdStorageBonusSelection);
		auto& sm = SceneManager::GetInstance();
		const std::string backgroundName = cmd.value("background", "");
		if (!backgroundName.empty() && !IsBackgroundName(backgroundName)) {
			Fail("goto_level.background 必须为合法背景枚举名");
			return false;
		}
		sm.SetGlobalData("AutoTestBackground", backgroundName);
		sm.SetGlobalData("EnterLevel", std::to_string(cmd["level"].get<int>()));
		if (!sm.SwitchTo("GameScene")) { Fail("SwitchTo(GameScene) 失败"); return false; }
		if (auto* gs = CurrentGameScene(); gs && gs->GetBoard() && gs->GetBoard()->IsMineBackground()
			&& mineRevision != gs->GetBoard()->mMineGrid.layoutRevision) {
			auto* board = gs->GetBoard();
			board->mMineGrid.Initialize(board->mMineGrid.layoutGroup,mineRevision);
			board->mMinePlannedWave = -1;
			board->PrepareMineWave();
		}
		return true;
	}
	if (op == "goto_zombie_almanac") {
		if (!SceneManager::GetInstance().SwitchTo("ZombieAlmanacScene")) {
			Fail("SwitchTo(ZombieAlmanacScene) 失败");
			return false;
		}
		return true;
	}
	if (op == "set_timescale") {
		DeltaTime::SetTimeScale(cmd.value("value", 1.0f));
		return true;
	}
	if (op == "set_difficulty") {
		const int difficulty = cmd.value("value", 3);
		if (difficulty < 1 || difficulty > 4) {
			Fail("set_difficulty: value 必须在 1～4");
			return false;
		}
		GameAPP::GetInstance().Difficulty = difficulty;
		return true;
	}
	if (op == "set_monte_carlo_ai") {
		GameAPP::GetInstance().mEnableMonteCarloAI =
			cmd.value("value", true);
		return true;
	}
	if (op == "set_advanced_pause") {
		GameAPP::GetInstance().mAdvancedPauseEnabled =
			cmd.value("value", false);
		return true;
	}
	if (op == "set_opening_typhoon_protection") {
		GameAPP::GetInstance().mOpeningTyphoonProtectionEnabled =
			cmd.value("value", true);
		return true;
	}
	if (op == "set_typhoon_weather_enabled") {
		GameAPP::GetInstance().mTyphoonWeatherEnabled = cmd.value("value", true);
		return true;
	}

	if (op == "set_last_selected_cards") {
		auto& rememberedCards = GameAPP::GetInstance().mLastSelectedCards;
		rememberedCards.clear();
		const auto& cards = cmd.value("cards", nlohmann::json::array());
		for (const auto& value : cards) {
			if (!value.is_string()) {
				Fail("set_last_selected_cards: cards 只能包含字符串");
				return false;
			}
			rememberedCards.push_back(value.get<std::string>());
		}
		return true;
	}
	if (op == "set_owned_cards") {
		// 只替换隔离内存卡池；允许空列表和重复条目，以验证图鉴的空页及未来多页容量。
		if (!cmd.contains("cards") || !cmd["cards"].is_array()) {
			Fail("set_owned_cards: cards 必须为数组");
			return false;
		}
		std::vector<PlantType> cards;
		for (const auto& value : cmd["cards"]) {
			const auto it = kPlantNames.find(value.is_string() ? value.get<std::string>() : "");
			if (it == kPlantNames.end() || !GameDataManager::GetInstance().HasPlant(it->second)) {
				Fail("set_owned_cards: cards 包含未知或未注册植物");
				return false;
			}
			cards.push_back(it->second);
		}
		auto& app = GameAPP::GetInstance();
		auto progress = app.GetAdventureProgress();
		progress.cards = std::move(cards);
		app.RestoreAdventureProgress(std::move(progress));
		return true;
	}
	if (op == "set_all_owned_cards") {
		// 只在 AutoTest 内存中按正式冒险奖励顺序布置完整卡池，不读写真实 PlayerInfo。
		auto& app = GameAPP::GetInstance();
		auto progress = app.GetAdventureProgress();
		auto& ownedCards = progress.cards;
		ownedCards.clear();
		ownedCards.push_back(PlantType::PLANT_PEASHOOTER);
		auto& gameData = GameDataManager::GetInstance();
		for (PlantType reward : AdventureProgression::PLANT_REWARD_BY_LEVEL) {
			if (reward == AdventureProgression::NO_PLANT_REWARD
				|| !gameData.HasPlant(reward)
				|| std::find(ownedCards.begin(), ownedCards.end(), reward)
					!= ownedCards.end()) {
				continue;
			}
			ownedCards.push_back(reward);
		}
		// 可截取正式奖励前缀，验证早期卡池的单页边界而不伪造植物。
		const int maxCards = cmd.value("maxCards", static_cast<int>(ownedCards.size()));
		if (maxCards < 1) { Fail("set_all_owned_cards: maxCards 必须为正数"); return false; }
		if (maxCards < static_cast<int>(ownedCards.size())) ownedCards.resize(maxCards);
		app.RestoreAdventureProgress(std::move(progress));
		return true;
	}
	if (op == "reset_test_state") {
		ResetTestState();
		return true;
	}
	if (op == "set_vsync") {
		if (!GameAPP::GetInstance().ApplyVsync(cmd.value("value", false))) {
			Fail("set_vsync: 后端拒绝 VSync 切换");
			return false;
		}
		return true;
	}
	if (op == "set_fullscreen") {
		if (!GameAPP::GetInstance().SetFullscreen(cmd.value("value", false))) {
			Fail("set_fullscreen: SDL/后端切换失败");
			return false;
		}
		return true;
	}
	if (op == "use_skill_card" || op == "start_precision_strike") {
		GameScene* gs = CurrentGameScene();
		Board* board = gs ? gs->GetBoard() : nullptr;
		if (!board) { Fail("skill command: missing board"); return false; }
		bool success = false;
		if (op == "use_skill_card") {
			auto* manager = gs->GetCardSlotManager();
			const int slot = cmd.value("slot", 0);
			if (manager && slot >= 0 && slot < static_cast<int>(manager->GetCards().size()))
				success = manager->TryUseSkillCard(manager->GetCards()[slot]);
		} else {
			const auto resolveTarget=[&](const nlohmann::json& member) {
				Plant* target = member.value("layer", std::string("NORMAL")) == "TOP"
					? board->GetTopPlantAt(member.value("row",0),member.value("col",0))
					: board->GetNormalPlantAt(member.value("row",0),member.value("col",0));
				return member.value("plantID",target ? target->mPlantID : -1);
			};
			if(cmd.contains("targets")) {
				if(!cmd["targets"].is_array()) { Fail("precision targets must be an array"); return false; }
				std::vector<int> identities;
				for(const auto& member:cmd["targets"]) identities.push_back(resolveTarget(member));
				success=board->TryStartColdStoragePrecisionStrike(identities);
			} else success=board->TryStartColdStoragePrecisionStrike(resolveTarget(cmd));
		}
		if (success != cmd.value("expectedSuccess",true)) { Fail("skill result mismatch: " + op); return false; }
		return true;
	}
	if (op == "temporal_interference" || op == "set_cold_storage" || op == "buy_ice" || op == "queue_ice_zombie" || op == "plan_ice_attack" || op == "await_ice_attack" || op == "player_plant") {
		GameScene* gs = CurrentGameScene();
		Board* board = gs ? gs->GetBoard() : nullptr;
		if (!board || !board->IsColdStorage()) { Fail("cold storage command: unsupported board"); return false; }
		if (op == "set_cold_storage") {
			auto state = board->SaveColdStorage();
			state.update(cmd.value("state", nlohmann::json::object()));
			board->LoadColdStorage(state);
			return true;
		}
		if (op == "plan_ice_attack") { board->PlanColdStorageAttack(cmd.value("background",false)); return true; }
		if (op == "await_ice_attack") { board->PollColdStoragePlan(); return !board->mColdStorage.planning; }
		if (op == "player_plant") {
			const std::string result = gs->GetCardSlotManager()->TryPlantFromSlot(cmd.value("slot",0),cmd.value("row",0),cmd.value("col",0));
			if (result != cmd.value("expectedResult", std::string())) { Fail("player_plant: " + result); return false; }
			return true;
		}
		bool success = false;
		if (op == "temporal_interference") success = board->TryActivateTemporalInterference();
		else if (op == "buy_ice") success = board->BuyColdStorageIce(cmd.value("large",false));
		else {
			auto type = kZombieNames.find(cmd.value("type", ""));
			if (type == kZombieNames.end()) { Fail("queue_ice_zombie: invalid type"); return false; }
			success = board->QueueColdStorageZombie(type->second,cmd.value("row",0),cmd.value("delay",2.0f));
		}
		if (success != cmd.value("expectedSuccess",true)) { Fail("cold storage result mismatch"); return false; }
		return true;
	}
	if (op == "set_spawn_paused") {
		// 只暂停 Board 的自然出波；spawn_zombie / summon_next_wave 等显式测试命令不受影响。
		GameAPP::mDevSpawnPaused = cmd.value("value", true);
		return true;
	}
	if (op == "set_mine_fog") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard() || !gs->GetBoard()->SupportsMineFog()) { Fail("set_mine_fog: unsupported board"); return false; }
		Board* board = gs->GetBoard();
		board->mMineFogElapsed = std::clamp(cmd.value("elapsed",5.0f),-1.0f,Board::kMineFogDuration);
		board->mMineFogNextWave = cmd.value("nextWave",10);
		return true;
	}
	if (op == "choose_cards") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->IsChooseCardReady()) return false;   // 等开场动画铺完卡
		ChooseCardUI* ui = gs->GetChooseCardUI();
		for (const auto& nameJson : cmd.value("cards", nlohmann::json::array())) {
			const std::string name = nameJson.get<std::string>();
			auto it = kPlantNames.find(name);
			if (it == kPlantNames.end()) { Fail("未知植物类型: " + name); return false; }
			Card* card = ui->FindCardByType(it->second);
			if (!card) {                       // 玩家未拥有该卡：AutoTest 直接补一张
				ui->AddCard(it->second);
				card = ui->FindCardByType(it->second);
			}
			if (!card) { Fail("选卡失败（AddCard 后仍找不到）: " + name); return false; }
			// 批量评测选卡显式声明模仿目标，不依赖尚未绘制的恢复按钮命中区域。
			if (it->second == PlantType::PLANT_IMITATER && cmd.contains("imitaterTarget")) {
				const auto target = kPlantNames.find(cmd.at("imitaterTarget").get<std::string>());
				if (target == kPlantNames.end() || !card->SetImitaterTarget(target->second)) {
					Fail("choose_cards: invalid imitater target"); return false;
				}
			}
			if (!ui->IsCardSelected(card) && !ui->ToggleCardSelection(card)) {
				Fail("选卡失败（超出选卡上限？）: " + name);
				return false;
			}
		}
		gs->ChooseCardComplete();
		return true;
	}
	if (op == "wait_state") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) return false;
		auto it = kBoardStateNames.find(cmd.value("state", ""));
		if (it == kBoardStateNames.end()) { Fail("未知 BoardState: " + cmd.value("state", "")); return false; }
		return gs->GetBoard()->GetState() == it->second;
	}
	if (op == "complete_mine_dig") {
		GameScene* gs = CurrentGameScene();
		Board* board = gs ? gs->GetBoard() : nullptr;
		if (!board || !board->IsMineBackground()) { Fail("complete_mine_dig: no mine board"); return false; }
		const int row = cmd.value("row", -1), col = cmd.value("col", -1);
		// 候选墙对照夹具：沿正式提交入口开一块可挖墙，不推进八秒而扰动同一战斗快照。
		const bool result = board->mMineGrid.CanExcavate(row, col)
			&& board->CompleteMineExcavation(MineGrid::Index(row, col), false);
		if (result != cmd.value("expectedSuccess", true)) { Fail("complete_mine_dig: unexpected result"); return false; }
		return true;
	}
	if (op == "mine_dig" || op == "mine_cancel") {
		GameScene* gs = CurrentGameScene();
		Board* board = gs ? gs->GetBoard() : nullptr;
		if (!board) { Fail("No board"); return false; }
		const bool result = op == "mine_cancel" ? board->CancelMineExcavation()
			: board->BeginMineExcavation(cmd.value("row", -1), cmd.value("col", -1));
		if (result != cmd.value("expectedSuccess", true)) { Fail("Unexpected mine excavation result"); return false; }
		return true;
	}
	if (op == "set_auto_collect") {
		// 仅修改测试进程偏好，验证手动领取的恢复不依赖自动收集补救。
		GameAPP::GetInstance().mAutoCollected = cmd.value("value", true);
		return true;
	}
	if (op == "izombie_cards" || op == "izombie_deploy" || op == "izombie_cooldown") {
		GameScene* scene=CurrentGameScene();
		Board* board=scene ? scene->GetBoard() : nullptr;
		if (!board || !board->IsIZombie()) { Fail(op+": not an IZombie board"); return false; }
		if (op=="izombie_cards") {
			std::vector<ZombieType> types;
			if (cmd.value("all",false)) for(const auto& card:IZombie::Cards()) types.push_back(card.type);
			else for(const auto& key:cmd.at("cards")) {
				const auto it=kZombieNames.find(key.get<std::string>());
				if(it==kZombieNames.end()) { Fail("izombie_cards: unknown type"); return false; }
				types.push_back(it->second);
			}
			board->SetIZombieCardsForTesting(types);
			if (scene->GetIZombieCardBar()) scene->GetIZombieCardBar()->Refresh();
		} else if(op=="izombie_cooldown") {
			board->SetIZombieCooldownForTesting(cmd.value("slot",0),cmd.value("seconds",0.0f));
		} else {
			const auto reason=board->TryDeployIZombie(cmd.value("slot",0),cmd.value("row",0),cmd.value("col",4));
			if(reason.empty()!=cmd.value("expectedSuccess",true)) { Fail("izombie_deploy: "+reason); return false; }
		}
		return true;
	}
	if (op == "set_sun") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("set_sun: 不在 GameScene 或 Board 为空"); return false; }
		gs->GetBoard()->SetSunForTesting(cmd.value("value", 0));
		return true;
	}
    if (op == "set_waterside_water") {
        GameScene* gs = CurrentGameScene();
        if (!gs || !gs->GetBoard()) { Fail("set_waterside_water: missing Board"); return false; }
        const bool ok = gs->GetBoard()->SetWatersideWaterForTesting(cmd.value("value", 0.0f));
        if (ok != cmd.value("expectedSuccess", true)) { Fail("set_waterside_water: unexpected eligibility"); return false; }
        return true;
    }
	if (op == "set_weather") {
		Board* board = CurrentGameplayBoard();
		if (!board) { Fail("set_weather: 当前场景没有天气棋盘"); return false; }
		auto it = kRainIntensityNames.find(cmd.value("intensity", ""));
		if (it == kRainIntensityNames.end()) {
			Fail("set_weather: intensity 必须是 CLEAR/LIGHT/MEDIUM/HEAVY/TORRENT");
			return false;
		}
		board->SetRainForTesting(it->second, cmd.value("duration", 30.0f),
			cmd.value("canIntensify", false));
		if ((board->GetRainIntensity() == it->second) != cmd.value("expectedSuccess", true)) {
			Fail("set_weather: 当前关卡不支持天气，天气未生效");
			return false;
		}
		return true;
	}
	if (op == "set_cold_wave") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_cold_wave: 不在 GameScene 或 Board 为空");
			return false;
		}
		auto phaseIt = kColdWavePhaseNames.find(cmd.value("phase", ""));
		auto strengthIt = kColdWaveStrengthNames.find(cmd.value("strength", "STRONG"));
		if (phaseIt == kColdWavePhaseNames.end()
			|| strengthIt == kColdWaveStrengthNames.end()
			|| !gs->GetBoard()->SetWinterTemperatureForTesting(
				cmd.value("temperature", 6.0f), phaseIt->second,
				cmd.value("remaining", 30.0f), strengthIt->second,
				cmd.value("targetTemperature", -12.0f),
				cmd.value("coolingDuration", 20.0f),
				cmd.value("holdDuration", 57.5f),
				cmd.value("thawDuration", 32.0f),
				cmd.value("frostVariant", 0))) {
			Fail("set_cold_wave: 仅冬日花园可用，phase/strength 或寒潮计划参数无效");
			return false;
		}
		return true;
	}
	if (op == "disrupt_cold_wave_forecast") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("disrupt_cold_wave_forecast: 不在 GameScene 或 Board 为空");
			return false;
		}
		const bool disrupted = gs->GetBoard()->DisruptColdWaveForecast();
		if (disrupted != cmd.value("expected", true)) {
			Fail("disrupt_cold_wave_forecast: 正式干扰结果与 expected 不符");
			return false;
		}
		return true;
	}
	if (op == "station_control") {
		auto* scene=CurrentGameScene(); Board* board=scene ? scene->GetBoard() : nullptr;
		if (!board) return false;
		const bool accepted=board->TryChangeStationControl(cmd.value("device",0),cmd.value("value",0),cmd.value("player",true));
		if(accepted!=cmd.value("expected",true)) { Fail("station_control: unexpected transaction result"); return false; }
		return true;
	}
	if (op == "set_fog_weather") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_fog_weather: 不在 GameScene 或 Board 为空");
			return false;
		}
		auto it = kFogWeatherIntensityNames.find(cmd.value("intensity", ""));
		if (it == kFogWeatherIntensityNames.end()
			|| !gs->GetBoard()->SetFogWeatherForTesting(
				it->second, cmd.value("duration", 30.0f))) {
			Fail("set_fog_weather: intensity 必须是 DEFAULT/SMALL/NORMAL/DENSE，且当前必须是迷雾关卡");
			return false;
		}
		return true;
	}
	if (op == "set_fog_forecast") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_fog_forecast: 不在 GameScene 或 Board 为空");
			return false;
		}
		auto forecastIt = kFogWeatherIntensityNames.find(cmd.value("forecast", ""));
		auto actualIt = kFogWeatherIntensityNames.find(cmd.value("actual", ""));
		if (forecastIt == kFogWeatherIntensityNames.end()
			|| actualIt == kFogWeatherIntensityNames.end()
			|| !gs->GetBoard()->SetFogWeatherForecastForTesting(
				forecastIt->second, actualIt->second, cmd.value("revealIn", 1.0f))) {
			Fail("set_fog_forecast: forecast/actual 必须是 DEFAULT/SMALL/NORMAL/DENSE，且当前必须是已初始化的迷雾关卡");
			return false;
		}
		return true;
	}
	if (op == "set_fog_dispersal") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()
			|| !gs->GetBoard()->SetFogDispersalForTesting(cmd.value("value", -1.0f))) {
			Fail("set_fog_dispersal: value 必须是有限数值，且当前必须是已初始化的迷雾关卡");
			return false;
		}
		return true;
	}
	if (op == "set_typhoon") {
		Board* board = CurrentGameplayBoard();
		if (!board) { Fail("set_typhoon: 当前场景没有天气棋盘"); return false; }
		auto strengthIt = kTyphoonStrengthNames.find(cmd.value("strength", ""));
		auto directionIt = kWindDirectionNames.find(cmd.value("direction", "NONE"));
		if (strengthIt == kTyphoonStrengthNames.end() || directionIt == kWindDirectionNames.end()) {
			Fail("set_typhoon: strength 必须是 NONE/TYPHOON/SEVERE/SUPER，direction 必须是 NONE/HOUSE/FRONT");
			return false;
		}
		const bool changed = board->SetTyphoonForTesting(strengthIt->second, directionIt->second,
			cmd.value("gustIn", 30.0f), cmd.value("directionIn", 30.0f),
			cmd.value("gustsRemaining", 1), cmd.value("decayIn", 30.0f));
		const bool expectedSuccess = cmd.value("expectedSuccess", true);
		if (changed != expectedSuccess) {
			Fail("set_typhoon: 实际结果与 expectedSuccess 不符；只有支持台风的大雨允许启用，且必须提供 HOUSE/FRONT 风向");
			return false;
		}
		return true;
	}
	if (op == "reroll_typhoon_direction") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("reroll_typhoon_direction: 不在 GameScene 或 Board 为空"); return false; }
		if (!gs->GetBoard()->RerollWindDirectionForTesting(cmd.value("directionRoll", 0))) {
			Fail("reroll_typhoon_direction: 当前必须有台风，directionRoll 必须为 1..2");
			return false;
		}
		return true;
	}
	if (op == "trigger_typhoon_gust") {
		Board* board = CurrentGameplayBoard();
		if (!board) { Fail("trigger_typhoon_gust: 当前场景没有天气棋盘"); return false; }
		if (!board->TriggerTyphoonGustForTesting(cmd.value("plantMoveIn", 0.0f))) {
			Fail("trigger_typhoon_gust: 当前不是带台风的大雨");
			return false;
		}
		return true;
	}
	if (op == "set_roof_runoff") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_roof_runoff: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		int rowMask = 0;
		if (cmd.contains("rows") && cmd["rows"].is_array()) {
			for (const auto& rowJson : cmd["rows"]) {
				if (!rowJson.is_number_integer()) {
					Fail("set_roof_runoff: rows 必须是合法行号数组");
					return false;
				}
				const int row = rowJson.get<int>();
				if (row < 0 || row >= board->mRows) {
					Fail("set_roof_runoff: rows 包含越界行号");
					return false;
				}
				rowMask |= 1 << row;
			}
		}
		else if (cmd.contains("row")) {
			// 兼容现有单行脚本；新脚本应传 rows，使测试表达与正式多行状态一致。
			const int row = cmd.value("row", -1);
			if (row >= 0 && row < board->mRows) rowMask = 1 << row;
		}
		auto phaseIt = kRoofRunoffPhaseNames.find(cmd.value("phase", "IDLE"));
		if (phaseIt == kRoofRunoffPhaseNames.end()
			|| !board->SetRoofRunoffForTesting(
				cmd.value("charge", 0.0f), phaseIt->second,
				rowMask, cmd.value("remaining", 0.0f),
				cmd.value("retainedCharge", 45.0f))) {
			Fail("set_roof_runoff: 仅昼夜屋顶可用；phase 必须为 IDLE/WARNING/FLOWING，活动阶段须提供非空合法 rows");
			return false;
		}
		return true;
	}
	if (op == "set_night_roof_charge") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_night_roof_charge: 不在 GameScene 或 Board 为空");
			return false;
		}
		auto phaseIt = kNightRoofChargePhaseNames.find(
			cmd.value("phase", "CHARGING"));
		if (phaseIt == kNightRoofChargePhaseNames.end()
			|| !gs->GetBoard()->SetNightRoofChargeForTesting(
				cmd.value("charge", 0.0f), phaseIt->second,
				cmd.value("row", -1), cmd.value("remaining", 0.0f),
				cmd.value("overcharge", 0.0f))) {
			Fail("set_night_roof_charge: 仅黑夜屋顶可用；phase 必须为 CHARGING/WARNING/DISCHARGING，活动阶段须提供合法 row");
			return false;
		}
		return true;
	}
	if (op == "set_polar_environment") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_polar_environment: 不在 GameScene 或 Board 为空");
			return false;
		}
		auto phaseIt = kPolarNightPhaseNames.find(
			cmd.value("phase", "DANGER_HOLD"));
		auto directionIt = kVerticalWindDirectionNames.find(
			cmd.value("direction", "NONE"));
		if (phaseIt == kPolarNightPhaseNames.end()
			|| directionIt == kVerticalWindDirectionNames.end()
			|| !gs->GetBoard()->SetPolarNightEnvironmentForTesting(
				cmd.value("temperature", -14.0f),
				cmd.value("humidity", 58.0f),
				cmd.value("wind", 8.0f), directionIt->second, phaseIt->second,
				cmd.value("remaining", -1.0f))) {
			Fail("set_polar_environment: 仅极夜雪原可用；phase 或 direction 无效");
			return false;
		}
		return true;
	}
	if (op == "show_test_message_box") {
		const std::string title = cmd.value("title", "");
		const std::string message = cmd.value("message", "");
		GameMessageBox::Builder builder(Vector(SCENE_WIDTH / 2.0f, SCENE_HEIGHT / 2.0f));
		builder.Scale(cmd.value("scale", 1.0f));
		if (!title.empty()) builder.Title(title);
		if (!message.empty()) builder.Message(message);
		builder.Button("确定", Vector::zero(), Vector(100.0f, 41.6f), 14.0f, []() {});
		builder.Show();
		return true;
	}
	if (op == "activate_ice_storage_nut" || op == "set_nut_auto" || op == "hit_nut_with_crush" || op == "kill_plant_by_zombie") {
		GameScene* gs = CurrentGameScene();
		auto* plant = gs && gs->GetBoard() ? gs->GetBoard()->GetNormalPlantAt(cmd.value("row", -1), cmd.value("col", -1)) : nullptr;
		if (!plant) { Fail("nut ability: missing plant"); return false; }
		if (op == "kill_plant_by_zombie") { plant->KillByZombie(); return true; }
		auto* nut = dynamic_cast<IceStorageNut*>(plant);
		if (!nut) { Fail("nut ability: wrong plant type"); return false; }
		if (op == "set_nut_auto") nut->SetAutomatic(cmd.value("value", true));
		else if (op == "hit_nut_with_crush") nut->ResolveGargantuarSmash();
		else if (nut->TryActivate() != cmd.value("expectedSuccess", true)) {
			Fail("nut activation result mismatch"); return false;
		}
		return true;
	}
	if (op == "activate_cold_pineapple" || op == "set_pineapple_auto") {
		GameScene* gs = CurrentGameScene();
		auto* plant = gs && gs->GetBoard() ? dynamic_cast<ColdPineapple*>(
			gs->GetBoard()->GetNormalPlantAt(cmd.value("row", -1), cmd.value("col", -1))) : nullptr;
		if (!plant) { Fail("cold pineapple: missing plant"); return false; }
		if (op == "set_pineapple_auto") plant->SetAutomatic(cmd.value("value", true));
		else if (plant->TryActivate() != cmd.value("expectedSuccess", true)) {
			Fail("cold pineapple activation result mismatch"); return false;
		}
		return true;
	}
	if (op == "activate_dawn_lotus") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("activate_dawn_lotus: 不在 GameScene 或 Board 为空");
			return false;
		}
		// 直接走 Board 的正式格子点击入口，避免测试脚本硬编码极夜地图像素坐标。
		if (!gs->GetBoard()->ActivateDawnLotusAt(
			cmd.value("row", -1), cmd.value("col", -1))) {
			Fail("activate_dawn_lotus: 指定格没有已充满且当前可释放的曙光莲");
			return false;
		}
		return true;
	}
	if (op == "seal_snow_hole") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()
			|| !gs->GetBoard()->SealSnowHole(cmd.value("row", -1))) {
			Fail("seal_snow_hole: 指定行没有形成中或活动雪穴");
			return false;
		}
		return true;
	}
	if (op == "set_snow_hole") {
		GameScene* gs = CurrentGameScene();
		const std::string phaseName = cmd.value("phase", "ACTIVE");
		SnowHolePhase phase = SnowHolePhase::NONE;
		if (phaseName == "FORMING") phase = SnowHolePhase::FORMING;
		else if (phaseName == "ACTIVE") phase = SnowHolePhase::ACTIVE;
		else if (phaseName != "NONE") {
			Fail("set_snow_hole: phase 必须是 NONE/FORMING/ACTIVE");
			return false;
		}
		if (!gs || !gs->GetBoard()
			|| !gs->GetBoard()->SetSnowHoleForTesting(
				cmd.value("row", -1), cmd.value("col", -1), phase,
				cmd.value("remaining", 0.0f))) {
			Fail("set_snow_hole: 仅极夜雪原可用，row/col 必须落在合法雪穴范围");
			return false;
		}
		return true;
	}
	if (op == "roll_typhoon") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("roll_typhoon: 不在 GameScene 或 Board 为空"); return false; }
		auto directionIt = kWindDirectionNames.find(cmd.value("direction", ""));
		if (directionIt == kWindDirectionNames.end()
			|| !gs->GetBoard()->RollTyphoonForTesting(cmd.value("chanceRoll", 0),
				cmd.value("strengthRoll", 0), directionIt->second)) {
			Fail("roll_typhoon: 只允许大雨，chanceRoll 必须为 1..100，strengthRoll 必须落在当前权重总和内，direction 必须为 HOUSE/FRONT");
			return false;
		}
		return true;
	}
	if (op == "set_weather_forecast") {
		Board* board = CurrentGameplayBoard();
		if (!board) { Fail("set_weather_forecast: 当前场景没有天气棋盘"); return false; }
		auto forecastIt = kRainIntensityNames.find(cmd.value("forecast", ""));
		auto actualIt = kRainIntensityNames.find(cmd.value("actual", ""));
		if (forecastIt == kRainIntensityNames.end() || actualIt == kRainIntensityNames.end()) {
			Fail("set_weather_forecast: forecast/actual 必须是 CLEAR/LIGHT/MEDIUM/HEAVY");
			return false;
		}
		if (!board->SetWeatherForecastForTesting(forecastIt->second, actualIt->second,
			cmd.value("revealIn", 1.0f))) {
			Fail("set_weather_forecast: 当前关卡不支持天气，或天气尚未初始化");
			return false;
		}
		if (cmd.contains("typhoonStrength")) {
			auto typhoonIt = kTyphoonStrengthNames.find(cmd.value("typhoonStrength", ""));
			if (typhoonIt == kTyphoonStrengthNames.end()
				|| !board->SetPendingHeavyTyphoonForTesting(
					typhoonIt->second, cmd.value("promptVariant", -1))) {
				Fail("set_weather_forecast: typhoonStrength 仅允许在公开预报或真实下一天气涉及大雨时使用 NONE/TYPHOON/SEVERE/SUPER，promptVariant 必须为 0..2");
				return false;
			}
		}
		return true;
	}
	if (op == "show_image_prompt") {
		GameScene* gs = CurrentGameScene();
		if (!gs) { Fail("show_image_prompt: 不在 GameScene"); return false; }
		const std::string image = cmd.value("image", "");
		if (image == "HUGE_WAVE") {
			gs->ShowPrompt(ResourceKeys::Textures::IMAGE_HUGE_WAVE_APPROACHING,
				cmd.value("appear", 0.4f), cmd.value("hold", 4.0f), cmd.value("fade", 0.3f));
		}
		else if (image == "FINAL_WAVE") {
			gs->ShowPrompt(ResourceKeys::Textures::IMAGE_FINAL_WAVE,
				cmd.value("appear", 0.3f), cmd.value("hold", 2.0f), cmd.value("fade", 0.4f));
		}
		else {
			Fail("show_image_prompt: image 必须是 HUGE_WAVE 或 FINAL_WAVE");
			return false;
		}
		return true;
	}
	if (op == "roll_weather_forecast") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("roll_weather_forecast: 不在 GameScene 或 Board 为空"); return false; }
		if (!gs->GetBoard()->PrepareWeatherForecastForTesting(
			cmd.value("weatherRoll", 0), cmd.value("revealIn", 0.1f))) {
			Fail("roll_weather_forecast: 只允许已初始化的晴天，weatherRoll 必须落在当前权重总和内");
			return false;
		}
		return true;
	}
	if (op == "advance_weather_phase") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("advance_weather_phase: 不在 GameScene 或 Board 为空"); return false; }
		if (!gs->GetBoard()->AdvanceRainPhaseForTesting(cmd.value("roll", 1))) {
			Fail("advance_weather_phase: 当前无雨，或 roll 超出当前转档总权重");
			return false;
		}
		return true;
	}
	if (op == "trigger_lightning") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("trigger_lightning: 不在 GameScene 或 Board 为空"); return false; }
		if (!gs->GetBoard()->TriggerLightningForTesting()) {
			Fail("trigger_lightning: 只有大雨允许闪电");
			return false;
		}
		return true;
	}
	if (op == "fail_next_player_save") {
		mFailNextPlayerSave = true;
		return true;
	}
	if (op == "set_adventure_level") {
		const int level = cmd.value("level", 1);
		if (level < 1) { Fail("set_adventure_level: level 必须为正数"); return false; }
		auto& app = GameAPP::GetInstance();
		auto progress = app.GetAdventureProgress();
		progress.level = level;
		app.RestoreAdventureProgress(std::move(progress));
		return true;
	}
	if (op == "force_trophy") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("force_trophy: 不在 GameScene 或 Board 为空"); return false; }
		Board* board = gs->GetBoard();
		if (board->GetState() != BoardState::GAME) { Fail("force_trophy: Board 尚未进入 GAME"); return false; }
		board->CreateTrophy(Vector(cmd.value("x", 500.0f), cmd.value("y", 300.0f)));
		return true;
	}
	if (op == "add_crater") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("add_crater: 不在 GameScene 或 Board 为空"); return false; }
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int col = cmd.value("col", -1);
		const float timeLeft = cmd.value("timeLeft", Crater::CRATER_DURATION);
		if (row < 0 || row >= board->mRows || col < 0 || col >= board->mColumns
			|| timeLeft <= 0.0f) {
			Fail("add_crater: row/col 必须在当前棋盘内，timeLeft 必须大于 0");
			return false;
		}
		if (!board->AddCrater(row, col, timeLeft)) {
			Fail("add_crater: Board::AddCrater 返回空");
			return false;
		}
		return true;
	}
	if (op == "extend_ice_trail") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("extend_ice_trail: 不在 GameScene 或 Board 为空"); return false; }
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		if (row < 0 || row >= board->mRows) {
			Fail("extend_ice_trail: row 必须在当前棋盘内");
			return false;
		}
		const float frontX = cmd.value("frontX", board->GetRoofSlopeEndX() - 200.0f);
		if (cmd.value("golden", false)) board->ExtendGoldenIceTrail(row, frontX);
		else board->ExtendIceTrail(row, frontX);
		return true;
	}
	if (op == "trigger_mower") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("trigger_mower: 不在 GameScene 或 Board 为空"); return false; }
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		for (int id : board->mEntityRegistry.GetAllMowerIDs()) {
			Mower* mower = board->mEntityRegistry.GetMower(id);
			if (mower && mower->mRow == row) {
				mower->Trigger();
				return true;
			}
		}
		Fail("trigger_mower: 未找到指定行的小推车");
		return false;
	}
	if (op == "trigger_rain_ground_splash") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("trigger_rain_ground_splash: 不在 GameScene 或 Board 为空");
			return false;
		}
		gs->GetBoard()->TriggerRainGroundSplashForTesting();
		return true;
	}
	if (op == "force_survival_round") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("force_survival_round: 不在 GameScene 或 Board 为空"); return false; }
		Board* board = gs->GetBoard();
		if (!board->mIsSurvival) { Fail("force_survival_round: 非生存模式关卡"); return false; }
		int round = cmd.value("round", 1);
		if (!board->SetSurvivalRoundForTesting(round)) {
			Fail("force_survival_round: round 必须为正数");
			return false;
		}
		return true;
	}
	if (op == "force_survival_round_clear") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("force_survival_round_clear: 不在 GameScene 或 Board 为空"); return false; }
		Board* board = gs->GetBoard();
		if (!board->mIsSurvival) { Fail("force_survival_round_clear: 非生存模式关卡"); return false; }
		if (board->GetState() != BoardState::GAME) { Fail("force_survival_round_clear: Board 尚未进入 GAME"); return false; }
		// 走正式轮清入口，覆盖词条选择、选卡过场及场上对象保留行为。
		board->OnSurvivalRoundClear();
		return true;
	}
	if (op == "relocate_plant_group") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("relocate_plant_group: no Board"); return false; }
		Board* board = gs->GetBoard();
		const int source = board->GetRelocationSourceID(cmd.value("fromRow", -1), cmd.value("fromCol", -1));
		const bool result = board->RelocatePlantGroup(source, cmd.value("row", -1), cmd.value("col", -1));
		if (result != cmd.value("expectedSuccess", true)) {
			Fail("relocate_plant_group: unexpected result"); return false;
		}
		return true;
	}
	if (op == "plant") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("plant: 不在 GameScene 或 Board 为空"); return false; }
		auto it = kPlantNames.find(cmd.value("type", ""));
		if (it == kPlantNames.end()) { Fail("未知植物类型: " + cmd.value("type", "")); return false; }
		Plant* p = nullptr;
		if (it->second == PlantType::PLANT_IMITATER) {
			auto targetIt = kPlantNames.find(cmd.value("imitaterTarget", ""));
			if (targetIt == kPlantNames.end()
				|| targetIt->second == PlantType::PLANT_IMITATER) {
				Fail("plant: 模仿者必须提供合法 imitaterTarget");
				return false;
			}
			p = gs->GetBoard()->CreateImitaterPlant(targetIt->second,
				cmd.value("row", 0), cmd.value("col", 0));
		}
		else {
			p = gs->GetBoard()->CreatePlayerPlant(it->second,
				cmd.value("row", 0), cmd.value("col", 0));
		}
		if ((p != nullptr) != cmd.value("expectedSuccess", true)) {
			Fail("plant: 创建结果与 expectedSuccess 不符");
			return false;
		}
		if (!p) return true;
		if (auto* blover = dynamic_cast<Blover*>(p);
			blover && cmd.contains("bloverDirection")) {
			auto directionIt = kWindDirectionNames.find(
				cmd["bloverDirection"].get<std::string>());
			if (directionIt == kWindDirectionNames.end()
				|| directionIt->second == WindDirection::NONE) {
				Fail("plant: bloverDirection 必须是 HOUSE/FRONT");
				return false;
			}
			blover->SetBlowDirection(directionIt->second);
		}
		if (auto* imitater = dynamic_cast<Imitater*>(p);
			imitater && imitater->GetImitaterTarget() == PlantType::PLANT_BLOVER
			&& cmd.contains("bloverDirection")) {
			auto directionIt = kWindDirectionNames.find(
				cmd["bloverDirection"].get<std::string>());
			if (directionIt == kWindDirectionNames.end()
				|| directionIt->second == WindDirection::NONE) {
				Fail("plant: bloverDirection 必须是 HOUSE/FRONT");
				return false;
			}
			imitater->SetInheritedBloverDirection(directionIt->second);
		}
		return true;
	}
	if (op == "show_crazy_dave_dialog") {
		GameScene* gs = CurrentGameScene();
		if (!gs) { Fail("show_crazy_dave_dialog: 不在 GameScene"); return false; }
		if (!gs->StartCrazyDaveDialogForTesting(cmd.value("force", true))) {
			Fail("show_crazy_dave_dialog: 当前关卡未配置闲聊、已读且 force=false，或资源不完整");
			return false;
		}
		return true;
	}
	if (op == "advance_crazy_dave_dialog") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->AdvanceCrazyDaveDialogForTesting()) {
			Fail("advance_crazy_dave_dialog: 当前没有可推进的戴夫闲聊");
			return false;
		}
		return true;
	}
	if (op == "skip_crazy_dave_dialog") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->SkipCrazyDaveDialogForTesting()) {
			Fail("skip_crazy_dave_dialog: 当前没有可跳过的戴夫闲聊");
			return false;
		}
		return true;
	}
	if (op == "set_cob_cannon_arming") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_cob_cannon_arming: 不在 GameScene 或 Board 为空");
			return false;
		}
		auto* cannon = dynamic_cast<CobCannon*>(gs->GetBoard()->GetNormalPlantAt(
			cmd.value("row", -1), cmd.value("col", -1)));
		const float seconds = cmd.value("value", -1.0f);
		if (!cannon || seconds < 0.0f || seconds > 30.0f) {
			Fail("set_cob_cannon_arming: 两侧格子均可定位炮体，value 必须在 0～30 秒");
			return false;
		}
		// 只压缩正式装填倒计时；充能轨、音效和 READY 边沿仍由游戏逻辑推进。
		cannon->SetArmingTimeForTesting(seconds);
		return true;
	}
	if (op == "begin_cob_cannon_targeting") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()
			|| !gs->GetBoard()->BeginCobCannonTargeting(
				cmd.value("row", -1), cmd.value("col", -1))) {
			Fail("begin_cob_cannon_targeting: 指定格不是已就绪玉米加农炮的任一侧");
			return false;
		}
		return true;
	}
	if (op == "fire_targeted_cob_cannon") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()
			|| !gs->GetBoard()->FireTargetedCobCannonAt(
				Vector(cmd.value("x", -1.0f), cmd.value("y", -1.0f)))) {
			Fail("fire_targeted_cob_cannon: 当前未瞄准、落点位于战场上界外或炮体不再可发射");
			return false;
		}
		return true;
	}
	if (op == "shovel_plant_at") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("shovel_plant_at: 不在 GameScene 或 Board 为空");
			return false;
		}
		Plant* plant = gs->GetBoard()->GetTopPlantAt(
			cmd.value("row", -1), cmd.value("col", -1));
		if (!plant) {
			Fail("shovel_plant_at: 指定格没有可铲植物");
			return false;
		}
		// 走植物统一死亡入口，验证任一占格命中后都会原子释放完整 footprint。
		plant->Die();
		return true;
	}
	if (op == "set_plant_health") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_plant_health: 不在 GameScene 或 Board 为空");
			return false;
		}
		const int row = cmd.value("row", 0);
		const int col = cmd.value("col", 0);
		Plant* plant = gs->GetBoard()->GetTopPlantAt(row, col);
		const int health = cmd.value("value", 0);
		if (!plant || health <= 0 || health > plant->mPlantMaxHealth) {
			Fail("set_plant_health: 顶层植物不存在或生命值越界");
			return false;
		}
		plant->mPlantHealth = health;
		return true;
	}
	if (op == "resolve_winter_ground_impact") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("resolve_winter_ground_impact: 不在 GameScene 或 Board 为空");
			return false;
		}
		Plant* plant = gs->GetBoard()->GetTopPlantAt(
			cmd.value("row", -1), cmd.value("col", -1));
		const std::string kindName = cmd.value("kind", "");
		WinterGroundImpactKind kind;
		if (kindName == "COLLISION") kind = WinterGroundImpactKind::COLLISION;
		else if (kindName == "GROUND_CRACK") kind = WinterGroundImpactKind::GROUND_CRACK;
		else {
			Fail("resolve_winter_ground_impact: kind 必须是 COLLISION 或 GROUND_CRACK");
			return false;
		}
		if (!plant) {
			Fail("resolve_winter_ground_impact: 指定格没有植物");
			return false;
		}
		const WinterGroundImpactResponse response =
			plant->ResolveWinterGroundImpact(kind);
		const int multiplierOn1000 = static_cast<int>(std::lround(
			response.downstreamDamageMultiplierCap * 1000.0f));
		if (response.intercepted != cmd.value("expectedIntercepted", true)
			|| response.containsScatter != cmd.value("expectedContainsScatter", false)
			|| multiplierOn1000 != cmd.value("expectedDownstreamMultiplierOn1000", 1000)) {
			Fail("resolve_winter_ground_impact: 植物响应与预期不符");
			return false;
		}
		return true;
	}
	if (op == "assert_can_plant") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("assert_can_plant: 不在 GameScene 或 Board 为空"); return false; }
		auto it = kPlantNames.find(cmd.value("type", ""));
		if (it == kPlantNames.end()) { Fail("assert_can_plant: 未知植物类型"); return false; }
		const int row = cmd.value("row", 0);
		const int col = cmd.value("col", 0);
		const bool expected = cmd.value("expected", true);
		const bool actual = gs->GetBoard()->CanPlantAt(it->second, row, col);
		if (actual != expected) {
			Fail("assert_can_plant: 判定不符 row=" + std::to_string(row)
				+ " col=" + std::to_string(col));
			return false;
		}
		return true;
	}
	if (op == "set_plantern_gear") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_plantern_gear: 不在 GameScene 或 Board 为空");
			return false;
		}
		auto it = kPlanternGearNames.find(cmd.value("gear", ""));
		if (it == kPlanternGearNames.end() || !gs->GetBoard()->GetActivePlantern()) {
			Fail("set_plantern_gear: gear 必须是 OFF/LOW/MEDIUM/HIGH（或 0/I/II/III），且场上必须有路灯花");
			return false;
		}
		gs->GetBoard()->SetPlanternGear(it->second);
		return true;
	}
	if (op == "set_plantern_fuel") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()
			|| !gs->GetBoard()->SetPlanternFuelForTesting(cmd.value("value", -1.0f))) {
			Fail("set_plantern_fuel: value 必须非负，且场上必须有路灯花");
			return false;
		}
		return true;
	}
	if (op == "award_plantern_fuel") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()
			|| !gs->GetBoard()->AwardPlanternFuelForTesting(cmd.value("value", 0.0f))) {
			Fail("award_plantern_fuel: value 必须为正，且场上必须有路灯花");
			return false;
		}
		return true;
	}
	if (op == "toggle_plantern_menu") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard() || !gs->GetBoard()->GetActivePlantern()) {
			Fail("toggle_plantern_menu: 场上必须有路灯花");
			return false;
		}
		gs->TogglePlanternGearMenu();
		return true;
	}
	if (op == "assert_can_target") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("assert_can_target: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		auto typeIt = kPlantNames.find(cmd.value("plantType", ""));
		if (typeIt == kPlantNames.end()) {
			Fail("assert_can_target: 未知 plantType");
			return false;
		}
		Plant* plant = nullptr;
		for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
			Plant* candidate = board->mEntityRegistry.GetPlant(id);
			if (candidate && candidate->mPlantType == typeIt->second
				&& candidate->mRow == cmd.value("plantRow", -1)
				&& candidate->mColumn == cmd.value("plantCol", -1)) {
				plant = candidate;
				break;
			}
		}
		std::vector<int> zombieIDs = board->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		Zombie* zombie = nullptr;
		int seen = 0;
		const int zombieRow = cmd.value("zombieRow", -1);
		const int zombieIndex = cmd.value("zombieIndex", 0);
		for (int id : zombieIDs) {
			Zombie* candidate = board->mEntityRegistry.GetZombie(id);
			if (!candidate || !candidate->IsActive()) continue;
			if (zombieRow >= 0 && candidate->mRow != zombieRow) continue;
			if (seen++ == zombieIndex) {
				zombie = candidate;
				break;
			}
		}
		if (!plant || !zombie) {
			Fail("assert_can_target: 未找到指定植物或僵尸");
			return false;
		}
		const bool actual = board->CanPlantAcquireZombie(plant, zombie);
		if (actual != cmd.value("expected", true)) {
			Fail("assert_can_target: 雾中索敌判定与预期不符");
			return false;
		}
		return true;
	}
	if (op == "spawn_bullet") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("spawn_bullet: 不在 GameScene 或 Board 为空"); return false; }
		auto it = kBulletNames.find(cmd.value("type", ""));
		if (it == kBulletNames.end()) {
			Fail("spawn_bullet: 不支持的子弹类型");
			return false;
		}
		const int count = cmd.value("count", 1);
		if (count < 1 || count > 512) {
			Fail("spawn_bullet: count 必须在 1..512 范围内");
			return false;
		}
		const float startX = cmd.value("x", 100.0f);
		const float startY = cmd.value("y", 300.0f);
		const float xStep = cmd.value("xStep", 0.0f);
		const float yStep = cmd.value("yStep", 0.0f);
		for (int i = 0; i < count; ++i) {
			Bullet* bullet = gs->GetBoard()->CreateBullet(it->second, cmd.value("row", 0),
				Vector(startX + xStep * i, startY + yStep * i));
			if (!bullet) { Fail("spawn_bullet: CreateBullet 返回空"); return false; }
			bullet->SetVelocityX(cmd.value("velocityX", 290.0f));
			bullet->SetVelocityY(cmd.value("velocityY", 0.0f));
			bullet->SetBulletDamage(cmd.value("damage", bullet->GetBulletDamage()));
			if (cmd.contains("originPlant")) {
				auto originIt = kPlantNames.find(cmd.value("originPlant", ""));
				if (originIt == kPlantNames.end()) {
					Fail("spawn_bullet: originPlant 不是已注册植物名");
					return false;
				}
				bullet->SetPlantDamageOrigin(
					PlantDamageOrigin::FromPlant(originIt->second));
			}
			bullet->SetTargetsFlying(cmd.value("targetsFlying", false));
			if (cmd.contains("lobTargetX") && cmd.contains("lobTargetY")) {
				bullet->ConfigureLobbedMotion(
					Vector(cmd["lobTargetX"].get<float>(), cmd["lobTargetY"].get<float>()),
					cmd.value("lobDuration", 1.2f), cmd.value("lobApexHeight", 210.0f),
					cmd.value("targetsIceWall", false));
			}
		}
		return true;
	}
	if (op == "set_starfruit_shoot_cycle") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_starfruit_shoot_cycle: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int col = cmd.value("col", -1);
		for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
			auto* starFruit = dynamic_cast<StarFruit*>(
				board->mEntityRegistry.GetPlant(id));
			if (!starFruit || (row >= 0 && starFruit->mRow != row)
				|| (col >= 0 && starFruit->mColumn != col)) {
				continue;
			}
			starFruit->SetShootCycleForTesting(
				cmd.value("elapsed", 1.49f), cmd.value("interval", 1.5f));
			return true;
		}
		Fail("set_starfruit_shoot_cycle: 未找到目标杨桃");
		return false;
	}
	if (op == "set_cabbagepult_shoot_cycle") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_cabbagepult_shoot_cycle: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int col = cmd.value("col", -1);
		for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
			auto* cabbagePult = dynamic_cast<CabbagePult*>(
				board->mEntityRegistry.GetPlant(id));
			if (!cabbagePult || (row >= 0 && cabbagePult->mRow != row)
				|| (col >= 0 && cabbagePult->mColumn != col)) {
				continue;
			}
			cabbagePult->SetShootCycleForTesting(
				cmd.value("elapsed", 2.99f), cmd.value("interval", 3.0f));
			return true;
		}
		Fail("set_cabbagepult_shoot_cycle: 未找到目标卷心菜投手");
		return false;
	}
	if (op == "set_kernelpult_shoot_cycle") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_kernelpult_shoot_cycle: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int col = cmd.value("col", -1);
		int forcedShot = -1;
		if (cmd.contains("butter")) forcedShot = cmd.value("butter", false) ? 1 : 0;
		for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
			auto* kernelPult = dynamic_cast<KernelPult*>(
				board->mEntityRegistry.GetPlant(id));
			if (!kernelPult || (row >= 0 && kernelPult->mRow != row)
				|| (col >= 0 && kernelPult->mColumn != col)) {
				continue;
			}
			kernelPult->SetShootCycleForTesting(
				cmd.value("elapsed", 2.99f), cmd.value("interval", 3.0f), forcedShot);
			return true;
		}
		Fail("set_kernelpult_shoot_cycle: 未找到目标玉米投手");
		return false;
	}
	if (op == "set_melonpult_shoot_cycle") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_melonpult_shoot_cycle: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int col = cmd.value("col", -1);
		for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
			auto* melonPult = dynamic_cast<MelonPult*>(
				board->mEntityRegistry.GetPlant(id));
			// 紫卡升级同帧内旧株仍可能留在实体表；夹具只能布置当前活动的承接株。
			if (!melonPult || !melonPult->IsActive()
				|| (row >= 0 && melonPult->mRow != row)
				|| (col >= 0 && melonPult->mColumn != col)) {
				continue;
			}
			melonPult->SetShootCycleForTesting(
				cmd.value("elapsed", 2.99f), cmd.value("interval", 3.0f));
			return true;
		}
		Fail("set_melonpult_shoot_cycle: 未找到目标西瓜投手");
		return false;
	}
	if (op == "set_melt_snow_pult_shoot_cycle") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_melt_snow_pult_shoot_cycle: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int col = cmd.value("col", -1);
		int forcedShot = -1;
		if (cmd.contains("salt")) forcedShot = cmd.value("salt", false) ? 1 : 0;
		for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
			auto* meltSnowPult = dynamic_cast<MeltSnowPult*>(
				board->mEntityRegistry.GetPlant(id));
			if (!meltSnowPult || (row >= 0 && meltSnowPult->mRow != row)
				|| (col >= 0 && meltSnowPult->mColumn != col)) continue;
			meltSnowPult->SetShootCycleForTesting(
				cmd.value("elapsed", 2.99f), cmd.value("interval", 3.0f), forcedShot);
			return true;
		}
		Fail("set_melt_snow_pult_shoot_cycle: 未找到目标融雪投手");
		return false;
	}
	if (op == "set_melt_snow_pult_salt_state") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_melt_snow_pult_salt_state: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int col = cmd.value("col", -1);
		for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
			auto* meltSnowPult = dynamic_cast<MeltSnowPult*>(
				board->mEntityRegistry.GetPlant(id));
			if (!meltSnowPult || (row >= 0 && meltSnowPult->mRow != row)
				|| (col >= 0 && meltSnowPult->mColumn != col)) continue;
			meltSnowPult->SetSaltStateForTesting(
				cmd.value("ammo", 0), cmd.value("pending", false),
				cmd.value("observedForecast", false));
			return true;
		}
		Fail("set_melt_snow_pult_salt_state: 未找到目标融雪投手");
		return false;
	}
	if (op == "set_furnace_core_state") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_furnace_core_state: 不在 GameScene 或 Board 为空");
			return false;
		}
		const int row = cmd.value("row", -1);
		const int col = cmd.value("col", -1);
		auto* furnace = dynamic_cast<FurnaceCoreFlower*>(
			gs->GetBoard()->GetNormalPlantAt(row, col));
		if (!furnace) {
			Fail("set_furnace_core_state: 目标格没有炉芯花");
			return false;
		}
		furnace->SetCoreStateForTesting(cmd.value("cores", 0),
			cmd.value("progress", 0.0f));
		return true;
	}
	if (op == "reserve_plantern_fuel") {
		GameScene* gs = CurrentGameScene();
		const float amount = cmd.value("value", 0.0f);
		Plantern* plantern = gs && gs->GetBoard()
			? gs->GetBoard()->GetActivePlantern() : nullptr;
		if (!plantern || !std::isfinite(amount) || amount <= 0.0f) {
			Fail("reserve_plantern_fuel: value 必须为正，且场上必须有路灯花");
			return false;
		}
		plantern->ReserveFuel(amount);
		return true;
	}
	if (op == "deliver_plantern_fuel") {
		GameScene* gs = CurrentGameScene();
		const float amount = cmd.value("value", 0.0f);
		Plantern* plantern = gs && gs->GetBoard()
			? gs->GetBoard()->GetActivePlantern() : nullptr;
		if (!plantern || !std::isfinite(amount) || amount <= 0.0f) {
			Fail("deliver_plantern_fuel: value 必须为正，且场上必须有路灯花");
			return false;
		}
		plantern->DeliverReservedFuel(amount);
		return true;
	}
	if (op == "set_gloomshroom_shoot_cycle") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_gloomshroom_shoot_cycle: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int col = cmd.value("col", -1);
		for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
			auto* gloomShroom = dynamic_cast<GloomShroom*>(
				board->mEntityRegistry.GetPlant(id));
			if (!gloomShroom || (row >= 0 && gloomShroom->mRow != row)
				|| (col >= 0 && gloomShroom->mColumn != col)) {
				continue;
			}
			gloomShroom->SetShootCycleForTesting(cmd.value("elapsed", 1.99f));
			return true;
		}
		Fail("set_gloomshroom_shoot_cycle: 未找到目标忧郁菇");
		return false;
	}
	if (op == "spawn_zombie") {
		GameScene* gs = CurrentGameScene();
		auto* workshop = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
		Board* board = gs ? gs->GetBoard() : workshop ? workshop->GetBoard() : nullptr;
		if (!board) { Fail("spawn_zombie: 当前场景没有 Board"); return false; }
		auto it = kZombieNames.find(cmd.value("type", ""));
		if (it == kZombieNames.end()) { Fail("未知僵尸类型: " + cmd.value("type", "")); return false; }
		Zombie* z = board->CreateZombie(it->second,
			cmd.value("row", 0), cmd.value("x", 900.0f));
		if (!z) { Fail("CreateZombie 返回空"); return false; }
        if(cmd.contains("bodyTrack")) {
            // 只用于动作专项固定覆盖不同出生步态，不改变正式随机选择。
            const std::string track=cmd.at("bodyTrack");
            if((track!="anim_walk" && track!="anim_walk2") || !z->GetAnimatorInternal()->HasTrack(track)) {
                Fail("spawn_zombie: bodyTrack must be an available walking clip"); return false;
            }
            z->PlayTrack(track);
        }
		if (cmd.value("stationary", false)) {
			// 测试靶只停基础 Animator；不伪造冻结/减速状态，也不改变受击链。
			z->SetAnimationSpeed(0.0f);
			if (auto* balloon = dynamic_cast<BalloonZombie*>(z)) {
				balloon->SetFlightVelocity(0.0f);
			}
		}
		if (cmd.value("slowed", false)) {
			z->SetCooldown(cmd.value("slowDuration", 20.0f));
		}
		if (cmd.value("frozen", false) && !z->StartFrozen()) {
			Fail("spawn_zombie: frozen=true 但目标不能进入冻结");
			return false;
		}
		if (cmd.value("buttered", false) && !z->ApplyButter()) {
			Fail("spawn_zombie: buttered=true 但目标不能进入黄油定身");
			return false;
		}
		if (cmd.contains("paralyzedFor")) {
			const float duration = cmd.value("paralyzedFor", 0.0f);
			if (!z->ApplyParalysis(duration)) {
				Fail("spawn_zombie: paralyzedFor 无效或目标不能进入麻痹");
				return false;
			}
		}
		return true;
	}
	if (op == "add_ladder") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("add_ladder: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int column = cmd.value("col", -1);
		if (row < 0 || row >= board->mRows
			|| column < 0 || column >= board->mColumns) {
			Fail("add_ladder: row/col 超出当前地图");
			return false;
		}
		if (!board->AddLadder(row, column)) {
			Fail("add_ladder: Board 未能创建扶梯");
			return false;
		}
		return true;
	}
	if (op == "add_ice_wall") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("add_ice_wall: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		if (row < 0 || row >= board->mRows) {
			Fail("add_ice_wall: row 超出当前地图");
			return false;
		}
		if (!board->AddIceWall(row, cmd.value("x", 700.0f),
			cmd.value("health", IceWall::kDefaultHealth),
			cmd.value("maxHealth", IceWall::kDefaultHealth),
			cmd.value("thawDamageRemainder", 0.0f),
			cmd.value("constructionComplete", true),
			cmd.value("builderZombieID", NULL_ZOMBIE_ID))) {
			Fail("add_ice_wall: Board 未能创建唯一冰墙");
			return false;
		}
		return true;
	}
	if (op == "damage_ice_wall") {
		GameScene* gs = CurrentGameScene();
		IceWall* wall = gs && gs->GetBoard() ? gs->GetBoard()->GetIceWall() : nullptr;
		if (!wall) {
			Fail("damage_ice_wall: 未找到活动冰墙");
			return false;
		}
		const int directDamage = cmd.value("damage", 0);
		const int corrosion = cmd.value("corrosion", 0);
		if (directDamage > 0) {
			wall->TakeProjectileDamage(directDamage, cmd.value("fire", false));
		}
		if (wall->IsActive() && corrosion > 0) wall->ApplyWinterCorrosion(corrosion);
		return true;
	}
	if (op == "set_ice_wall_state") {
		GameScene* gs = CurrentGameScene();
		IceWall* wall = gs && gs->GetBoard() ? gs->GetBoard()->GetIceWall() : nullptr;
		if (!wall) {
			Fail("set_ice_wall_state: 未找到活动冰墙");
			return false;
		}
		wall->SetStateForTesting(cmd.value("x", wall->GetCenterX()),
			cmd.value("health", wall->GetHealth()),
			cmd.value("thawDamageRemainder", wall->GetThawDamageRemainder()));
		return true;
	}
	if (op == "set_ice_wall_engineer_state") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_ice_wall_engineer_state: 不在 GameScene 或 Board 为空");
			return false;
		}
		const std::string phaseName = cmd.value("phase", "MOVING");
		IceWallEngineerZombie::ConstructionPhase phase =
			IceWallEngineerZombie::ConstructionPhase::MOVING;
		if (phaseName == "BUILDING") {
			phase = IceWallEngineerZombie::ConstructionPhase::BUILDING;
		}
		else if (phaseName == "COMPLETED") {
			phase = IceWallEngineerZombie::ConstructionPhase::COMPLETED;
		}
		else if (phaseName != "MOVING") {
			Fail("set_ice_wall_engineer_state: phase 必须为 MOVING/BUILDING/COMPLETED");
			return false;
		}
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		int seen = 0;
		std::vector<int> zombieIDs = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* engineer = dynamic_cast<IceWallEngineerZombie*>(
				gs->GetBoard()->mEntityRegistry.GetZombie(id));
			if (!engineer || !engineer->IsActive()) continue;
			if (row >= 0 && engineer->mRow != row) continue;
			if (seen++ != index) continue;
			engineer->SetConstructionStateForTesting(phase,
				cmd.value("remaining", 4.0f), cmd.value("wallX", 700.0f),
				cmd.value("used", false));
			return true;
		}
		Fail("set_ice_wall_engineer_state: 未找到目标冰墙工程师");
		return false;
	}
	if (op == "set_ice_crack_drill_state") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_ice_crack_drill_state: 不在 GameScene 或 Board 为空");
			return false;
		}
		const std::string phaseName = cmd.value("phase", "MOVING");
		IceCrackDrillZombie::DrillPhase phase = IceCrackDrillZombie::DrillPhase::MOVING;
		if (phaseName == "CHARGING") {
			phase = IceCrackDrillZombie::DrillPhase::CHARGING;
		}
		else if (phaseName == "SPENT") {
			phase = IceCrackDrillZombie::DrillPhase::SPENT;
		}
		else if (phaseName != "MOVING") {
			Fail("set_ice_crack_drill_state: phase 必须为 MOVING/CHARGING/SPENT");
			return false;
		}
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		const bool setAll = cmd.value("all", false);
		int seen = 0;
		int changedCount = 0;
		std::vector<int> zombieIDs = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* drill = dynamic_cast<IceCrackDrillZombie*>(
				gs->GetBoard()->mEntityRegistry.GetZombie(id));
			if (!drill || !drill->IsActive()) continue;
			if (row >= 0 && drill->mRow != row) continue;
			if (!setAll && seen++ != index) continue;
			drill->SetDrillStateForTesting(phase,
				cmd.value("remaining", 3.5f), cmd.value("used", false));
			++changedCount;
			if (!setAll) return true;
		}
		if (setAll && changedCount > 0) return true;
		Fail("set_ice_crack_drill_state: 未找到目标冰裂钻机");
		return false;
	}
	if (op == "set_ice_executioner_state") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_ice_executioner_state: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		const int targetRow = cmd.value("targetRow", row);
		const int targetCol = cmd.value("targetCol", -1);
		if (targetRow < 0 || targetCol < 0) {
			Fail("set_ice_executioner_state: 必须提供 targetRow/targetCol");
			return false;
		}
		Plant* target = board->GetNormalPlantAt(targetRow, targetCol);
		if (!target) target = board->GetPumpkinAt(targetRow, targetCol);
		if (!target) {
			Fail("set_ice_executioner_state: 目标格没有普通植物或南瓜");
			return false;
		}
		int seen = 0;
		std::vector<int> zombieIDs = board->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* executioner = dynamic_cast<IceStatueExecutionerZombie*>(
				board->mEntityRegistry.GetZombie(id));
			if (!executioner || !executioner->IsActive()) continue;
			if (row >= 0 && executioner->mRow != row) continue;
			if (seen++ != index) continue;
			if (!executioner->SetExecutionStateForTesting(
				target, cmd.value("progress", 0))) {
				Fail("set_ice_executioner_state: 无法建立冰封关系");
				return false;
			}
			return true;
		}
		Fail("set_ice_executioner_state: 未找到目标冰像处刑者");
		return false;
	}
	if (op == "attempt_ice_execution") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("attempt_ice_execution: 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		const int targetRow = cmd.value("targetRow", row);
		const int targetCol = cmd.value("targetCol", -1);
		Plant* target = board->GetNormalPlantAt(targetRow, targetCol);
		if (!target) target = board->GetPumpkinAt(targetRow, targetCol);
		if (!target) {
			Fail("attempt_ice_execution: 目标格没有普通植物或南瓜");
			return false;
		}
		int seen = 0;
		std::vector<int> zombieIDs = board->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* executioner = dynamic_cast<IceStatueExecutionerZombie*>(
				board->mEntityRegistry.GetZombie(id));
			if (!executioner || !executioner->IsActive()) continue;
			if (row >= 0 && executioner->mRow != row) continue;
			if (seen++ != index) continue;
			if (!executioner->AttemptExecutionForTesting(target)) {
				Fail("attempt_ice_execution: 正式造冰尝试未被处理");
				return false;
			}
			return true;
		}
		Fail("attempt_ice_execution: 未找到 READY 冰像处刑者");
		return false;
	}
	if (op == "interrupt_zombie_special_action"
		|| op == "apply_winter_corrosion_to_zombie"
		|| op == "force_zombie_surface_from_ground_hazard") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail(op + ": 不在 GameScene 或 Board 为空");
			return false;
		}
		ZombieType desiredType = ZombieType::NUM_ZOMBIE_TYPES;
		if (cmd.contains("type")) {
			auto typeIt = kZombieNames.find(cmd.value("type", ""));
			if (typeIt == kZombieNames.end()) {
				Fail(op + ": 未知僵尸类型");
				return false;
			}
			desiredType = typeIt->second;
		}
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		int seen = 0;
		std::vector<int> zombieIDs = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			Zombie* zombie = gs->GetBoard()->mEntityRegistry.GetZombie(id);
			if (!zombie || !zombie->IsActive()) continue;
			if (row >= 0 && zombie->mRow != row) continue;
			if (desiredType != ZombieType::NUM_ZOMBIE_TYPES
				&& zombie->mZombieType != desiredType) continue;
			if (seen++ != index) continue;
			bool changed = false;
			if (op == "interrupt_zombie_special_action") {
				changed = zombie->InterruptUncommittedSpecialAction();
			}
			else if (op == "force_zombie_surface_from_ground_hazard") {
				changed = zombie->ForceSurfaceFromGroundHazard();
			}
			else {
				changed = zombie->ApplyWinterCorrosion(cmd.value("corrosion", 0));
			}
			if (cmd.contains("expectedChanged")
				&& changed != cmd.value("expectedChanged", false)) {
				Fail(op + ": changed 与 expectedChanged 不符");
				return false;
			}
			return true;
		}
		Fail(op + ": 未找到目标僵尸");
		return false;
	}
	if (op == "set_elite_ladder_scan_countdown") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_elite_ladder_scan_countdown: 不在 GameScene 或 Board 为空");
			return false;
		}
		const float seconds = cmd.value("value", -1.0f);
		if (seconds < 0.0f || seconds > 5.0f) {
			Fail("set_elite_ladder_scan_countdown: value 必须在 0～5 秒");
			return false;
		}
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		int seen = 0;
		std::vector<int> zombieIDs = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* elite = dynamic_cast<EliteLadderZombie*>(
				gs->GetBoard()->mEntityRegistry.GetZombie(id));
			if (!elite || !elite->IsActive()) continue;
			if (row >= 0 && elite->mRow != row) continue;
			if (seen++ != index) continue;
			elite->SetRowScanTimeRemainingForTesting(seconds);
			return true;
		}
		Fail("set_elite_ladder_scan_countdown: 未找到目标精英扶梯僵尸");
		return false;
	}
	if (op == "make_healer_ready") {
		GameScene* gs = CurrentGameScene();
		auto* workshop = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
		Board* board = gs ? gs->GetBoard() : workshop ? workshop->GetBoard() : nullptr;
		if (!board) {
			Fail("make_healer_ready: 当前场景没有 Board");
			return false;
		}
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		const bool makeAll = cmd.value("all", false);
		int seen = 0;
		std::vector<int> zombieIDs = board->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* healer = dynamic_cast<HealerZombie*>(
				board->mEntityRegistry.GetZombie(id));
			if (!healer || !healer->IsActive()) continue;
			if (row >= 0 && healer->mRow != row) continue;
			if (makeAll) {
				// 压力测试必须在同一命令边沿同步放开全部目标，避免逐命令跨逻辑帧稀释尖峰。
				healer->MakeTreatmentReadyForTesting();
				++seen;
				continue;
			}
			if (seen++ != index) continue;
			// 只把正式冷却压到决策边沿；目标选择、前摇、结算和音画仍走正常路径。
			healer->MakeTreatmentReadyForTesting();
			return true;
		}
		if (makeAll && seen > 0) return true;
		Fail("make_healer_ready: 未找到目标急救员僵尸");
		return false;
	}
	if (op == "make_gargantuar_smash_ready") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("make_gargantuar_smash_ready: 不在 GameScene 或 Board 为空");
			return false;
		}
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		int seen = 0;
		std::vector<int> zombieIDs = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* gargantuar = dynamic_cast<GargantuarZombie*>(
				gs->GetBoard()->mEntityRegistry.GetZombie(id));
			if (!gargantuar || !gargantuar->IsActive()
				|| gargantuar->GetPhase() != GargantuarZombie::Phase::SMASHING
				|| gargantuar->HasAppliedSmash()) {
				continue;
			}
			if (row >= 0 && gargantuar->mRow != row) continue;
			if (seen++ != index) continue;
			// 只推进到既有第 93 帧事件前；目标快照、植物反应和命中音画仍走正式路径。
			gargantuar->SetCurrentFrame(92.0f);
			return true;
		}
		Fail("make_gargantuar_smash_ready: 未找到尚未结算砸击的目标巨人僵尸");
		return false;
	}
	if (op == "make_gargantuar_throw_ready") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("make_gargantuar_throw_ready: 不在 GameScene 或 Board 为空");
			return false;
		}
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		int seen = 0;
		std::vector<int> zombieIDs = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* gargantuar = dynamic_cast<GargantuarZombie*>(
				gs->GetBoard()->mEntityRegistry.GetZombie(id));
			if (!gargantuar || !gargantuar->IsActive()
				|| gargantuar->GetPhase() != GargantuarZombie::Phase::THROWING
				|| gargantuar->HasReleasedImp()) {
				continue;
			}
			if (row >= 0 && gargantuar->mRow != row) continue;
			if (seen++ != index) continue;
			// 只推进到既有第 131 帧脱手事件前；生成、阵营继承与视觉锚点对齐仍走正式路径。
			gargantuar->SetCurrentFrame(130.99f);
			return true;
		}
		Fail("make_gargantuar_throw_ready: 未找到尚未脱手的目标巨人僵尸");
		return false;
	}
	if (op == "set_jack_pop_countdown") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_jack_pop_countdown: 不在 GameScene 或 Board 为空");
			return false;
		}
		const float seconds = cmd.value("value", -1.0f);
		if (seconds < 0.0f || seconds > 60.0f) {
			Fail("set_jack_pop_countdown: value 必须在 0～60 秒");
			return false;
		}
		std::vector<int> zombieIDs = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		int seen = 0;
		for (const int id : zombieIDs) {
			auto* jack = dynamic_cast<JackInTheBoxZombie*>(
				gs->GetBoard()->mEntityRegistry.GetZombie(id));
			if (!jack || !jack->IsActive()
				|| jack->mZombieType != ZombieType::ZOMBIE_JACK_IN_THE_BOX) {
				continue;
			}
			if (row >= 0 && jack->mRow != row) continue;
			if (seen++ != index) continue;
			jack->SetPopCountdownForTesting(seconds);
			return true;
		}
		Fail("set_jack_pop_countdown: 未找到目标小丑僵尸");
		return false;
	}
	if (op == "set_pogo_bounce_remaining") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_pogo_bounce_remaining: 不在 GameScene 或 Board 为空");
			return false;
		}
		const float seconds = cmd.value("value", -1.0f);
		if (seconds < 0.0f || seconds > 80.0f / 60.0f) {
			Fail("set_pogo_bounce_remaining: value 必须在 0～1.333334 秒");
			return false;
		}
		std::vector<int> zombieIDs = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		int seen = 0;
		for (const int id : zombieIDs) {
			auto* pogo = dynamic_cast<PogoZombie*>(
				gs->GetBoard()->mEntityRegistry.GetZombie(id));
			if (!pogo || !pogo->IsActive()) continue;
			if (row >= 0 && pogo->mRow != row) continue;
			if (seen++ != index) continue;
			pogo->SetBounceRemainingForTesting(seconds);
			return true;
		}
		Fail("set_pogo_bounce_remaining: 未找到目标跳跳僵尸");
		return false;
	}
	if (op == "set_bungee_altitude" || op == "set_bungee_bottom_countdown") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail(op + ": 不在 GameScene 或 Board 为空");
			return false;
		}
		const int index = cmd.value("index", 0);
		const int row = cmd.value("row", -1);
		const float value = cmd.value("value", -1.0f);
		if (value < 0.0f) {
			Fail(op + ": value 必须大于等于 0");
			return false;
		}
		int seen = 0;
		std::vector<int> zombieIDs =
			gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* bungee = dynamic_cast<BungeeZombie*>(
				gs->GetBoard()->mEntityRegistry.GetZombie(id));
			if (!bungee || !bungee->IsActive()) continue;
			if (row >= 0 && bungee->mRow != row) continue;
			if (seen++ != index) continue;
			if (op == "set_bungee_altitude") {
				bungee->SetAltitudeForTesting(value);
			}
			else {
				bungee->SetBottomWaitForTesting(value);
			}
			return true;
		}
		Fail(op + ": 未找到目标蹦极僵尸");
		return false;
	}
	if (op == "digger_lose_pickaxe") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("digger_lose_pickaxe: 不在 GameScene 或 Board 为空");
			return false;
		}
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		ZombieType desiredType = ZombieType::ZOMBIE_DIGGER;
		if (cmd.contains("type")) {
			auto typeIt = kZombieNames.find(cmd.value("type", ""));
			if (typeIt == kZombieNames.end()
				|| (typeIt->second != ZombieType::ZOMBIE_DIGGER
					&& typeIt->second != ZombieType::ZOMBIE_ELITE_DIGGER)) {
				Fail("digger_lose_pickaxe: type 必须为普通或精英矿工");
				return false;
			}
			desiredType = typeIt->second;
		}
		int seen = 0;
		std::vector<int> zombieIDs = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* digger = dynamic_cast<DiggerZombie*>(
				gs->GetBoard()->mEntityRegistry.GetZombie(id));
			if (!digger || !digger->IsActive()
				|| digger->mZombieType != desiredType) continue;
			if (row >= 0 && digger->mRow != row) continue;
			if (seen++ != index) continue;
			digger->LosePickaxe();
			return true;
		}
		Fail("digger_lose_pickaxe: 未找到目标矿工僵尸");
		return false;
	}
	if (op == "set_elite_jack_throw_countdown") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_elite_jack_throw_countdown: 不在 GameScene 或 Board 为空");
			return false;
		}
		const float seconds = cmd.value("value", -1.0f);
		if (seconds < 0.0f || seconds > 60.0f) {
			Fail("set_elite_jack_throw_countdown: value 必须在 0～60 秒");
			return false;
		}
		Board* board = gs->GetBoard();
		const int sourceRow = cmd.value("row", -1);
		const int targetRow = cmd.value("targetRow", -1);
		const int targetColumn = cmd.value("targetColumn", -1);
		if (targetRow >= board->mRows || targetColumn >= board->mColumns) {
			Fail("set_elite_jack_throw_countdown: 固定目标超出当前地图");
			return false;
		}
		const int index = cmd.value("index", 0);
		int seen = 0;
		std::vector<int> zombieIDs = board->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (const int id : zombieIDs) {
			auto* elite = dynamic_cast<EliteJackInTheBoxZombie*>(
				board->mEntityRegistry.GetZombie(id));
			if (!elite || !elite->IsActive()) continue;
			if (sourceRow >= 0 && elite->mRow != sourceRow) continue;
			if (seen++ != index) continue;
			elite->SetThrowCountdownForTesting(
				seconds, targetRow, targetColumn);
			return true;
		}
		Fail("set_elite_jack_throw_countdown: 未找到目标精英小丑");
		return false;
	}
	if (op == "spawn_wave_zombie") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("spawn_wave_zombie: 不在 GameScene 或 Board 为空"); return false; }
		auto it = kZombieNames.find(cmd.value("type", ""));
		if (it == kZombieNames.end()) { Fail("spawn_wave_zombie: 未知僵尸类型"); return false; }
		const int roll = cmd.value("mutationRoll", 0);
		if (roll < 1 || roll > 100) { Fail("spawn_wave_zombie: mutationRoll 必须为 1..100"); return false; }
		Board* board = gs->GetBoard();
		const ZombieType actual = board->ResolveWaveZombieType(it->second, roll);
		// 与正式 TrySummonZombie 一致：超过每波上限的候选被跳过，不生成回退类型。
		if (actual == ZombieType::NUM_ZOMBIE_TYPES) return true;
		const int row = cmd.value("row", 0);
		if (!board->CanSpawnZombieInRow(actual, row)) {
			Fail("spawn_wave_zombie: 目标行与正式地形规则不兼容");
			return false;
		}
		if (!board->CreateResolvedWaveZombie(actual, row, cmd.value("x", 900.0f))) {
			Fail("spawn_wave_zombie: CreateZombie 返回空");
			return false;
		}
		return true;
	}
    if (op == "set_wave_spawn_list") {
        GameScene* gs = CurrentGameScene();
        if (!gs || !gs->GetBoard() || !cmd.contains("types") || !cmd["types"].is_array()
            || cmd["types"].empty() || cmd["types"].size() > 64) {
            Fail("set_wave_spawn_list: invalid Board/types"); return false;
        }
        std::vector<ZombieType> types;
        for (const auto& name : cmd["types"]) {
            if (!name.is_string()) { Fail("set_wave_spawn_list: invalid name"); return false; }
            const auto it = kZombieNames.find(name.get<std::string>());
            if (it == kZombieNames.end()) { Fail("set_wave_spawn_list: unknown type"); return false; }
            types.push_back(it->second);
        }
        gs->GetBoard()->SetZombieSpawnList(types);
        return true;
    }
	if (op == "assert_zombie_spawn_row") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("assert_zombie_spawn_row: 不在 GameScene 或 Board 为空");
			return false;
		}
		auto it = kZombieNames.find(cmd.value("type", ""));
		if (it == kZombieNames.end()) {
			Fail("assert_zombie_spawn_row: 未知僵尸类型");
			return false;
		}
		if (!cmd.contains("expected")) {
			Fail("assert_zombie_spawn_row: 缺 expected 字段");
			return false;
		}
		const int row = cmd.value("row", -1);
		const bool actual = gs->GetBoard()->CanSpawnZombieInRow(it->second, row);
		const bool expected = cmd["expected"].get<bool>();
		if (actual != expected) {
			Fail("assert_zombie_spawn_row: 行兼容性与预期不符 row="
				+ std::to_string(row));
			return false;
		}
		return true;
	}
	if (op == "summon_next_wave") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("summon_next_wave: 不在 GameScene 或 Board 为空"); return false; }
		const int count = cmd.value("count", 1);
		if (count < 1 || count > 100) { Fail("summon_next_wave: count 必须在 1～100"); return false; }
		for (int i = 0; i < count; ++i) {
			// 波次编排专项可释放上一波实体，仍保留已经承诺的下一波预报与正式累计上限。
			if (cmd.value("clearPrevious",false)) {
				const auto ids = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
				for (int id : ids) if (auto* zombie = gs->GetBoard()->mEntityRegistry.GetZombie(id)) zombie->Die();
			}
			gs->GetBoard()->SummonNextWave();
		}
		return true;
	}
	if (op == "damage_zombie" || op == "ash_damage_zombie" || op == "damage_zombie_body") {
		GameScene* gs = CurrentGameScene();
		auto* workshop = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
		Board* board = gs ? gs->GetBoard() : workshop ? workshop->GetBoard() : nullptr;
		if (!board) { Fail(op + ": 当前场景没有 Board"); return false; }
		const int row = cmd.value("row", -1);     // -1 = 不过滤行
		const int index = cmd.value("index", 0);  // 行过滤后按 ID 升序第 index 只
		const int damage = cmd.value("damage", 0);
		if (damage <= 0) { Fail(op + ": damage 必须大于 0"); return false; }
		auto sourceIt = kDamageSourceNames.find(cmd.value("source", "OTHER"));
		if (sourceIt == kDamageSourceNames.end()) { Fail(op + ": source 必须是 PLANT/ZOMBIE/OTHER"); return false; }
		ZombieType desiredType = ZombieType::NUM_ZOMBIE_TYPES;
		if (cmd.contains("type")) {
			auto typeIt = kZombieNames.find(cmd.value("type", ""));
			if (typeIt == kZombieNames.end()) {
				Fail(op + ": type 不是已注册僵尸名");
				return false;
			}
			desiredType = typeIt->second;
		}
		int seen = 0;
		std::vector<int> zombieIDs = board->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (int id : zombieIDs) {
			Zombie* z = board->mEntityRegistry.GetZombie(id);
			if (!z) continue;
			if (row >= 0 && z->mRow != row) continue;
			if (desiredType != ZombieType::NUM_ZOMBIE_TYPES
				&& z->mZombieType != desiredType) continue;
			if (seen++ == index) {
				// 走正式受伤链（来源词条/护盾/头盔/断肢断头/免伤），用于验证而非直接 Die。
				if (op == "damage_zombie_body") z->TakeBodyDamage(damage); // 断肢视觉夹具：直达本体阈值，不消费护甲或承伤预算。
				else if (op == "ash_damage_zombie") board->ApplyPlantAshAttack({id}, [damage](Zombie* target) { target->TakePlantAshDamage(damage); });
				else {
					PlantDamageOrigin origin;
					if (cmd.contains("plantType")) {
						auto plantIt = kPlantNames.find(cmd.value("plantType", ""));
						if (plantIt == kPlantNames.end()) {
							Fail("damage_zombie: plantType 不是已注册植物名");
							return false;
						}
						origin = PlantDamageOrigin::FromPlant(plantIt->second);
					}
					z->TakeDamage(damage, sourceIt->second,
						cmd.value("penetrateShield", false), false, false, origin);
				}
				return true;
			}
		}
		Fail(op + ": 未找到目标僵尸 (row=" + std::to_string(row)
			+ ", type=" + cmd.value("type", "")
			+ ", index=" + std::to_string(index) + ")");
		return false;
	}
	if (op == "butter_zombie") {
		Board* board = CurrentGameplayBoard();
		if (!board) { Fail("butter_zombie: 当前场景没有 Board"); return false; }
		std::vector<int> zombieIDs = board->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		const bool expected = cmd.value("expectedApplied", true);
		int seen = 0;
		for (int id : zombieIDs) {
			Zombie* zombie = board->mEntityRegistry.GetZombie(id);
			if (!zombie || !zombie->IsActive()) continue;
			if (row >= 0 && zombie->mRow != row) continue;
			if (seen++ != index) continue;
			const bool applied = zombie->ApplyButter();
			if (applied != expected) {
				Fail("butter_zombie: ApplyButter 结果与 expectedApplied 不符");
				return false;
			}
			return true;
		}
		Fail("butter_zombie: 未找到目标僵尸");
		return false;
	}
	if (op == "apply_zombie_control") {
		Board* board = CurrentGameplayBoard();
		if (!board) { Fail("apply_zombie_control: 当前场景没有 Board"); return false; }
		std::vector<int> zombieIDs = board->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		const std::string effect = cmd.value("effect", "");
		const float duration = cmd.value("duration", 4.0f);
		const bool expected = cmd.value("expectedApplied", true);
		int seen = 0;
		for (int id : zombieIDs) {
			Zombie* zombie = board->mEntityRegistry.GetZombie(id);
			if (!zombie || !zombie->IsActive()) continue;
			if (row >= 0 && zombie->mRow != row) continue;
			if (seen++ != index) continue;
			bool applied = false;
			if (effect == "SLOW") {
				zombie->SetCooldown(duration);
				applied = zombie->GetCooldownTimer() > 0.0f;
			}
			else if (effect == "FROZEN") applied = zombie->StartFrozen();
			else if (effect == "BUTTER") applied = zombie->ApplyButter();
			else if (effect == "PARALYSIS") applied = zombie->ApplyParalysis(duration);
			else if (effect == "THUNDER") applied = zombie->ApplyThunderParalysis();
			else {
				Fail("apply_zombie_control: effect 必须是 SLOW/FROZEN/BUTTER/PARALYSIS");
				return false;
			}
			if (applied != expected) {
				Fail("apply_zombie_control: 控制施加结果与 expectedApplied 不符");
				return false;
			}
			return true;
		}
		Fail("apply_zombie_control: 未找到目标僵尸");
		return false;
	}
	if (op == "set_zombie_mist_fuel_reward" || op == "kill_zombie") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail(op + ": 不在 GameScene 或 Board 为空");
			return false;
		}
		Board* board = gs->GetBoard();
		std::vector<int> zombieIDs = board->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		int seen = 0;
		for (int id : zombieIDs) {
			Zombie* zombie = board->mEntityRegistry.GetZombie(id);
			if (!zombie || !zombie->IsActive()) continue;
			if (row >= 0 && zombie->mRow != row) continue;
			if (seen++ != index) continue;
			if (op == "set_zombie_mist_fuel_reward") {
				const float reward = cmd.value("value", 0.0f);
				if (reward <= 0.0f) {
					Fail("set_zombie_mist_fuel_reward: value 必须为正");
					return false;
				}
				zombie->SetMistFuelReward(reward);
			}
			else {
				// 走实体正式死亡入口，专门验证雾火结算与无路灯花丢弃契约。
				zombie->Die();
			}
			return true;
		}
		Fail(op + ": 未找到目标僵尸");
		return false;
	}
	if (op == "damage_plant") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("damage_plant: 不在 GameScene 或 Board 为空"); return false; }
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);     // -1 = 不过滤行
		const int col = cmd.value("col", -1);     // -1 = 不过滤列
		const int index = cmd.value("index", 0);  // 过滤后按 ID 升序第 index 株
		const std::string typeName = cmd.value("type", ""); // 可选：按稳定植物名筛选叠层
		const int damage = cmd.value("damage", 0);
		if (damage <= 0) { Fail("damage_plant: damage 必须大于 0"); return false; }
		auto sourceIt = kDamageSourceNames.find(cmd.value("source", "OTHER"));
		if (sourceIt == kDamageSourceNames.end()) { Fail("damage_plant: source 必须是 PLANT/ZOMBIE/OTHER"); return false; }
		int seen = 0;
		for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
			Plant* p = board->mEntityRegistry.GetPlant(id);
			if (!p) continue;
			if (row >= 0 && p->mRow != row) continue;
			if (col >= 0 && p->mColumn != col) continue;
			if (!typeName.empty() && PlantTypeName(p->mPlantType) != typeName) continue;
			if (seen++ == index) {
				p->TakeDamage(damage, sourceIt->second);
				return true;
			}
		}
		Fail("damage_plant: 未找到目标植物 (row=" + std::to_string(row)
			+ ", col=" + std::to_string(col) + ", type=" + typeName
			+ ", index=" + std::to_string(index) + ")");
		return false;
	}
	if (op == "squish_plant") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("squish_plant: 不在 GameScene 或 Board 为空"); return false; }
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);     // -1 = 不过滤行
		const int col = cmd.value("col", -1);     // -1 = 不过滤列
		const int index = cmd.value("index", 0);  // 过滤后按 ID 升序第 index 株
		int seen = 0;
		auto plantIDs = board->mEntityRegistry.GetAllPlantIDs();
		std::sort(plantIDs.begin(), plantIDs.end());
		for (int id : plantIDs) {
			Plant* p = board->mEntityRegistry.GetPlant(id);
			if (!p) continue;
			if (row >= 0 && p->mRow != row) continue;
			if (col >= 0 && p->mColumn != col) continue;
			if (seen++ == index) {
				// 直接走正式 Plant 入口；三类未来僵尸只负责决定何时、对哪格调用它。
				p->Squish();
				return true;
			}
		}
		Fail("squish_plant: 未找到目标植物 (row=" + std::to_string(row)
			+ ", col=" + std::to_string(col) + ", index=" + std::to_string(index) + ")");
		return false;
	}
	if (op == "add_perk") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("add_perk: 不在 GameScene 或 Board 为空"); return false; }
		auto it = kPerkNames.find(cmd.value("type", ""));
		if (it == kPerkNames.end()) { Fail("未知词条类型: " + cmd.value("type", "")); return false; }
		int count = cmd.value("count", 1);
		for (int i = 0; i < count; ++i) gs->GetBoard()->GetPerkManager().AddPerk(it->second);
		return true;
	}
	if (op == "survival_perk_open") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("survival_perk_open: 不在 GameScene 或 Board 为空"); return false; }
		if (!gs->GetBoard()->mIsSurvival) { Fail("survival_perk_open: 非生存关"); return false; }
		gs->BeginSurvivalPerkSelect();
		return true;
	}
	if (op == "apply_toxin_stacks") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("apply_toxin_stacks: 不在 GameScene 或 Board 为空");
			return false;
		}
		const int row = cmd.value("row", -1);
		const int index = cmd.value("index", 0);
		const int count = cmd.value("count", 1);
		if (count < 1 || count > 20) {
			Fail("apply_toxin_stacks: count 必须在 1～20");
			return false;
		}
		int seen = 0;
		std::vector<int> zombieIDs = gs->GetBoard()->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (int id : zombieIDs) {
			Zombie* zombie = gs->GetBoard()->mEntityRegistry.GetZombie(id);
			if (!zombie || !zombie->IsActive()) continue;
			if (row >= 0 && zombie->mRow != row) continue;
			if (seen++ != index) continue;
			for (int stack = 0; stack < count; ++stack) zombie->ApplyToxinStack();
			return true;
		}
		Fail("apply_toxin_stacks: 未找到目标僵尸");
		return false;
	}
	if (op == "set_next_survival_perk_rare") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) {
			Fail("set_next_survival_perk_rare: 不在 GameScene 或 Board 为空");
			return false;
		}
		gs->SetNextPerkRareRollOverrideForTesting(cmd.value("enabled", true) ? 1 : 0);
		return true;
	}
	if (op == "cold_storage_bonus_pick") {
		auto* gs = dynamic_cast<GameScene*>(SceneManager::GetInstance().GetCurrentScene());
		const bool selected = gs && gs->ApplyColdStorageOpeningBonus(cmd.value("choice", 0));
		if (selected != cmd.value("expectedSuccess", true)) { Fail("cold_storage_bonus_pick: 选择结果不符"); return false; }
		return true;
	}
	if (op == "survival_perk_pick") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("survival_perk_pick: 不在 GameScene 或 Board 为空"); return false; }
		if (!gs->IsPerkSelectActive()) { Fail("survival_perk_pick: 当前无词条选择"); return false; }
		int index = cmd.value("index", -1);   // -1 = 放弃当前一次机会
		gs->ApplyPerkSelection(index);
		return true;
	}
	if (op == "survival_perk_refresh") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("survival_perk_refresh: 不在 GameScene 或 Board 为空"); return false; }
		if (!gs->IsPerkSelectActive()) { Fail("survival_perk_refresh: 当前无词条选择"); return false; }
		if (!gs->RefreshSurvivalPerkSelection()) { Fail("survival_perk_refresh: 本轮刷新次数已用完"); return false; }
		return true;
	}
	if (op == "show_zombie_hp") {
		GameAPP::GetInstance().mShowZombieHP = cmd.value("on", true);   // 调试：游戏内绘制僵尸血量
		return true;
	}
	if (op == "show_plant_hp") {
		GameAPP::GetInstance().mShowPlantHP = cmd.value("on", true);    // 调试：游戏内绘制植物血量
		return true;
	}
	if (op == "charm_zombie") {
		GameScene* gs = CurrentGameScene();
		if (!gs || !gs->GetBoard()) { Fail("charm_zombie: 不在 GameScene 或 Board 为空"); return false; }
		Board* board = gs->GetBoard();
		const int row = cmd.value("row", -1);     // -1 = 不过滤行
		const int index = cmd.value("index", 0);  // 行过滤后按 ID 升序第 index 只
		const std::string typeName = cmd.value("type", ""); // 多对象夹具按类型和行选择
		int seen = 0;
		std::vector<int> zombieIDs = board->mEntityRegistry.GetAllZombieIDs();
		std::sort(zombieIDs.begin(), zombieIDs.end());
		for (int id : zombieIDs) {
			Zombie* z = board->mEntityRegistry.GetZombie(id);
			if (!z || !z->IsActive()) continue;
			if (row >= 0 && z->mRow != row) continue;
			if (!typeName.empty() && ZombieTypeName(z->mZombieType) != typeName) continue;
			if (seen++ == index) {
				z->StartMindControlled();   // 不可魅惑目标是 no-op：脚本用 dump_state 的 mindControlled 断言
				return true;
			}
		}
		Fail("charm_zombie: 未找到目标僵尸 (row=" + std::to_string(row) + ", index=" + std::to_string(index) + ")");
		return false;
	}
	if (op == "save_level_snapshot") return SaveLevelSnapshot(cmd.value("name",std::string{}));
	if (op == "reload_level_snapshot") {
		ResetCommanderCombatScope();
		const std::string name = cmd.value("name", "");
		if (!IsSafeSnapshotName(name)) {
			Fail("reload_level_snapshot: name 只允许 ASCII 字母、数字、_、-，且不能为空");
			return false;
		}
		GameScene* oldScene = CurrentGameScene();
		if (!oldScene || !oldScene->GetBoard() || !oldScene->GetCardSlotManager()) {
			Fail("reload_level_snapshot: GameScene、Board 或 CardSlotManager 无效");
			return false;
		}
		std::string path = (std::filesystem::path(mOutDir) / "snapshots"
			/ (name + ".json")).string();
		nlohmann::json snapshot;
		if (!FileManager::LoadJsonFile(path, snapshot)) {
			Fail("reload_level_snapshot: 快照缺失、为空或 JSON 损坏");
			return false;
		}

        // 损坏副本只写入当前测试输出目录，原始好档保留供下一次正式恢复。
        if (cmd.contains("patch")) {
            snapshot = snapshot.patch(cmd.at("patch"));
            path = (std::filesystem::path(mOutDir) / "snapshots" / (name + "_rejected.json")).string();
            if (!FileManager::SaveJsonFile(path, snapshot)) {
                Fail("reload_level_snapshot: 无法写入损坏副本");
                return false;
            }
        }
        const std::string sourceBytes = FileManager::LoadFileAsString(path);

		const int level = oldScene->GetBoard()->mLevel;
		auto& saver = GameAPP::GetInstance().mGameInfoSaver;
		if (!saver.QueueAutoTestLevelSnapshotLoad(path)) {
			Fail("reload_level_snapshot: 无法登记一次性加载路径");
			return false;
		}
		auto& sm = SceneManager::GetInstance();
		sm.SetGlobalData("EnterLevel", std::to_string(level));
		if (!sm.SwitchTo("GameScene")) {
			saver.CancelAutoTestLevelSnapshotLoad();
			Fail("reload_level_snapshot: SwitchTo(GameScene) 失败");
			return false;
		}
		std::string loadError;
        const bool loaded = saver.ConsumeAutoTestLevelSnapshotLoadResult(loadError);
        if (loaded != cmd.value("expectedSuccess", true)) {
            Fail("reload_level_snapshot: unexpected result: " + loadError);
            return false;
        }
        if (!loaded) {
            const std::string expectedError = cmd.value("errorContains", "");
            if (loadError.empty() || loadError.find(expectedError) == std::string::npos) {
                Fail("reload_level_snapshot: unexpected failure reason: " + loadError);
                return false;
            }
            auto* failed = CurrentGameScene();
            // AutoTest 正常保存本会返回 true；此处必须由失败门禁提前拒绝，包括后台保存入口。
            if (!failed || saver.SaveLevelData(failed->GetBoard(), failed->GetCardSlotManager())
                || saver.DeleteLevelData(level)) {
                Fail("reload_level_snapshot: failed scene allowed save/delete");
                return false;
            }
            // 只推进失败场景的安全切换分支；新场景尚未执行玩法 Update。
            sm.Update();
            auto* recovered = CurrentGameScene();
            if (!recovered || !recovered->RecoveredFromLevelLoadFailure()
                || recovered->GetBoard()->IsLoadRestoreActive()
                || recovered->GetBoard()->GetState() != BoardState::CHOOSE_CARD) {
                Fail("reload_level_snapshot: failed scene was not discarded");
                return false;
            }
            Log("expected load rejection and clean scene recovery: " + loadError);
        }
        if (FileManager::LoadFileAsString(path) != sourceBytes) {
            Fail("reload_level_snapshot: source snapshot was modified");
            return false;
        }
		GameScene* newScene = CurrentGameScene();
		if (!newScene || !newScene->GetBoard() || !newScene->GetCardSlotManager()
			|| newScene->GetBoard()->mLevel != level) {
			Fail("reload_level_snapshot: 新 GameScene 未确认加载同一关卡");
			return false;
		}
		Log("snapshot reloaded into fresh GameScene: " + path);
		return true;
	}
	if (op == "shader_gallery") {
		Scene* scene = SceneManager::GetInstance().GetCurrentScene();
		if (!scene) { Fail("shader_gallery: scene missing"); return false; }
		if (!cmd.value("on", true)) {
			scene->UnregisterDrawCommand("ShaderGallery");
			return true;
		}
		const Texture* texture = ResourceManager::GetInstance().GetTexture(ResourceKeys::Textures::IMAGE_WALLNUT,false);
		if (!texture || !texture->renderTexture || texture->atlasPage) {
			Fail("shader_gallery: standalone IMAGE_WALLNUT missing"); return false;
		}
		const bool live = cmd.value("live", false);
		const float time = cmd.value("time", 1.8f);
		if (!std::isfinite(time) || time < 0 || time > 120) { Fail("shader_gallery: invalid time"); return false; }
		struct GalleryState {
			float seconds=0, impactAt=-100;
			glm::vec2 hit{.77f,.48f};
			Uint64 ticks=SDL_GetTicks64();
			bool paused=false, watching=false;
			std::mutex inputMutex;
			bool togglePause=false, restart=false, clicked=false;
			int clickX=0, clickY=0;
			~GalleryState() { if (watching) SDL_DelEventWatch(OnEvent,this); }
			/** 保留短按事件；SDL watch 可能跨线程，只在锁内记录，绘制线程消费。 */
			static int SDLCALL OnEvent(void* context,SDL_Event* event) {
				auto& self=*static_cast<GalleryState*>(context);
				if (event->type==SDL_KEYDOWN && !event->key.repeat) {
					std::lock_guard lock(self.inputMutex);
					if (event->key.keysym.sym==SDLK_SPACE) self.togglePause=!self.togglePause;
					if (event->key.keysym.sym==SDLK_r) self.restart=true;
				} else if (event->type==SDL_MOUSEBUTTONDOWN && event->button.button==SDL_BUTTON_LEFT) {
					std::lock_guard lock(self.inputMutex);
					self.clicked=true; self.clickX=event->button.x; self.clickY=event->button.y;
				}
				return 1;
			}
		};
		auto state = std::make_shared<GalleryState>();
		state->seconds = time;
		if (live) { SDL_AddEventWatch(GalleryState::OnEvent,state.get()); state->watching=true; }
		// 演示只挂在当前场景上，退出/换场自然释放。独立时钟允许交互信箱冻结玩法后继续观看。
		scene->RegisterDrawCommand("ShaderGallery", [texture,live,state](Graphics* g) {
			const Uint64 ticks = SDL_GetTicks64();
			const float elapsed = std::min(static_cast<float>(ticks-state->ticks)*.001f,.10f);
			state->ticks=ticks;
			if (live) {
				std::lock_guard lock(state->inputMutex);
				if (state->togglePause) state->paused=!state->paused;
				if (state->restart) { state->seconds=0; state->impactAt=-100; }
				if (!state->paused) state->seconds+=elapsed;
				const auto mouse=g->ScreenToLogical(static_cast<float>(state->clickX),static_cast<float>(state->clickY));
				if (state->clicked && mouse.x>=40 && mouse.x<=340 && mouse.y>=175 && mouse.y<=475) {
					state->hit=glm::vec2((mouse.x-40)/300,(mouse.y-175)/300);
					state->impactAt=state->seconds;
				}
				state->togglePause=state->restart=state->clicked=false;
			}
			const float t=state->seconds;
			const float frost=.5f-.5f*std::cos(t*.8f);
			const float dissolve=.5f-.5f*std::cos(t*1.05f);
			const float age=t-state->impactAt<2.4f ? t-state->impactAt : std::fmod(t,2.4f);
			const BlendMode previous=g->GetBlendMode();
			g->SetBlendMode(BlendMode::Alpha);
			g->FillRect(0,0,1100,600,glm::vec4(8,13,25,255));
			for (int y=112;y<560;y+=24) g->DrawLine(0,static_cast<float>(y),1100,static_cast<float>(y),glm::vec4(25,40,62,70));
			const auto& font=ResourceKeys::Fonts::FONT_FZCQ;
			g->DrawText("材质实验室",font,34,glm::vec4(235,243,248,255),30,24);
			g->DrawText("同一张坚果图片，三种不同的超能力。",font,16,glm::vec4(141,161,184,255),34,76);
			g->DrawText("原始素材",font,12,glm::vec4(141,161,184,255),950,37);
			g->DrawTexture(texture,1015,18,60,55);
			const char* titles[]{"01 · 能量护盾","02 · 冰晶蔓延","03 · 燃烧溶解"};
			const char* notes[]{"冲击涟漪沿命中点扩散","冰晶覆盖，随后缓慢融化","燃尽，再从余烬中重组"};
			const glm::vec4 accents[]{glm::vec4(74,231,238,255),glm::vec4(144,204,255,255),glm::vec4(255,151,73,255)};
			const float progress[]{1.0f,frost,dissolve};
			for (int i=0;i<3;++i) {
				const float x=25.0f+i*355.0f;
				g->FillRect(x,126,330,402,glm::vec4(13,23,39,255));
				g->DrawRect(x+.5f,126.5f,329,401,glm::vec4(48,66,89,255));
				g->FillRect(x,126,330,3,accents[i]);
				g->DrawText(titles[i],font,20,accents[i],x+20,144);
				const glm::vec4 parameters(i==0 ? 1.0f : progress[i],state->hit.x,state->hit.y,age);
				if (!g->DrawShaderPreview(texture,static_cast<Graphics::ShaderPreviewEffect>(i),x+15,175,300,300,t,parameters))
					TestDriver::GetInstance().OnRenderFailure("shader_gallery: material submit failed");
				g->DrawText(notes[i],font,14,glm::vec4(171,188,207,255),x+20,476);
				g->FillRect(x+20,507,290,3,glm::vec4(39,53,73,255));
				g->FillRect(x+20,507,290*progress[i],3,accents[i]);
			}
			g->DrawText(live ? "点击左侧护盾触发冲击  ·  空格暂停 / 继续  ·  R 重播" : "固定时刻预览",font,15,
				glm::vec4(151,173,197,255),32,559);
			g->DrawText(state->paused ? "已暂停" : "仅视觉演示",font,14,glm::vec4(103,129,156,255),960,559);
			g->SetBlendMode(previous);
		}, LAYER_UI + 500);
		return true;
	}
	if (op == "rectangle_aa_probe") {
		Scene* scene = SceneManager::GetInstance().GetCurrentScene();
		if (!scene) { Fail("rectangle_aa_probe: scene missing"); return false; }
		if (!cmd.value("on", true)) {
			scene->UnregisterDrawCommand("RectangleAAProbe");
			return true;
		}
		const bool cameraOffset = cmd.value("cameraOffset", false);
		// 左右列验证串行/worker；单独偏移相机可抓出只按对象坐标判断像素对齐的问题。
		scene->RegisterDrawCommand("RectangleAAProbe", [cameraOffset](Graphics* g) {
			const auto savedBlend = g->GetBlendMode();
			const auto camera = g->GetCameraPosition();
			g->SetBlendMode(BlendMode::Alpha);
			g->FillRect(0,0,1100,600,glm::vec4(0,0,0,255));
			g->FlushBatch();
			if (cameraOffset) g->SetCameraPosition(camera.x-.25f,camera.y-.5f);
			const auto column = [g](float x) {
				const glm::vec4 white(255), translucent(255,255,255,128);
				g->PushTransform();
				g->Translate(x,80);
				g->FillRect(20,20,60,40,white);
				g->FillRect(120.25f,20.25f,60,40,white);
				g->FillRect(220.25f,20.25f,60,40,translucent);
				g->FillRect(320.25f,20.25f,.35f,.6f,white);
				g->DrawRect(20.5f,100.5f,60,40,translucent);
				g->DrawRect(120.25f,100.25f,60,40,translucent);
				g->DrawRect(220.25f,100.25f,.5f,30,translucent);
				g->FillRect(320,100,0,40,white);
				g->DrawRect(340,100,40,0,white);
				g->PushTransform();
				g->Translate(70,230);
				g->Rotate(25);
				g->FillRect(-30,-20,60,40,glm::vec4(60,180,255,128));
				g->DrawRect(-45,-35,90,70,translucent);
				g->PopTransform();
				glm::mat4 skew(1.0f);
				skew[1][0] = .45f;
				g->PushTransform();
				g->Translate(210,230);
				g->PushTransform(skew);
				g->Scale(-1.4f,.7f);
				g->FillRect(-20,-20,40,40,glm::vec4(220,100,40,128));
				g->DrawRect(-35,-35,70,70,translucent);
				g->PopTransform();
				g->PopTransform();
				g->PushClipRect(static_cast<int>(x+295),280,30,60);
				g->FillRect(285.25f,190.25f,50,80,white);
				g->PopClipRect();
				g->FillRect(80,330,-60,-30,white);
				g->DrawRect(180.5f,330.5f,-60,-30,translucent);
				for (int i=0;i<4;++i) {
					const BlendMode modes[]{BlendMode::Alpha,BlendMode::Add,BlendMode::WashedOut,BlendMode::LessWashedOut};
					g->SetBlendMode(modes[i]);
					g->FillRect(20.25f+i*85,395.25f,50,35,glm::vec4(220,100,40,128));
					g->DrawRect(15.25f+i*85,390.25f,60,45,translucent);
				}
				g->SetBlendMode(BlendMode::Alpha);
				g->PopTransform();
			};
			column(90);
			const bool parallel = g->IsParallelDrawEnabled();
			if (parallel) { g->BeginParallelRecord(1); g->SetWorkerSlot(0); }
			column(610);
			if (parallel) { g->ClearWorkerSlot(); g->ReplayAndEndParallel(); }
			g->FlushBatch();
			if (cameraOffset) g->SetCameraPosition(camera.x,camera.y);
			g->SetBlendMode(savedBlend);
		}, LAYER_UI + 100);
		return true;
	}
	if (op == "preview_opacity_probe") {
		auto* scene = CurrentGameScene();
		if (!scene || !scene->GetBoard()) { Fail("preview_opacity_probe: board missing"); return false; }
		if (!cmd.value("on",true)) { scene->UnregisterDrawCommand("PreviewOpacityProbe"); return true; }
		auto zombie = GameAPP::GetInstance().InstantiateZombieFree(ZombieType::ZOMBIE_BUCKET,nullptr,0,0);
		zombie->PauseAnimation(); zombie->RemoveCollider(); zombie->RemoveShadow(); zombie->SetActive(false);
		auto* plant = scene->GetBoard()->CreatePlantingPreview(PlantType::PLANT_PEASHOOTER);
		if (!plant) { Fail("preview_opacity_probe: plant missing"); return false; }
		plant->SetActive(false);
		auto* pumpkin = scene->GetBoard()->CreatePlantingPreview(PlantType::PLANT_PUMPKINSHELL);
		if (!pumpkin) { Fail("preview_opacity_probe: pumpkin missing"); return false; }
		pumpkin->SetActive(false);
		pumpkin->SetAnimationScale(.8f);
		auto body = zombie->GetAnimatorInternal();
		auto pea = plant->GetAnimatorInternal();
		// 同一冻结姿态：左列不透明，中列串行半透明，右列 worker 半透明。
		// 植物保留 GOM 宿主，附加头的 weak Animator 生命周期与真实预览一致。
		scene->RegisterDrawCommand("PreviewOpacityProbe",[body,pea,pumpkin](Graphics* g) {
			const auto previousBlend = g->GetBlendMode();
			g->SetBlendMode(BlendMode::Alpha);
			g->FillRect(0,80,1100,490,{40,70,110,255});
			const auto drawColumn = [&](float x,float opacity) {
				body->SetCompositeOpacity(opacity); pea->SetCompositeOpacity(opacity);
				body->Draw(g,x+50,100,.8f);
				pea->Draw(g,x+70,350,.8f);
				// 走实际植物 Draw，覆盖独立背片，不能只画根 Animator 而漏掉组合边界。
				pumpkin->SetPosition(Vector(x+170,460));
				pumpkin->GetAnimatorInternal()->SetCompositeOpacity(opacity);
				pumpkin->Draw(g);
				// 不同材质在非单位变换内合成，核对遮挡与最终坐标不能再次变换。
				g->PushTransform(); g->Translate(x,495);
				if(opacity<1) g->BeginOpacityGroup(opacity);
				g->FillRect(0,0,70,45,{210,50,30,255});
				g->FillRect(30,10,70,45,{30,210,70,255});
				if(opacity<1) g->EndOpacityGroup();
				g->PopTransform();
			};
			drawColumn(120,1); drawColumn(440,.5f);
			const bool parallel = g->IsParallelDrawEnabled();
			if(parallel) { g->BeginParallelRecord(1); g->SetWorkerSlot(0); }
			drawColumn(760,.5f);
			if(parallel) { g->ClearWorkerSlot(); g->ReplayAndEndParallel(); }
			g->SetBlendMode(previousBlend);
		},LAYER_UI+500);
		return true;
	}
	if (op == "primitive_aa_probe") {
		Scene* scene = SceneManager::GetInstance().GetCurrentScene();
		if (!scene) { Fail("primitive_aa_probe: scene missing"); return false; }
		if (!cmd.value("on", true)) {
			scene->UnregisterDrawCommand("PrimitiveAAProbe");
			return true;
		}
		// 同一组调用分别经串行和 worker 提交，覆盖小圆、奇数旧分段数、仿射变换和裁剪。
		scene->RegisterDrawCommand("PrimitiveAAProbe", [](Graphics* g) {
			const auto savedBlend = g->GetBlendMode();
			g->SetBlendMode(BlendMode::Alpha);
			g->FillRect(0, 0, 1100, 600, glm::vec4(0, 0, 0, 255));
			const auto column = [g](float x) {
				const glm::vec4 white(255);
				g->PushTransform();
				g->Translate(x, 80);
				const float centers[]{20,65,135,250};
				const float radii[]{3,8,20,45};
				for (int i=0;i<4;++i) {
					g->DrawCircle(centers[i],50,radii[i],white,7);
					g->FillCircle(centers[i],150,radii[i],white,7);
				}
				g->FillCircle(330,150,.35f,white);
				g->FillCircle(350,150,.8f,white);
				g->DrawLine(10,220,340,220,white);
				g->DrawLine(10,240,340,270,white);
				g->DrawLine(10,285,65,320,white);
				g->DrawLine(90,285,90,325,white);
				g->DrawLine(110,285,110,285,white); // 零长度应安全跳过。
				g->PushTransform();
				g->Translate(195,335);
				g->Rotate(25);
				g->Scale(-1.6f,.6f);
				g->DrawCircle(0,0,35,white);
				g->FillCircle(0,0,22,glm::vec4(60,180,255,128));
				g->PopTransform();
				g->PushClipRect(static_cast<int>(x+295),390,30,50);
				g->FillCircle(310,335,35,white);
				g->PopClipRect();
				for (int i=0;i<4;++i) {
					const BlendMode modes[]{BlendMode::Alpha,BlendMode::Add,BlendMode::WashedOut,BlendMode::LessWashedOut};
					g->SetBlendMode(modes[i]);
					g->FillCircle(35+i*85.0f,435,24,glm::vec4(220,100,40,128));
					g->DrawCircle(35+i*85.0f,435,30,white);
					g->DrawLine(10+i*85.0f,445,60+i*85.0f,420,white);
				}
				g->SetBlendMode(BlendMode::Alpha);
				g->PopTransform();
			};
			column(90);
			const bool parallel = g->IsParallelDrawEnabled();
			if (parallel) { g->BeginParallelRecord(1); g->SetWorkerSlot(0); }
			column(610);
			if (parallel) { g->ClearWorkerSlot(); g->ReplayAndEndParallel(); }
			g->SetBlendMode(savedBlend);
		}, LAYER_UI + 100);
		return true;
	}
	if (op == "mixed_geometry_order_probe") {
		Scene* scene = SceneManager::GetInstance().GetCurrentScene();
		if (!scene) { Fail("mixed_geometry_order_probe: scene 为空"); return false; }
		if (!cmd.value("on", true)) {
			scene->UnregisterDrawCommand("MixedGeometryOrderProbe");
			return true;
		}
		const Texture* texture = ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PROJECTILEPEA, false);
		if (!texture) { Fail("mixed_geometry_order_probe: pea texture 缺失"); return false; }
		// 左列串行作为参照，右列把相同调用放入一个 worker 切片，固定两条队列的交错。
		scene->RegisterDrawCommand("MixedGeometryOrderProbe", [texture](Graphics* g) {
			const BlendMode savedBlend = g->GetBlendMode();
			g->SetBlendMode(BlendMode::Alpha);
			g->FillRect(100.0f, 120.0f, 900.0f, 400.0f, glm::vec4(32, 32, 32, 255));
			const auto drawColumn = [g, texture](float x) {
				for (int row = 0; row < 3; ++row) {
					const float y = 140.0f + row * 120.0f;
					const auto sprite = [g, texture, y](float spriteX) {
						if (g->IsInstancePathEnabled()) {
							g->DrawTextureInstanced(texture, spriteX, y, 100.0f, 100.0f);
						}
						else g->DrawTexture(texture, spriteX, y, 100.0f, 100.0f);
					};
					sprite(x);
					// 中行模拟发光产生的分段；首/末行分别验证无发光和发光结束后的顺序。
					if (row == 1) {
						g->SetBlendMode(BlendMode::Add);
						g->FillRect(x + 220.0f, y, 10.0f, 10.0f, glm::vec4(80, 80, 80, 255));
						g->SetBlendMode(BlendMode::Alpha);
					}
					g->FillRect(x + 20.0f, y + 20.0f, 100.0f, 60.0f, glm::vec4(230, 30, 80, 255));
					sprite(x + 80.0f);
					g->FillCircle(x + 130.0f, y + 50.0f, 20.0f, glm::vec4(30, 100, 240, 255));
				}
				};
			drawColumn(160.0f);
			const bool parallel = g->IsParallelDrawEnabled();
			if (parallel) {
				g->BeginParallelRecord(1);
				g->SetWorkerSlot(0);
			}
			drawColumn(640.0f);
			if (parallel) {
				g->ClearWorkerSlot();
				g->ReplayAndEndParallel();
			}
			g->SetBlendMode(savedBlend);
		}, LAYER_UI + 100);
		return true;
	}
	if (op == "glyph_atlas_rebuild_probe") {
		Scene* scene = SceneManager::GetInstance().GetCurrentScene();
		if (!scene) { Fail("glyph_atlas_rebuild_probe: scene 为空"); return false; }
		if (!cmd.value("on", true)) {
			scene->UnregisterDrawCommand("GlyphAtlasRebuildProbe");
			return true;
		}
		// Update 阶段清缓存；下一条 screenshot 必须紧接本命令，捕获首次扩图的同一帧。
		GameAPP::GetInstance().GetGraphics().ClearTextCache();
		scene->RegisterDrawCommand("GlyphAtlasRebuildProbe", [](Graphics* g) {
			// 左列依次引入新数字，右列用完整图集重画同串，供截图逐像素比较。
			const BlendMode savedBlend = g->GetBlendMode();
			g->SetBlendMode(BlendMode::Alpha);
			g->FillRect(100.0f, 140.0f, 900.0f, 300.0f, glm::vec4(48, 48, 48, 255));
			const char* labels[] = { "300/300", "299/300", "187/300", "654/300" };
			for (int column = 0; column < 2; ++column) {
				for (int row = 0; row < 4; ++row) {
					const float x = 140.0f + column * 480.0f;
					const float y = 170.0f + row * 60.0f;
					g->SetBlendMode(BlendMode::Add);
					g->FillRect(x + 270.0f, y, 12.0f, 12.0f, glm::vec4(80, 80, 80, 255));
					g->DrawGlyphRun(labels[row], ResourceKeys::Fonts::FONT_FZCQ, 37,
						glm::vec4(0, 255, 0, 255), x, y);
				}
			}
			g->SetBlendMode(savedBlend);
		}, LAYER_UI + 100);
		return true;
	}
	if (op == "screenshot") {
		const std::string name = cmd.value("name", "shot.png");
		auto* renderer = GameAPP::GetInstance().GetCaptureBackend();
		if (!renderer) { Fail("screenshot: renderer 为空"); return false; }
		if (mCaptureTicket == 0) {
			mCaptureTicket = renderer->RequestCapture(mOutDir + "/" + name);
			if (renderer->GetCaptureStatus(mCaptureTicket) == pvz::CaptureStatus::Failed) {
				Fail("screenshot: " + renderer->GetCaptureError(mCaptureTicket));
				return false;
			}
			// 本帧到此为止并保持当前命令；EndFrame 才能回读、写 PNG 并发布 ticket 完成。
			mBreakFrame = true;
			return false;
		}

		const auto status = renderer->GetCaptureStatus(mCaptureTicket);
		if (status == pvz::CaptureStatus::Pending) return false;
		if (status == pvz::CaptureStatus::Failed || status == pvz::CaptureStatus::Unknown) {
			Fail("screenshot: " + renderer->GetCaptureError(mCaptureTicket));
			return false;
		}
		const auto path = Utf8::ToPath(mOutDir + "/" + name);
		if (!IsNonEmptyRegularFile(path)) {
			Fail("screenshot: 渲染器报告成功，但 PNG 不存在或为空");
			return false;
		}
		Log("capture ticket " + std::to_string(mCaptureTicket)
			+ " persisted: " + Utf8::ToString(path.u8string()));
		if (mInteractiveReady) mInteractiveResults.push_back({
			{"op", "screenshot"}, {"ok", true}, {"reason", ""}, {"path", Utf8::ToString(path.u8string())} });
		return true;
	}
	if (op == "dump_state") {
		nlohmann::json out;
		if (!BuildStateJson("dump_state", out)) return false;
		const std::string name = cmd.value("name", "state.json");
		std::ofstream of(mOutDir + "/" + name, std::ios::trunc);
		if (!of) { Fail("dump_state: 无法写 " + name); return false; }
		try {
			of << out.dump(2);
		}
		catch (const std::exception& e) {
			Fail("dump_state: JSON 序列化失败: " + std::string(e.what()));
			return false;
		}
		return true;
	}
	if (op == "assert_state") {
		// { "op":"assert_state", "path":"perks.stacks.PLANT_DAMAGE_UP", "equals":2 }
		// path 点分嵌套，纯数字段视为数组下标（如 "zombies.0.mindControlled"）；
		// equals 与实际值用 nlohmann::json operator== 严格比对，不匹配 Fail → exit 1。
		nlohmann::json state;
		if (!BuildStateJson("assert_state", state)) return false;
		const std::string path = cmd.value("path", "");
		if (path.empty()) { Fail("assert_state: 缺少 path"); return false; }
		const bool hasEquals = cmd.contains("equals");
		const bool hasAtLeast = cmd.contains("atLeast");
		const bool hasAtMost = cmd.contains("atMost");
		if (!hasEquals && !hasAtLeast && !hasAtMost) {
			Fail("assert_state: 缺少 equals/atLeast/atMost (path=" + path + ")");
			return false;
		}

		const nlohmann::json* cur = &state;
		size_t begin = 0;
		while (begin <= path.size()) {
			const size_t dot = path.find('.', begin);
			const std::string seg = path.substr(begin, dot == std::string::npos ? std::string::npos : dot - begin);
			if (cur->is_array() && !seg.empty()
				&& seg.find_first_not_of("0123456789") == std::string::npos) {
				const size_t idx = static_cast<size_t>(std::stoul(seg));
				if (idx >= cur->size()) {
					Fail("assert_state: 下标越界 \"" + seg + "\" (path=" + path
						+ ", size=" + std::to_string(cur->size()) + ")");
					return false;
				}
				cur = &(*cur)[idx];
			}
			else if (cur->is_object() && cur->contains(seg)) {
				cur = &(*cur)[seg];
			}
			else {
				Fail("assert_state: path 段不存在 \"" + seg + "\" (path=" + path + ")");
				return false;
			}
			if (dot == std::string::npos) break;
			begin = dot + 1;
		}

		if (hasEquals) {
			const nlohmann::json& expected = cmd["equals"];
			if (*cur != expected) {
				Fail("assert_state: 断言失败 path=" + path
					+ " 期望=" + expected.dump() + " 实际=" + cur->dump());
				return false;
			}
			Log("assert_state OK: " + path + " == " + expected.dump());
		}
		if (hasAtLeast || hasAtMost) {
			if (!cur->is_number()
				|| (hasAtLeast && !cmd["atLeast"].is_number())
				|| (hasAtMost && !cmd["atMost"].is_number())) {
				Fail("assert_state: atLeast/atMost 只支持数值 (path=" + path + ")");
				return false;
			}
			const double actual = cur->get<double>();
			if (hasAtLeast && actual < cmd["atLeast"].get<double>()) {
				Fail("assert_state: 断言失败 path=" + path + " 实际=" + cur->dump()
					+ " 小于下限=" + cmd["atLeast"].dump());
				return false;
			}
			if (hasAtMost && actual > cmd["atMost"].get<double>()) {
				Fail("assert_state: 断言失败 path=" + path + " 实际=" + cur->dump()
					+ " 大于上限=" + cmd["atMost"].dump());
				return false;
			}
			Log("assert_state OK: " + path + " in numeric bounds");
		}
		return true;
	}
	if (op == "quit") {
		// 关闭专项必须在真实任务尚未完成时退出，不能把“结果等领取”冒充计算中关闭。
		if (cmd.value("requireCommanderComputing",false)) {
			const auto* scene=CurrentGameScene();
			const auto* board=scene ? scene->GetBoard() : nullptr;
			if (!board || !board->mColdStoragePlanner || !board->mColdStoragePlanner->Computing()) {
				Fail("quit: 指挥官已经算完或没有后台任务"); return false;
			}
			Log("quit with unfinished commander computation; normal shutdown will join both workers");
		}
		Log("done cmd#" + std::to_string(mIndex) + " (quit)");
		Finish();
		return false;   // Finish 已停机，不再推进
	}

	if (op == "key") {
		const std::string name = cmd.value("name", "");
		auto it = kKeyNames.find(name);
		if (it == kKeyNames.end()) { Fail("未知按键名: " + name); return false; }
		const SDL_Keycode key = it->second;
		const std::string action = cmd.value("action", "press");

		auto pushKey = [&](Uint32 type) {
			SDL_Event ev{};
			ev.type = type;
			ev.key.keysym.sym = key;
			SDL_PushEvent(&ev);
		};

		if (action == "down") { pushKey(SDL_KEYDOWN); return true; }
		if (action == "up")   { pushKey(SDL_KEYUP);   return true; }
		if (action == "press") {
			// 跨帧：down 帧推 KEYDOWN（下一帧 poll 置 PRESSED，场景读到按下沿），
			// 下一帧推 KEYUP（再下一帧 poll 置 RELEASED）。mInputPhase=0 即"下帧收尾"。
			if (mInputPhase < 0) { pushKey(SDL_KEYDOWN); mInputPhase = 0; return false; }
			pushKey(SDL_KEYUP);
			return true;
		}
		Fail("未知 key action: " + action);
		return false;
	}

	if (op == "move_mouse") {
		float x = cmd.value("x", 0.0f), y = cmd.value("y", 0.0f);
		if (cmd.value("target", "") == "workshop_cell") {
			auto* scene = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
			const int row = cmd.value("row", -1), column = cmd.value("column", -1);
			if (!scene || !scene->IsCellVisible(row, column)) { Fail("move_mouse: 工坊格子不可见"); return false; }
			const auto center = scene->CellScreenCenter(row, column); x = center.x; y = center.y;
		} else if (!cmd.contains("x") || !cmd.contains("y")) { Fail("move_mouse 缺 x/y 字段"); return false; }

		SDL_Event move{};
		move.type = SDL_MOUSEMOTION;
		move.motion.x = static_cast<Sint32>(x);
		move.motion.y = static_cast<Sint32>(y);
		SDL_PushEvent(&move);
		// 悬停验收可逐帧钉住目标；仍由正式鼠标事件和 tooltip 的真实延时决定显示。
		const int holdFrames = cmd.value("hold_frames", 0);
		if (holdFrames > 0) {
			if (mInputPhase < 0) mInputPhase = holdFrames;
			return --mInputPhase <= 0;
		}
		return true;
	}

	// 同组触点在同一次 poll 消费，覆盖两帧之间完成的轻点、折返和捏合。
	if (op == "touch") {
		auto& app = GameAPP::GetInstance();
		auto* window = app.GetWindow();
		int width = 0, height = 0;
		SDL_GetWindowSizeInPixels(window, &width, &height);
		if (width <= 0 || height <= 0 || !cmd.at("events").is_array()) { Fail("touch: 无效窗口或触点列表"); return false; }
		const auto offset = app.GetGraphics().GetLetterboxOffset();
		const float scale = app.GetGraphics().GetLetterboxScale();
		for (const auto& touch : cmd.at("events")) {
			const auto action = touch.at("action").get<std::string>();
			SDL_Event ev{};
			if (action == "down") ev.type = SDL_FINGERDOWN;
			else if (action == "move") ev.type = SDL_FINGERMOTION;
			else if (action == "up") ev.type = SDL_FINGERUP;
			else { Fail("touch: 未知触点动作"); return false; }
			ev.tfinger.windowID = SDL_GetWindowID(window);
			ev.tfinger.touchId = 1; ev.tfinger.fingerId = touch.value("id", 1);
			ev.tfinger.x = (touch.at("x").get<float>() * scale + offset.x) / width;
			ev.tfinger.y = (touch.at("y").get<float>() * scale + offset.y) / height;
			SDL_PushEvent(&ev);
		}
		return true;
	}
	if (op == "mouse_wheel") {
		SDL_Event wheel{}; wheel.type = SDL_MOUSEWHEEL;
		wheel.wheel.y = cmd.value("value", 0); SDL_PushEvent(&wheel); return true;
	}
	if (op == "mouse_button") {
		const auto found = kMouseButtonNames.find(cmd.value("button", "left"));
		const auto action = cmd.value("action", "");
		if (found == kMouseButtonNames.end() || (action != "down" && action != "up")) { Fail("mouse_button: 无效按钮或动作"); return false; }
		SDL_Event event{}; event.type = action == "down" ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
		event.button.button = found->second;
		const auto point = GameAPP::GetInstance().GetInputHandler().GetMousePosition();
		event.button.x = static_cast<Sint32>(point.x); event.button.y = static_cast<Sint32>(point.y);
		SDL_PushEvent(&event); return true;
	}

	if (op == "click") {
		float x = 0.0f, y = 0.0f;
		// "target":"trophy"：执行时从 Board 实时解析奖杯坐标（僵尸死亡位置受帧时序影响，
		// 静态写死坐标会漂移脱靶）；仍走下方 SDL_PushEvent 合成输入路径。
		const std::string target = cmd.value("target", "");
		if (target == "trophy") {
			GameScene* gs = CurrentGameScene();
			if (!gs || !gs->GetBoard()) { Fail("click target=trophy: 不在 GameScene 或 Board 为空"); return false; }
			auto trophy = gs->GetBoard()->mTrophy.lock();
			if (!trophy) { Fail("click target=trophy: 场上没有奖杯"); return false; }
			const Vector pos = trophy->GetPosition();
			x = pos.x;
			y = pos.y;
		}
		else if (target == "restore_last_cards") {
			GameScene* gs = CurrentGameScene();
			ChooseCardUI* ui = gs ? gs->GetChooseCardUI() : nullptr;
			auto button = ui ? ui->GetRestoreButton() : nullptr;
			if (!button || !button->IsEnabled()) {
				Fail("click target=restore_last_cards: 上次选卡按钮不存在或不可用");
				return false;
			}
			const Vector center = button->GetCenter();
			x = center.x;
			y = center.y;
		}
		else if (target == "choose_card_page"
			|| target == "imitater_previous_page" || target == "imitater_next_page") {
			GameScene* gs = CurrentGameScene();
			ChooseCardUI* ui = gs ? gs->GetChooseCardUI() : nullptr;
			auto button = ui ? (target == "imitater_previous_page"
				? ui->GetImitaterPreviousPageButton() : target == "imitater_next_page"
				? ui->GetImitaterNextPageButton() : ui->GetPageButton()) : nullptr;
			if (!button || !button->IsEnabled() || button->IsSkipDraw()) {
				Fail("click target=" + target + ": 选卡翻页按钮不存在或不可用");
				return false;
			}
			const Vector center = button->GetCenter();
			x = center.x;
			y = center.y;
		}
		else if (target == "message_box_button") {
			auto* scene = SceneManager::GetInstance().GetCurrentScene();
			auto box = scene ? scene->GetUIManager().GetTopActiveMessageBox() : nullptr;
			const int index = cmd.value("index", 0);
			auto button = box && index >= 0 ? box->GetButton(static_cast<size_t>(index)) : nullptr;
			if (!button || !button->IsEnabled()) {
				Fail("click target=message_box_button: 顶层弹窗按钮不存在或不可用");
				return false;
			}
			const Vector center = button->GetCenter();
			x = center.x;
			y = center.y;
		}
		else if (target == "plant_almanac_previous_page" || target == "plant_almanac_next_page") {
			auto* almanac = dynamic_cast<PlantAlmanacScene*>(
				SceneManager::GetInstance().GetCurrentScene());
			auto button = almanac ? (target == "plant_almanac_previous_page"
				? almanac->GetPreviousPageButton() : almanac->GetNextPageButton()) : nullptr;
			if (!button || !button->IsEnabled() || button->IsSkipDraw()) {
				Fail("click target=" + target + ": 植物图鉴翻页按钮不存在或不可用");
				return false;
			}
			const Vector center = button->GetCenter();
			x = center.x;
			y = center.y;
		}
		else if (target == "zombie_almanac_previous_page") {
			auto* almanac = dynamic_cast<ZombieAlmanacScene*>(
				SceneManager::GetInstance().GetCurrentScene());
			auto button = almanac ? almanac->GetPreviousPageButton() : nullptr;
			if (!button || !button->IsEnabled() || button->IsSkipDraw()) {
				Fail("click target=zombie_almanac_previous_page: 僵尸图鉴上一页按钮不存在或不可用");
				return false;
			}
			const Vector center = button->GetCenter();
			x = center.x;
			y = center.y;
		}
		else if (target == "zombie_almanac_next_page") {
			auto* almanac = dynamic_cast<ZombieAlmanacScene*>(
				SceneManager::GetInstance().GetCurrentScene());
			auto button = almanac ? almanac->GetNextPageButton() : nullptr;
			if (!button || !button->IsEnabled() || button->IsSkipDraw()) {
				Fail("click target=zombie_almanac_next_page: 僵尸图鉴下一页按钮不存在或不可用");
				return false;
			}
			const Vector center = button->GetCenter();
			x = center.x;
			y = center.y;
		}
		else if (target == "game_select_previous_page") {
			auto* selectScene = dynamic_cast<GameSelectScene*>(
				SceneManager::GetInstance().GetCurrentScene());
			auto button = selectScene ? selectScene->GetPreviousPageButton() : nullptr;
			if (!button || !button->IsEnabled() || button->IsSkipDraw()) {
				Fail("click target=game_select_previous_page: 关卡选择上一页按钮不存在或不可用");
				return false;
			}
			const Vector center = button->GetCenter();
			x = center.x;
			y = center.y;
		}
		else if (target == "game_select_next_page") {
			auto* selectScene = dynamic_cast<GameSelectScene*>(
				SceneManager::GetInstance().GetCurrentScene());
			auto button = selectScene ? selectScene->GetNextPageButton() : nullptr;
			if (!button || !button->IsEnabled() || button->IsSkipDraw()) {
				Fail("click target=game_select_next_page: 关卡选择下一页按钮不存在或不可用");
				return false;
			}
			const Vector center = button->GetCenter();
			x = center.x;
			y = center.y;
		}
		else if (target == "game_select_level") {
			auto* selectScene = dynamic_cast<GameSelectScene*>(
				SceneManager::GetInstance().GetCurrentScene());
			const int level = cmd.value("level", -1);
			auto button = selectScene ? selectScene->GetCardButton(level) : nullptr;
			if (!button || !button->IsEnabled() || button->IsSkipDraw()) {
				Fail("click target=game_select_level: 关卡未解锁、未创建或不在当前页: "
					+ std::to_string(level));
				return false;
			}
			const Vector center = button->GetCenter();
			x = center.x;
			y = center.y;
		}
		else if (target == "workshop_control") {
			auto* workshop = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
			auto button = workshop ? workshop->GetControlButton(cmd.value("control", "")) : nullptr;
			if (!button || !button->IsEnabled()) { Fail("click: 工坊按钮不可用"); return false; }
			const Vector center = button->GetCenter(); x = center.x; y = center.y;
		}
		else if (target == "workshop_cell" || target == "workshop_machine") {
			auto* scene = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
			if (!scene) { Fail("click: 不在工坊"); return false; }
			if (target == "workshop_cell") {
				const int row = cmd.value("row", -1), column = cmd.value("column", -1);
				if (!scene->IsCellVisible(row, column)) { Fail("click: 工坊格子不可见"); return false; }
				const auto center = scene->CellScreenCenter(row, column); x = center.x; y = center.y;
			} else {
				const auto button = scene->GetMachineButton(static_cast<Workshop::Machine>(cmd.value("type", 0)));
				if (!button || !button->IsEnabled()) { Fail("click: 工坊机器按钮不可用"); return false; }
				const auto center = button->GetCenter(); x = center.x; y = center.y;
			}
		}
		else if (target == "main_menu_survival" || target == "main_menu_minigames" || target == "main_menu_workshop") {
			auto* mainMenu = dynamic_cast<MainMenuScene*>(
				SceneManager::GetInstance().GetCurrentScene());
			auto button = mainMenu ? (target == "main_menu_workshop" ? mainMenu->GetWorkshopButton() : target == "main_menu_minigames"
				? mainMenu->GetMiniGamesButton() : mainMenu->GetSurvivalButton()) : nullptr;
			if (!button || !button->IsEnabled()) {
				Fail("click: 不在主菜单或指定模式入口不可用");
				return false;
			}
			const Vector center = button->GetCenter();
			x = center.x;
			y = center.y;
		}
		else if (target == "choose_card") {
			GameScene* gs = CurrentGameScene();
			ChooseCardUI* ui = gs ? gs->GetChooseCardUI() : nullptr;
			const std::string plantName = cmd.value("plantType", "");
			auto typeIt = kPlantNames.find(plantName);
			Card* card = ui && typeIt != kPlantNames.end()
				? ui->FindCardByType(typeIt->second) : nullptr;
			Transform* transform = card ? card->GetTransform() : nullptr;
			if (!card || !card->IsActive() || !transform) {
				Fail("click target=choose_card: 卡牌不存在、当前页不可见或未激活: "
					+ plantName);
				return false;
			}
			const Vector topLeft = transform->GetPosition();
			x = topLeft.x + CARD_WIDTH * 0.5f;
			y = topLeft.y + CARD_HEIGHT * 0.5f;
		}
		else if (!target.empty()) { Fail("未知 click target: " + target); return false; }
		else {
			// 显式查在：缺字段时不静默回落到 (0,0) 点击，分别精确报错
			if (!cmd.contains("x")) { Fail("click 缺 x 字段"); return false; }
			if (!cmd.contains("y")) { Fail("click 缺 y 字段"); return false; }
			x = cmd.value("x", 0.0f);
			y = cmd.value("y", 0.0f);
		}
		const std::string btnName = cmd.value("button", "left");
		auto bit = kMouseButtonNames.find(btnName);
		if (bit == kMouseButtonNames.end()) { Fail("未知鼠标按钮: " + btnName); return false; }
		const Uint8 button = bit->second;
		const int holdFrames = std::max(1, cmd.value("hold_frames", 1));
		// 可见测试被真实鼠标干扰时，按下后/释放前记录实际命中状态，区分布局错误与输入丢失。
		if (cmd.value("trace", false) && (mInputPhase == holdFrames || mInputPhase == 0)) {
			const auto mouse = GameAPP::GetInstance().GetInputHandler().GetMousePosition();
			Log("click trace phase=" + std::to_string(mInputPhase) + " mouse="
				+ std::to_string(mouse.x) + "," + std::to_string(mouse.y));
			if (auto* scene = SceneManager::GetInstance().GetCurrentScene()) {
				auto& ui = scene->GetUIManager();
				for (size_t i = 0; i < ui.GetButtonCount(); ++i) {
					const auto b = ui.GetButton(i);
					if (b && b->ContainsPoint(Vector(x, y)))
						Log("click trace button=" + std::to_string(i) + " pressed="
							+ std::to_string(b->IsPressed()) + " hovered=" + std::to_string(b->IsHovered()));
				}
			}
		}
		auto pushMouseMotion = [x, y]() {
			SDL_Event move{};
			move.type = SDL_MOUSEMOTION;
			move.motion.x = static_cast<Sint32>(x);
			move.motion.y = static_cast<Sint32>(y);
			SDL_PushEvent(&move);
		};

		// 跨帧状态机：保持与释放帧都重新钉住目标点，避免可见 AutoTest 期间真实鼠标事件
		// 把合成按下与释放拆到不同对象上；整条路径仍经过 SDL、Collider 与 Clickable。
		if (mInputPhase < 0) {
			pushMouseMotion(); // AutoTest 窗口 scale=1，逻辑坐标即屏幕像素

			SDL_Event down{};
			down.type = SDL_MOUSEBUTTONDOWN;
			down.button.button = button;
			down.button.x = static_cast<Sint32>(x);
			down.button.y = static_cast<Sint32>(y);
			SDL_PushEvent(&down);

			mInputPhase = holdFrames;
			return false;
		}
		if (mInputPhase > 0) {
			pushMouseMotion();
			--mInputPhase;
			return false;
		}

		pushMouseMotion();
		SDL_Event up{};
		up.type = SDL_MOUSEBUTTONUP;
		up.button.button = button;
		up.button.x = static_cast<Sint32>(x);
		up.button.y = static_cast<Sint32>(y);
		SDL_PushEvent(&up);
		return true;
	}

	Fail("未知命令 op=\"" + op + "\"");
	return false;
}

bool TestDriver::BuildStateJson(const std::string& opName, nlohmann::json& out)
{
	Scene* currentScene = SceneManager::GetInstance().GetCurrentScene();
	if (!currentScene) { Fail(opName + ": 当前 Scene 为空"); return false; }
	auto& gameApp = GameAPP::GetInstance();
	out["scene"] = currentScene->name;
	out["encounteredWorkshopElites"] = gameApp.mEncounteredWorkshopElites;
	out["activeMessageBoxCount"] = currentScene->GetUIManager().GetActiveMessageBoxCount();
	out["gameMessageBox"] = nullptr;
	if (auto messageBox = currentScene->GetUIManager().GetTopActiveMessageBox()) {
		const Vector position = messageBox->GetPosition();
		const Vector size = messageBox->GetSize();
		out["gameMessageBox"] = {
			{ "adaptiveStandardSkin", messageBox->UsesAdaptiveStandardSkin() },
			{ "message", messageBox->GetMessage() },
			{ "centerXInt", static_cast<int>(std::lround(position.x)) },
			{ "centerYInt", static_cast<int>(std::lround(position.y)) },
			{ "widthInt", static_cast<int>(std::lround(size.x)) },
			{ "heightInt", static_cast<int>(std::lround(size.y)) },
			{ "wrappedMessageLineCount", messageBox->GetWrappedMessageLineCount() },
		};
	}
	if (auto* workshop = dynamic_cast<WorkshopScene*>(currentScene)) {
		out["workshop"] = workshop->Inspect();
		return true;
	}
    bool watersidePairReady = ResourceManager::GetInstance().HasReanimation("HeavyDiverZombie")
        && ResourceManager::GetInstance().HasReanimation("AnchorLotus");
    for (const char* key : {"IMAGE_HEAVYDIVER_HELMET", "IMAGE_HEAVYDIVER_TANKS", "IMAGE_HEAVYDIVER_ANCHOR",
        "IMAGE_HEAVYDIVER_BODY", "IMAGE_ANCHORLOTUS", "IMAGE_ANCHORLOTUS_BODY", "IMAGE_ANCHORLOTUS_LEFTLEAF",
        "IMAGE_ANCHORLOTUS_RIGHTLEAF", "IMAGE_ANCHORLOTUS_ROOTS"})
        watersidePairReady = watersidePairReady && ResourceManager::GetInstance().GetTexture(key, false);
    out["watersidePairResourcesReady"] = watersidePairReady;
    bool pairFourReady = ResourceManager::GetInstance().HasReanimation("FloatSunflower")
        && ResourceManager::GetInstance().HasReanimation("LotusParasolZombie");
    for (const char* key : {"IMAGE_FLOATSUNFLOWER", "IMAGE_FLOATSUNFLOWER_LEAVES",
        "IMAGE_LOTUSPARASOL_INTACT", "IMAGE_LOTUSPARASOL_DAMAGED", "IMAGE_LOTUSPARASOL_BROKEN"})
        pairFourReady = pairFourReady && ResourceManager::GetInstance().GetTexture(key, false);
    out["watersideFourthResourcesReady"] = pairFourReady;
    bool engineeringShipReady = ResourceManager::GetInstance().HasReanimation("EngineeringShipZombie");
    for (const char* key : {"IMAGE_REANIM_ENGINEERING_SHIP_BODY", "IMAGE_REANIM_ENGINEERING_SHIP_CANNON",
        "IMAGE_REANIM_ENGINEERING_SHIP_CAPTAIN", "IMAGE_REANIM_ENGINEERING_SHIP_HATCH",
        "IMAGE_ENGINEERING_SHIP_BODY_DAMAGED", "IMAGE_ENGINEERING_SHIP_HATCH_LEFT", "IMAGE_ENGINEERING_SHIP_HATCH_RIGHT",
        "IMAGE_ENGINEERING_SHIP_WATERJET", "IMAGE_ENGINEERING_SHIP_SPLASH"})
        engineeringShipReady = engineeringShipReady && ResourceManager::GetInstance().GetTexture(key, false);
    out["engineeringShipResourcesReady"] = engineeringShipReady;
    out["engineeringShipCount"] = 0;
    out["engineeringShip"] = nullptr;
    out["lotusParasolCount"] = 0;
    out["lotusParasolActiveCount"] = 0;
    out["lotusParasolReflectedCount"] = 0;
    out["lotusParasolDurabilityOn2"] = 0;
    bool pairThreeReady = ResourceManager::GetInstance().HasReanimation("ThornLily")
        && ResourceManager::GetInstance().HasReanimation("SludgeZombie");
    for (const char* key : {"IMAGE_THORNLILY", "IMAGE_REANIM_THORNLILY_BODY", "IMAGE_SLUDGE_GEAR", "IMAGE_SLUDGE_SPLAT", "IMAGE_SLUDGE_PROJECTILE", "IMAGE_THORNLILY_ROOT"})
        pairThreeReady = pairThreeReady && ResourceManager::GetInstance().GetTexture(key, false);
    out["watersideThirdResourcesReady"] = pairThreeReady;
    bool pairTwoReady = ResourceManager::GetInstance().HasReanimation("LotusPult")
        && ResourceManager::GetInstance().HasReanimation("SalvageZombie");
    for (const char* key : {"IMAGE_LOTUSPULT", "IMAGE_LOTUSPULT_HEAD", "IMAGE_LOTUSPULT_CUP",
        "IMAGE_LOTUSPULT_SEED", "IMAGE_LOTUSPULT_CLUSTER", "IMAGE_LOTUSPULT_FLOATLEAF",
        "IMAGE_SALVAGE_HOOK", "IMAGE_SALVAGE_REEL", "IMAGE_SALVAGE_BUOY", "IMAGE_SALVAGE_HAT"})
        pairTwoReady = pairTwoReady && ResourceManager::GetInstance().GetTexture(key, false);
    out["watersidePairTwoResourcesReady"] = pairTwoReady;
    const auto& equipmentResources = ResourceManager::GetInstance();
    bool equipmentPolishReady = equipmentResources.HasReanimation("HeavyDiverZombie")
        && equipmentResources.HasReanimation("SalvageZombie")
        && equipmentResources.HasReanimation("PressureShooterHead")
        && equipmentResources.HasReanimation("ThermalSniperLauncher")
        && equipmentResources.HasReanimation("FloodMortarZombie");
    for (const char* key : {"IMAGE_HEAVYDIVER_HELMET", "IMAGE_HEAVYDIVER_TANKS", "IMAGE_HEAVYDIVER_ANCHOR",
        "IMAGE_HEAVYDIVER_CHAIN", "IMAGE_SALVAGE_HAT", "IMAGE_SALVAGE_REEL", "IMAGE_SALVAGE_HOOK",
        "IMAGE_SALVAGE_BUOY", "IMAGE_REANIM_PRESSURE_BARREL", "IMAGE_REANIM_PRESSURE_HELMET",
        "IMAGE_PRESSURE_TANK", "IMAGE_ZOMBIE_THERMAL_GOGGLES", "IMAGE_ZOMBIE_THERMAL_PACK",
        "IMAGE_REANIM_ZOMBIE_THERMAL_RIFLE", "IMAGE_FLOOD_MORTAR_PACK", "IMAGE_FLOOD_MORTAR_SHELL",
        "PARTICLE_EQUIPMENT_BUBBLE", "PARTICLE_EQUIPMENT_VAPOR", "PARTICLE_EQUIPMENT_EMBER",
        "PARTICLE_EQUIPMENT_FLASH", "PARTICLE_EQUIPMENT_SPLASH_A", "PARTICLE_EQUIPMENT_SPLASH_B",
        "PARTICLE_EQUIPMENT_SPLASH_C", "PARTICLE_HEAVYDIVERHEADOFF", "PARTICLE_HEAVYDIVERHEADOFF_RIGHT",
        "PARTICLE_SALVAGEHEADOFF", "PARTICLE_SALVAGEHEADOFF_RIGHT",
        "PARTICLE_THERMALSNIPERHEADOFF", "PARTICLE_THERMALSNIPERHEADOFF_RIGHT"})
        equipmentPolishReady = equipmentPolishReady && equipmentResources.GetTexture(key, false);
    out["zombieEquipmentPolishReady"] = equipmentPolishReady;
    bool lotusHitResources = ResourceManager::GetInstance().GetTexture("IMAGE_LOTUSPULT_SEED", false) != nullptr;
    for (const char* key : {"PARTICLE_PEA_SPLATS_PART_0", "PARTICLE_PEA_SPLATS_PART_1",
        "PARTICLE_PEA_SPLATS_PART_2", "PARTICLE_PEA_SPLATS_PART_3"})
        lotusHitResources = lotusHitResources && ResourceManager::GetInstance().GetTexture(key, false);
    out["lotusHitResourcesReady"] = lotusHitResources;
	out["adventureLevel"] = gameApp.GetAdventureProgress().level;
	out["firstAreaEntryChoiceMade"] = gameApp.GetAdventureProgress().firstAreaEntryChoiceMade;
	out["coldStorageEntryNoticeSeen"] = gameApp.mColdStorageEntryNoticeSeen;
	out["weatherStationEntryNoticeSeen"] = gameApp.mWeatherStationEntryNoticeSeen;
	// 奖励页和选关页同样需要验证发卡结果，不依赖正在运行的 Board。
	out["haveCardCount"] = static_cast<int>(gameApp.GetAdventureProgress().cards.size());
	out["haveCards"] = nlohmann::json::array();
	for (PlantType type : gameApp.GetAdventureProgress().cards)
		out["haveCards"].push_back(PlantTypeName(type));
	out["difficulty"] = gameApp.Difficulty;
	out["encounteredEliteDancer"] = gameApp.HasEncounteredEliteDancer();
	out["monteCarloAIEnabled"] = gameApp.mEnableMonteCarloAI;
	out["testAudio"] = {{"muted",mMuteAudio},
		{"masterPct",static_cast<int>(std::lround(AudioSystem::GetMasterVolume()*100))},
		{"soundPct",static_cast<int>(std::lround(AudioSystem::GetSoundVolume()*100))},
		{"musicPct",static_cast<int>(std::lround(AudioSystem::GetMusicVolume()*100))}};
	out["advancedPauseEnabled"] = gameApp.mAdvancedPauseEnabled;
	out["hxyModeEnabled"] = gameApp.mHxyModeEnabled;
	out["cursorType"] = CursorTypeName(
		CursorManager::GetInstance().GetCurrentCursorType());
	out["cursorHoverCount"] = CursorManager::GetInstance().GetHoverCount();
	out["openingTyphoonProtectionEnabled"] =
		gameApp.mOpeningTyphoonProtectionEnabled;
	out["typhoonWeatherEnabled"] = gameApp.mTyphoonWeatherEnabled;
	out["lastSelectedCards"] = gameApp.mLastSelectedCards;
	out["lastSelectedCardCount"] = static_cast<int>(gameApp.mLastSelectedCards.size());
	out["crazyDaveTutorialsSeen"] = gameApp.mCrazyDaveTutorialsSeen;
	out["crazyDaveResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_CRAZY_DAVE) },
		{ "requiredTextureCount", CrazyDaveDialog::GetRequiredTextureCount() },
		{ "loadedTextureCount", CrazyDaveDialog::GetLoadedRequiredTextureCount() },
		{ "requiredVoiceSoundCount", CrazyDaveDialog::GetRequiredVoiceSoundCount() },
		{ "loadedVoiceSoundCount", CrazyDaveDialog::GetLoadedRequiredVoiceSoundCount() },
	};
	out["dialogSkinResources"] = {
		{ "fontLoaded", ResourceManager::GetInstance().GetFont(ResourceKeys::Fonts::FONT_FZJT, 26) != nullptr },
		{ "requiredTextureCount", GameMessageBox::GetStandardSkinRequiredTextureCount() },
		{ "loadedTextureCount", GameMessageBox::GetLoadedStandardSkinTextureCount() },
	};
	out["adaptiveMusic"] = {
		{ "sceneGainPct", static_cast<int>(std::lround(AudioSystem::GetMusicSceneGain() * 100)) },
		{ "audibleOutput", AdaptiveMusicPlayer::GetInstance().HasAudibleOutput() },
		{ "volumePct", static_cast<int>(std::lround(AudioSystem::GetMusicVolume() * 100.0f)) },
		{ "playing", AudioSystem::IsAdaptiveMusicPlaying() },
		{ "currentTune", AudioSystem::GetAdaptiveMusicCurrentTune() },
		{ "preparedTune", AudioSystem::GetAdaptiveMusicPreparedTune() },
		{ "lastPlayStartedImmediately",
			AudioSystem::DidAdaptiveMusicLastPlayStartImmediately() },
		{ "lastPreparationMilliseconds",
			AudioSystem::GetAdaptiveMusicLastPreparationMilliseconds() },
		{ "lastPlayHandoffMicroseconds",
			AudioSystem::GetAdaptiveMusicLastPlayHandoffMicroseconds() },
	};
	out["cardClickSoundRequests"] = AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_CLICKSEED);
	out["cardFailedSoundRequests"] = AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_CLICKFAILED);
	out["dolphinAppearSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_DOLPHIN_APPEARS);
	out["dolphinBeforeJumpSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_DOLPHIN_BEFORE_JUMPING);
	out["plantWaterSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_PLANT_WATER);
	out["zombieEnteringWaterSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_ZOMBIE_ENTERING_WATER);
	out["poolTransitionSoundRequestCount"] =
		out["plantWaterSoundRequestCount"].get<int>()
		+ out["zombieEnteringWaterSoundRequestCount"].get<int>();
	out["poolSplashResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_POOL_SPLASH) },
		{ "soundsLoaded",
			ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_PLANT_WATER) != nullptr
			&& ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_ZOMBIE_ENTERING_WATER) != nullptr },
		{ "waterParticlePartsLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_WATERPARTICLE_PART_0, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_WATERPARTICLE_PART_1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_WATERPARTICLE_PART_2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_WATERPARTICLE_PART_3, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_WATERPARTICLE_PART_4, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_WATERPARTICLE_PART_5, false) != nullptr },
	};
    out["splatSoundRequests"]={
        {"splat",AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_PEABULLET_HIT_BODY1)},
        {"splat2",AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_PEABULLET_HIT_BODY2)},
        {"splat3",AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_PEABULLET_HIT_BODY3)}};
    out["pressureHitTexturesReady"]=true;
    for(const auto& group:std::array<std::pair<const char*,int>,2>{{{"PARTICLE_PRESSURE_SPLATS_PART_",4},{"PARTICLE_PRESSURE_PARTICLES_PART_",3}}}) {
        for(int i=0;i<group.second;++i) {
            if(!ResourceManager::GetInstance().GetTexture(std::string(group.first)+std::to_string(i),false))
                out["pressureHitTexturesReady"]=false;
        }
    }
	out["bonkSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BONK);
	out["softChewSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_ZOMBIE_EAT_SOFT);
	out["normalChewSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_ZOMBIE_EAT)
		+ AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_ZOMBIE_EAT2);
	out["jackLoopSoundPlaying"] =
		AudioSystem::IsLoopingSoundPlaying(ResourceKeys::Sounds::SOUND_JACKINTHEBOX);
	out["diggerLoopSoundPlaying"] =
		AudioSystem::IsLoopingSoundPlaying(ResourceKeys::Sounds::SOUND_DIGGER_ZOMBIE);
	out["diggerRiseSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_DIRT_RISE);
	out["diggerWakeupSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_WAKEUP);
	out["coffeeSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_COFFEE);
	out["plantWakeupSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_WAKEUP);
	out["sleepIndicatorResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_SLEEPING) },
		{ "textureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_Z, false) != nullptr },
	};
	out["coffeeBeanResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_COFFEEBEAN) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_COFFEEBEAN, false) != nullptr },
		{ "soundLoaded", ResourceManager::GetInstance().GetSound(
			ResourceKeys::Sounds::SOUND_COFFEE) != nullptr },
	};
	out["imitaterResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_IMITATER) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_IMITATER, false) != nullptr },
		{ "chooserFrameLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_SEEDCHOOSER_IMITATERADDON, false) != nullptr },
		{ "particlePartsLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_IMITATERCLOUDS, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_IMITATERPUFFS_PART_0, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_IMITATERPUFFS_PART_1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_IMITATERPUFFS_PART_2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_IMITATERPUFFS_PART_3, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_IMITATERPUFFS_PART_4, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_IMITATERPUFFS_PART_5, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_IMITATERPUFFS_PART_6, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_IMITATERPUFFS_PART_7, false) != nullptr },
	};
	out["garlicYuckSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_YUCK)
		+ AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_YUCK2);
	out["garlicResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_GARLIC) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_GARLIC, false) != nullptr },
		{ "damageBody2Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_GARLIC_BODY2, false) != nullptr },
		{ "damageBody3Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_GARLIC_BODY3, false) != nullptr },
		{ "grossoutFaceLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_HEAD_GROSSOUT, false) != nullptr },
		{ "yuckSoundsLoaded", ResourceManager::GetInstance().GetSound(
			ResourceKeys::Sounds::SOUND_YUCK) != nullptr
			&& ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_YUCK2) != nullptr },
	};
	out["umbrellaSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(
			ResourceKeys::Sounds::SOUND_SHOOTER_SHOOT2);
	out["umbrellaBoingSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BOING);
	out["umbrellaSplatSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(
			ResourceKeys::Sounds::SOUND_PEABULLET_HIT_BODY1);
	out["umbrellaResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_UMBRELLALEAF) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_UMBRELLALEAF, false) != nullptr },
		{ "partsLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_UMBRELLALEAF_BLINK1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_UMBRELLALEAF_BLINK2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_UMBRELLALEAF_BODY, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_UMBRELLALEAF_LEAF1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_UMBRELLALEAF_LEAF2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_UMBRELLALEAF_LEAF3, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_UMBRELLALEAF_LEAF4, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_UMBRELLALEAF_LEAF5, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_UMBRELLALEAF_LEAF6, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_UMBRELLALEAF_LEAF7, false) != nullptr },
		{ "soundsLoaded",
			ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_SHOOTER_SHOOT2) != nullptr
			&& ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_BOING) != nullptr
			&& ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_PEABULLET_HIT_BODY1) != nullptr },
		{ "basketballTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_CATAPULT_BASKETBALL,
			false) != nullptr },
	};
	out["marigoldResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_MARIGOLD) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_MARIGOLD, false) != nullptr },
		{ "partsLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_MARIGOLD_BLINK1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_MARIGOLD_BLINK2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_MARIGOLD_EYEBROW1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_MARIGOLD_EYEBROW2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_MARIGOLD_HEAD, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_MARIGOLD_MOUTH, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_MARIGOLD_PETALS, false) != nullptr },
	};
	out["pogoSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_POGO_ZOMBIE);
	out["bungeeScreamSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BUNGEE_SCREAM)
		+ AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BUNGEE_SCREAM2)
		+ AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BUNGEE_SCREAM3);
	out["bungeeGrassstepSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_GRASSSTEP);
	out["magnetSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_MAGNETSHROOM);
	out["magnetResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_MAGNETSHROOM) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_MAGNETSHROOM, false) != nullptr },
		{ "soundLoaded", ResourceManager::GetInstance().GetSound(
			ResourceKeys::Sounds::SOUND_MAGNETSHROOM) != nullptr },
		{ "bucketLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_BUCKET1, false) != nullptr },
		{ "fastBucketLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_FASTZOMBIE_BUCKET1, false) != nullptr },
		{ "footballHelmetLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_FOOTBALL_HELMET, false) != nullptr },
		{ "pinkFootballHelmetLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_PINKFOOTBALL_HELMET, false) != nullptr },
		{ "doorLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_SCREENDOOR1, false) != nullptr },
		{ "reinforcedDoorLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_REINFORCED_SCREENDOOR1, false) != nullptr },
		{ "pogoLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_POGO_STICK, false) != nullptr },
		{ "jackBoxLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_JACKBOX_BOX, false) != nullptr },
		{ "eliteJackBoxLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_ELITEJACKBOX_BOX, false) != nullptr },
		{ "diggerPickaxeLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_DIGGER_PICKAXE, false) != nullptr },
	};
	out["goldMagnetResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_GOLDMAGNET) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_GOLDMAGNET, false) != nullptr },
		{ "stemLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_GOLDMAGNET_STEM", false) != nullptr },
		{ "headLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_GOLDMAGNET_HEAD1", false) != nullptr },
	};
	out["groundingShroomResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_GROUNDINGSHROOM) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_GROUNDINGSHROOM, false) != nullptr },
		{ "idlePoseLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_GROUNDINGSHROOM_IDLE", false) != nullptr },
		{ "shockPoseLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_GROUNDINGSHROOM_SHOCK", false) != nullptr },
	};
	out["bobsledTeamResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_BOBSLED_TEAM_ZOMBIE) },
		{ "insideLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_BOBSLED_INSIDE, false) != nullptr },
		{ "vehicleTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_BOBSLED1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_BOBSLED2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_BOBSLED3, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_BOBSLED4, false) != nullptr },
		{ "brokenArmLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_BOBSLED_OUTERARM_UPPER2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_BOBSLED_OUTERARM_HAND, false) != nullptr },
		{ "headParticleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIE_BOBSLEDHEAD, false) != nullptr },
		{ "impactParticleTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				"PARTICLE_SNOWPEA_SPLATS_PART_0", false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				"PARTICLE_SNOWPEA_PARTICLES_PART_0", false) != nullptr },
	};
	const Vector bobsledOffset = GameDataManager::GetInstance().GetZombieOffset(
		ZombieType::ZOMBIE_BOBSLED_TEAM);
	out["bobsledTeamGameData"] = {
		{ "weight", GameDataManager::GetInstance().GetZombieWeight(
			ZombieType::ZOMBIE_BOBSLED_TEAM) },
		{ "appearWave", GameDataManager::GetInstance().GetZombieAppearWave(
			ZombieType::ZOMBIE_BOBSLED_TEAM) },
		{ "survivalRound", GameDataManager::GetInstance().GetZombieSurvivalRound(
			ZombieType::ZOMBIE_BOBSLED_TEAM) },
		{ "offsetXInt", static_cast<int>(std::lround(bobsledOffset.x)) },
		{ "offsetYInt", static_cast<int>(std::lround(bobsledOffset.y)) },
	};
	out["iceWallEngineerResources"] = {
		{ "coneReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_CONE_ZOMBIE) },
		{ "bodyTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ICEWALL_ENGINEER_BODY, false) != nullptr },
		{ "toolStrapTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ICEWALL_ENGINEER_TOOLSTRAP, false) != nullptr },
		{ "hatTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_ICEWALL_ENGINEER_HAT1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_ICEWALL_ENGINEER_HAT2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_ICEWALL_ENGINEER_HAT3, false) != nullptr },
		{ "wallTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ICE_WALL, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ICE_WALL_CRACKED1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ICE_WALL_CRACKED2, false) != nullptr },
		{ "particleTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			"PARTICLE_SNOWPEA_PARTICLES_PART_0", false) != nullptr },
	};
	const Vector iceWallEngineerOffset = GameDataManager::GetInstance().GetZombieOffset(
		ZombieType::ZOMBIE_ICE_WALL_ENGINEER);
	out["iceWallEngineerGameData"] = {
		{ "weight", GameDataManager::GetInstance().GetZombieWeight(
			ZombieType::ZOMBIE_ICE_WALL_ENGINEER) },
		{ "appearWave", GameDataManager::GetInstance().GetZombieAppearWave(
			ZombieType::ZOMBIE_ICE_WALL_ENGINEER) },
		{ "survivalRound", GameDataManager::GetInstance().GetZombieSurvivalRound(
			ZombieType::ZOMBIE_ICE_WALL_ENGINEER) },
		{ "offsetXInt", static_cast<int>(std::lround(iceWallEngineerOffset.x)) },
		{ "offsetYInt", static_cast<int>(std::lround(iceWallEngineerOffset.y)) },
	};
	out["iceCrackDrillResources"] = {
		{ "rigReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_ICE_CRACK_DRILL_RIG) },
		{ "helmetTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_ICECRACK_DRILL_HELMET1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_ICECRACK_DRILL_HELMET2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_ICECRACK_DRILL_HELMET3, false) != nullptr },
		{ "rigTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				"IMAGE_REANIM_ZOMBIE_ICECRACK_DRILL_RIG1_SPIN0", false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_ICECRACK_DRILL_RIG3_SPIN0, false) != nullptr },
		{ "riftTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ICECRACKDRILLRIFT, false) != nullptr },
		{ "particleTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				"PARTICLE_ICECRACKDRILLSHARDS_PART_0", false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				"PARTICLE_ICECRACKDRILLSHARDS_PART_3", false) != nullptr },
	};
	const Vector iceCrackDrillOffset = GameDataManager::GetInstance().GetZombieOffset(
		ZombieType::ZOMBIE_ICE_CRACK_DRILL);
	out["iceCrackDrillGameData"] = {
		{ "weight", GameDataManager::GetInstance().GetZombieWeight(
			ZombieType::ZOMBIE_ICE_CRACK_DRILL) },
		{ "appearWave", GameDataManager::GetInstance().GetZombieAppearWave(
			ZombieType::ZOMBIE_ICE_CRACK_DRILL) },
		{ "survivalRound", GameDataManager::GetInstance().GetZombieSurvivalRound(
			ZombieType::ZOMBIE_ICE_CRACK_DRILL) },
		{ "offsetXInt", static_cast<int>(std::lround(iceCrackDrillOffset.x)) },
		{ "offsetYInt", static_cast<int>(std::lround(iceCrackDrillOffset.y)) },
	};
	out["iceCrackDrillChargeSoundRequestCount"] = AudioSystem::GetSoundPlayRequestCount(
		ResourceKeys::Sounds::SOUND_ZAMBONI);
	out["iceCrackDrillRiftSoundRequestCount"] = AudioSystem::GetSoundPlayRequestCount(
		ResourceKeys::Sounds::SOUND_DIRT_RISE);
	out["iceCrackDrillRigDropSoundRequestCount"] = AudioSystem::GetSoundPlayRequestCount(
		ResourceKeys::Sounds::SOUND_ARM_HEAD_DROP);
	out["excavatorResourcesReady"] = ResourceManager::GetInstance().HasReanimation("ExcavatorZombie")
		&& ResourceManager::GetInstance().GetTexture("IMAGE_EXCAVATOR_HAT",false)
		&& ResourceManager::GetInstance().GetTexture("IMAGE_EXCAVATOR_DRILL",false)
		&& ResourceManager::GetInstance().GetTexture("IMAGE_EXCAVATOR_BROKEN",false)
		&& ResourceManager::GetInstance().GetTexture("PARTICLE_EXCAVATORHEAD",false);
	out["weatherJammerResources"] = {
		{ "packReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_WEATHER_JAMMER_PACK) },
		{ "terminalReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_WEATHER_JAMMER_TERMINAL) },
		{ "packTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_WEATHER_JAMMER_PACK_READY,
				false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_WEATHER_JAMMER_PACK_CHANNEL,
				false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_WEATHER_JAMMER_PACK_REBOOT,
				false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_WEATHER_JAMMER_PACK_SPENT,
				false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_WEATHER_JAMMER_DISH,
				false) != nullptr },
		{ "terminalTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_WEATHER_JAMMER_TERMINAL_READY,
				false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_WEATHER_JAMMER_TERMINAL_CHANNEL,
				false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_WEATHER_JAMMER_TERMINAL_REBOOT,
				false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_WEATHER_JAMMER_TERMINAL_SPENT,
				false) != nullptr },
	};
	const Vector weatherJammerOffset = GameDataManager::GetInstance().GetZombieOffset(
		ZombieType::ZOMBIE_WEATHER_JAMMER);
	out["weatherJammerGameData"] = {
		{ "weight", GameDataManager::GetInstance().GetZombieWeight(
			ZombieType::ZOMBIE_WEATHER_JAMMER) },
		{ "appearWave", GameDataManager::GetInstance().GetZombieAppearWave(
			ZombieType::ZOMBIE_WEATHER_JAMMER) },
		{ "survivalRound", GameDataManager::GetInstance().GetZombieSurvivalRound(
			ZombieType::ZOMBIE_WEATHER_JAMMER) },
		{ "offsetXInt", static_cast<int>(std::lround(weatherJammerOffset.x)) },
		{ "offsetYInt", static_cast<int>(std::lround(weatherJammerOffset.y)) },
	};
	out["listeningGrassResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_LISTENINGGRASS) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_LISTENINGGRASS, false) != nullptr },
		{ "partsLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_LISTENINGGRASS_BODY, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_LISTENINGGRASS_LEAF1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_LISTENINGGRASS_LEAF2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_LISTENINGGRASS_LEAF3, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_LISTENINGGRASS_LEAF4, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_LISTENINGGRASS_LEAF5, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_LISTENINGGRASS_LEAF6, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_LISTENINGGRASS_LEAF7, false) != nullptr },
	};
	out["iceStatueExecutionerResources"] = {
		{ "maulTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ICE_EXECUTIONER_MAUL, false) != nullptr },
		{ "iceShellTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ICE_STATUE_SHELL, false) != nullptr },
		{ "executionHelmetTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_ICE_EXECUTIONER_HELMET, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_ICE_EXECUTIONER_HELMET2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_ICE_EXECUTIONER_HELMET3, false) != nullptr },
	};
	const Vector iceExecutionerOffset = GameDataManager::GetInstance().GetZombieOffset(
		ZombieType::ZOMBIE_ICE_STATUE_EXECUTIONER);
	out["iceStatueExecutionerGameData"] = {
		{ "weight", GameDataManager::GetInstance().GetZombieWeight(
			ZombieType::ZOMBIE_ICE_STATUE_EXECUTIONER) },
		{ "appearWave", GameDataManager::GetInstance().GetZombieAppearWave(
			ZombieType::ZOMBIE_ICE_STATUE_EXECUTIONER) },
		{ "survivalRound", GameDataManager::GetInstance().GetZombieSurvivalRound(
			ZombieType::ZOMBIE_ICE_STATUE_EXECUTIONER) },
		{ "offsetXInt", static_cast<int>(std::lround(iceExecutionerOffset.x)) },
		{ "offsetYInt", static_cast<int>(std::lround(iceExecutionerOffset.y)) },
	};
	out["lightningRodPotResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_LIGHTNINGRODPOT) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_LIGHTNINGRODPOT, false) != nullptr },
		{ "bodyTextureLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_LIGHTNINGRODPOT_BODY", false) != nullptr },
		{ "glowTextureLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_LIGHTNINGRODPOT_GLOW", false) != nullptr },
	};
	out["cobCannonResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_COBCANNON) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_COBCANNON, false) != nullptr },
		{ "cobLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_COBCANNON_COB, false) != nullptr },
		{ "targetLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_COBCANNON_TARGET, false) != nullptr },
		{ "targetShadowLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_COBCANNON_TARGET_SHADOW, false) != nullptr },
		{ "plantShadowLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PLANTSHADOW, false) != nullptr },
		{ "popcornLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_COBCANNON_POPCORN_PART_0, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_COBCANNON_POPCORN_PART_1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_COBCANNON_POPCORN_PART_2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_COBCANNON_POPCORN_PART_3, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_COBCANNON_POPCORN_PART_4, false) != nullptr },
		{ "blastMarkLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_BLASTMARK, false) != nullptr },
		{ "soundsLoaded",
			ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_COBLAUNCH) != nullptr
			&& ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_SHOOP) != nullptr },
	};
	out["cobLaunchSoundRequestCount"] = AudioSystem::GetSoundPlayRequestCount(
		ResourceKeys::Sounds::SOUND_COBLAUNCH);
	out["cobChargeSoundRequestCount"] = AudioSystem::GetSoundPlayRequestCount(
		ResourceKeys::Sounds::SOUND_SHOOP);
	// 转换版 reanim 实际引用 13 张分件；目录中的 blink1 未被轨道引用，不计入闭环。
	const std::array<std::string, 13> gloomShroomTextureKeys = {
		"IMAGE_REANIM_GLOOMSHROOM_BASE",
		"IMAGE_REANIM_GLOOMSHROOM_BLINK2",
		"IMAGE_REANIM_GLOOMSHROOM_FACE1",
		"IMAGE_REANIM_GLOOMSHROOM_FACE2",
		"IMAGE_REANIM_GLOOMSHROOM_HEAD",
		"IMAGE_REANIM_GLOOMSHROOM_SHOOTER1",
		"IMAGE_REANIM_GLOOMSHROOM_SHOOTER2",
		"IMAGE_REANIM_GLOOMSHROOM_SHOOTER3",
		"IMAGE_REANIM_GLOOMSHROOM_SHOOTER4",
		"IMAGE_REANIM_GLOOMSHROOM_SHOOTER5",
		"IMAGE_REANIM_GLOOMSHROOM_STEM1",
		"IMAGE_REANIM_GLOOMSHROOM_STEM2",
		"IMAGE_REANIM_GLOOMSHROOM_STEM3",
	};
	const int gloomShroomTexturePartsLoaded = static_cast<int>(std::count_if(
		gloomShroomTextureKeys.begin(), gloomShroomTextureKeys.end(),
		[](const std::string& key) {
			return ResourceManager::GetInstance().GetTexture(key, false) != nullptr;
		}));
	out["gloomShroomResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_GLOOMSHROOM) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_GLOOMSHROOM, false) != nullptr },
		{ "upgradeCardBackgroundLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_SEEDPACKETVARIANTS, false) != nullptr },
		{ "referencedTexturePartsLoaded", gloomShroomTexturePartsLoaded },
		{ "particleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_PUFFSHROOM_PUFF1", false) != nullptr },
	};
	const std::array<std::string, 11> twinSunflowerTextureKeys = {
		"IMAGE_REANIM_PEASHOOTER_BACKLEAF",
		"IMAGE_REANIM_PEASHOOTER_BACKLEAF_LEFTTIP",
		"IMAGE_REANIM_PEASHOOTER_BACKLEAF_RIGHTTIP",
		"IMAGE_REANIM_PEASHOOTER_FRONTLEAF",
		"IMAGE_REANIM_PEASHOOTER_FRONTLEAF_LEFTTIP",
		"IMAGE_REANIM_PEASHOOTER_FRONTLEAF_RIGHTTIP",
		"IMAGE_REANIM_SUNFLOWER_DOUBLE_PETALS",
		"IMAGE_REANIM_SUNFLOWER_HEAD",
		ResourceKeys::Textures::IMAGE_REANIM_TWINSUNFLOWER_LEAF,
		ResourceKeys::Textures::IMAGE_REANIM_TWINSUNFLOWER_STEM1,
		ResourceKeys::Textures::IMAGE_REANIM_TWINSUNFLOWER_STEM2,
	};
	const int twinSunflowerTexturePartsLoaded = static_cast<int>(std::count_if(
		twinSunflowerTextureKeys.begin(), twinSunflowerTextureKeys.end(),
		[](const std::string& key) {
			return ResourceManager::GetInstance().GetTexture(key, false) != nullptr;
		}));
	out["twinSunflowerResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_TWINSUNFLOWER) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_TWINSUNFLOWER, false) != nullptr },
		{ "upgradeCardBackgroundLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_SEEDPACKETVARIANTS, false) != nullptr },
		{ "referencedTexturePartsLoaded", twinSunflowerTexturePartsLoaded },
	};
	// 命中配方随机取七个分片；全部加载才能排除“偶尔抽到空纹理”的假绿。
	const std::array<std::string, 7> toxicPeaHitTextureKeys = {
		ResourceKeys::Particles::PARTICLE_TOXICPEA_SPLATS_PART_0,
		ResourceKeys::Particles::PARTICLE_TOXICPEA_SPLATS_PART_1,
		ResourceKeys::Particles::PARTICLE_TOXICPEA_SPLATS_PART_2,
		ResourceKeys::Particles::PARTICLE_TOXICPEA_SPLATS_PART_3,
		ResourceKeys::Particles::PARTICLE_TOXICPEA_PARTICLES_PART_0,
		ResourceKeys::Particles::PARTICLE_TOXICPEA_PARTICLES_PART_1,
		ResourceKeys::Particles::PARTICLE_TOXICPEA_PARTICLES_PART_2,
	};
	const int toxicPeaHitTexturePartsLoaded = static_cast<int>(std::count_if(
		toxicPeaHitTextureKeys.begin(), toxicPeaHitTextureKeys.end(),
		[](const std::string& key) {
			return ResourceManager::GetInstance().GetTexture(key, false) != nullptr;
		}));
	out["toxicPeaResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_TOXICPEASHOOTER) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_TOXICPEASHOOTER, false) != nullptr },
		{ "projectileLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PROJECTILETOXICPEA, false) != nullptr },
		{ "headLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_TOXICPEASHOOTER_HEAD, false) != nullptr },
		{ "tailLeafLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_TOXICPEASHOOTER_SPROUT, false) != nullptr },
		{ "hitTexturePartsLoaded", toxicPeaHitTexturePartsLoaded },
	};
	out["pogoResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_POGO_ZOMBIE) },
		{ "brokenArmLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_POGO_OUTERARM_UPPER2, false) != nullptr },
		{ "damagedHandsLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_POGO_STICKHANDS2, false) != nullptr },
		{ "damagedStickLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_POGO_STICKDAMAGE2, false) != nullptr },
		{ "damagedStick2Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_POGO_STICK2DAMAGE2, false) != nullptr },
		{ "headParticleLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIE_POGOHEAD, false) != nullptr },
		{ "pogoParticleLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIEPOGO_PART_2, false) != nullptr },
	};
	out["elitePogoResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_ELITE_POGO_ZOMBIE) },
		{ "brokenArmLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_POGO_OUTERARM_UPPER2, false) != nullptr },
		{ "damagedStickLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_POGO_STICKDAMAGE2, false) != nullptr },
		{ "damagedStick2Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_POGO_STICK2DAMAGE2, false) != nullptr },
		{ "pogoParticleLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIEELITEPOGO_PART_2, false) != nullptr },
	};
	out["bungeeResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_BUNGEE_ZOMBIE) },
		{ "cordLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_BUNGEECORD, false) != nullptr },
		{ "targetLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_BUNGEETARGET, false) != nullptr },
		{ "soundsLoaded",
			ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_GRASSSTEP) != nullptr
			&& ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_BUNGEE_SCREAM) != nullptr
			&& ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_BUNGEE_SCREAM2) != nullptr
			&& ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_BUNGEE_SCREAM3) != nullptr },
	};
	out["ladderSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_LADDER_ZOMBIE);
	out["ladderResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_LADDER_ZOMBIE) },
		{ "baseLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_LADDER_1, false) != nullptr },
		{ "damage1Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_LADDER_1_DAMAGE1, false) != nullptr },
		{ "damage2Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_LADDER_1_DAMAGE2, false) != nullptr },
		{ "placedLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_LADDER_5, false) != nullptr },
		{ "brokenArmLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_LADDER_OUTERARM_UPPER2, false) != nullptr },
		{ "headParticleLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIE_LADDERHEAD, false) != nullptr },
		{ "soundLoaded", ResourceManager::GetInstance().GetSound(
			ResourceKeys::Sounds::SOUND_LADDER_ZOMBIE) != nullptr },
	};
	out["eliteLadderResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_ELITE_LADDER_ZOMBIE) },
		{ "bodyLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_LADDER_BODY, false) != nullptr },
		{ "body2Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_LADDER_BODY2, false) != nullptr },
		{ "baseLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_LADDER_1, false) != nullptr },
		{ "damage1Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_LADDER_1_DAMAGE1, false) != nullptr },
		{ "damage2Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_LADDER_1_DAMAGE2, false) != nullptr },
		{ "placedLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_LADDER_5, false) != nullptr },
		{ "brokenArmLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_LADDER_OUTERARM_UPPER2, false) != nullptr },
	};
	out["pumpkinResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_PUMPKIN) },
		{ "frontLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PUMPKIN_FRONT, false) != nullptr },
		{ "backLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PUMPKIN_BACK, false) != nullptr },
		{ "damage1Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PUMPKIN_DAMAGE1, false) != nullptr },
		{ "damage3Loaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PUMPKIN_DAMAGE3, false) != nullptr },
		{ "softChewLoaded", ResourceManager::GetInstance().GetSound(
			ResourceKeys::Sounds::SOUND_ZOMBIE_EAT_SOFT) != nullptr },
	};
	out["diggerResources"] = {
		{ "damagedHardhatLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_DIGGER_HARDHAT2, false) != nullptr },
		{ "criticalHardhatLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_DIGGER_HARDHAT3, false) != nullptr },
		{ "brokenArmLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_DIGGER_OUTERARM_UPPER2, false) != nullptr },
	};
	// 精英矿工的受损帽与断臂是运行时换图资源；显式导出加载状态，防止键名或清单遗漏只留下 WARN。
	out["eliteDiggerResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_ELITE_DIGGER_ZOMBIE) },
		{ "damagedHardhatLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITEDIGGER_HARDHAT2, false) != nullptr },
		{ "criticalHardhatLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITEDIGGER_HARDHAT3, false) != nullptr },
		{ "armParticleLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIE_ELITEDIGGERARM, false) != nullptr },
	};
	out["jackBoingSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BOING);
	out["jackSurprise1SoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_JACK_SURPRISE);
	out["jackSurprise2SoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_JACK_SURPRISE2);
	out["jackSurpriseSoundRequestCount"] =
		out["jackSurprise1SoundRequestCount"].get<int>()
		+ out["jackSurprise2SoundRequestCount"].get<int>();
	out["jackExplosionSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_EXPLOSION);
	out["limbsPopSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_LIMBS_POP);
	out["balloonInflateSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BALLOONINFLATE);
	out["balloonPopSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BALLOON_POP);
	out["plantGrowSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_PLANTGROW);
	out["bloverSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BLOVER);
	out["clickFailedSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_CLICKFAILED);
	out["shooterShootSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_SHOOTER_SHOOT)
		+ AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_SHOOTER_SHOOT2);
	out["healerCastSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BUTTONCLICK);
	out["healerAreaSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_COLLECTSUN);
	out["healerFocusedSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_CHOOSEPLANT1);
	out["healerResources"] = {
		{ "baseReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_NORMAL_ZOMBIE) },
		{ "bodyLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_HEALER_BODY, false) != nullptr },
		{ "idleGearLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_HEALER_GEAR_IDLE, false) != nullptr },
		{ "areaGearLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_HEALER_GEAR_AREA, false) != nullptr },
		{ "focusedGearLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_HEALER_GEAR_FOCUSED, false) != nullptr },
		{ "disabledGearLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_HEALER_GEAR_DISABLED, false) != nullptr },
		{ "plusParticleLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_HEALERPLUS, false) != nullptr },
		{ "haloParticleLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_HEALERHALO, false) != nullptr },
		{ "soundsLoaded",
			ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_BUTTONCLICK) != nullptr
			&& ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_COLLECTSUN) != nullptr
			&& ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_CHOOSEPLANT1) != nullptr },
	};
	const Vector healerOffset = GameDataManager::GetInstance().GetZombieOffset(
		ZombieType::ZOMBIE_HEALER);
	out["healerGameData"] = {
		{ "weight", GameDataManager::GetInstance().GetZombieWeight(
			ZombieType::ZOMBIE_HEALER) },
		{ "appearWave", GameDataManager::GetInstance().GetZombieAppearWave(
			ZombieType::ZOMBIE_HEALER) },
		{ "survivalRound", GameDataManager::GetInstance().GetZombieSurvivalRound(
			ZombieType::ZOMBIE_HEALER) },
		{ "offsetXInt", static_cast<int>(std::lround(healerOffset.x)) },
		{ "offsetYInt", static_cast<int>(std::lround(healerOffset.y)) },
	};
	out["groundingZombieResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_GROUNDING_ZOMBIE) },
		{ "coneTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_GROUNDING_CONE1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_GROUNDING_CONE2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_GROUNDING_CONE3, false) != nullptr },
		{ "reanimConeTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_GROUNDING_CONE1, false) != nullptr },
	};
	const Vector groundingZombieOffset = GameDataManager::GetInstance().GetZombieOffset(
		ZombieType::ZOMBIE_GROUNDING);
	out["groundingZombieGameData"] = {
		{ "weight", GameDataManager::GetInstance().GetZombieWeight(
			ZombieType::ZOMBIE_GROUNDING) },
		{ "appearWave", GameDataManager::GetInstance().GetZombieAppearWave(
			ZombieType::ZOMBIE_GROUNDING) },
		{ "survivalRound", GameDataManager::GetInstance().GetZombieSurvivalRound(
			ZombieType::ZOMBIE_GROUNDING) },
		{ "offsetXInt", static_cast<int>(std::lround(groundingZombieOffset.x)) },
		{ "offsetYInt", static_cast<int>(std::lround(groundingZombieOffset.y)) },
	};

	// 主菜单没有 Board，但仍允许测试读取上方 GameAPP 级设置，覆盖真实按钮切换路径。
	if (auto* mainMenuScene = dynamic_cast<MainMenuScene*>(currentScene)) {
		const std::string tooltipText = mainMenuScene->GetConsoleTooltipText();
		const Vector tooltipPosition = mainMenuScene->GetConsoleTooltipPosition();
		out["consoleTooltipVisible"] = !tooltipText.empty();
		out["consoleTooltipText"] = tooltipText;
		out["consoleTooltipX"] = static_cast<int>(std::lround(tooltipPosition.x));
		out["consoleTooltipY"] = static_cast<int>(std::lround(tooltipPosition.y));
		return true;
	}

	if (auto* selectScene = dynamic_cast<GameSelectScene*>(currentScene)) {
		out["gameSelectMode"] = selectScene->GetSelectMode()
			== GameSelectScene::SelectMode::ADVENTURE ? "ADVENTURE"
			: (selectScene->GetSelectMode() == GameSelectScene::SelectMode::MINIGAMES ? "MINIGAMES" : (selectScene->GetSelectMode() == GameSelectScene::SelectMode::PUZZLES ? "PUZZLES" : "SURVIVAL"));
		out["gameSelectAvailableLevels"] = selectScene->GetAvailableLevels();
		out["gameSelectAvailableLevelCount"] = static_cast<int>(
			selectScene->GetAvailableLevels().size());
		out["gameSelectPageIndex"] = selectScene->GetCurrentPage();
		out["gameSelectPageNumber"] = selectScene->GetCurrentPage() + 1;
		out["gameSelectPageCount"] = selectScene->GetPageCount();
		out["gameSelectVisibleLevels"] = selectScene->GetCurrentPageLevels();
		out["gameSelectCreatedCardCount"] = static_cast<int>(
			selectScene->GetCurrentPageLevels().size());
		out["gameSelectVisibleCompleted"] = nlohmann::json::array();
		for (int level : selectScene->GetCurrentPageLevels()) {
			out["gameSelectVisibleCompleted"].push_back(
				selectScene->IsAdventureLevelCompleted(level));
		}
		out["gameSelectTrophyTextureLoaded"] = ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_MINIGAME_TROPHY, false) != nullptr;
		out["gameSelectSurvivalUnlockAreas"] = nlohmann::json::array();
		for (const auto& definition : SURVIVAL_ENDLESS_DEFINITIONS) {
			out["gameSelectSurvivalUnlockAreas"].push_back(
				definition.requiredAdventureArea);
		}

		auto exportPageButton = [](const std::shared_ptr<Button>& button) {
			nlohmann::json state = nullptr;
			if (!button) return state;
			const Vector center = button->GetCenter();
			state = {
				{ "enabled", button->IsEnabled() },
				{ "visible", !button->IsSkipDraw() },
				{ "rotationDegrees", static_cast<int>(std::lround(
					button->GetImageRotationDegrees())) },
				{ "centerXInt", static_cast<int>(std::lround(center.x)) },
				{ "centerYInt", static_cast<int>(std::lround(center.y)) },
			};
			return state;
		};
		out["gameSelectPreviousPageButton"] = exportPageButton(
			selectScene->GetPreviousPageButton());
		out["gameSelectNextPageButton"] = exportPageButton(
			selectScene->GetNextPageButton());
		out["gameSelectSkipLevelButton"] = exportPageButton(selectScene->GetSkipLevelButton());
		out["gameSelectSkippableLevel"] = selectScene->GetSkippableLevel();
		return true;
	}

	if (auto* almanac = dynamic_cast<ZombieAlmanacScene*>(currentScene)) {
		out["zombieAlmanacEntries"] = nlohmann::json::array();
		for (ZombieType type : almanac->GetDisplayedZombieTypes()) {
			out["zombieAlmanacEntries"].push_back(ZombieTypeName(type));
		}
		out["zombieAlmanacEntryCount"] =
			static_cast<int>(almanac->GetDisplayedZombieTypes().size());
		out["zombieAlmanacPageIndex"] = almanac->GetCurrentPage();
		out["zombieAlmanacPageNumber"] = almanac->GetCurrentPage() + 1;
		out["zombieAlmanacPageCount"] = almanac->GetPageCount();
		out["zombieAlmanacVisibleEntries"] = nlohmann::json::array();
		for (ZombieType type : almanac->GetCurrentPageZombieTypes()) {
			out["zombieAlmanacVisibleEntries"].push_back(ZombieTypeName(type));
		}
		out["zombieAlmanacVisibleEntryCount"] = static_cast<int>(
			out["zombieAlmanacVisibleEntries"].size());
		out["zombieAlmanacGridPreviews"] = nlohmann::json::array();
		for (ZombieType type : almanac->GetCurrentPageZombieTypes()) {
			nlohmann::json gridState = {
				{ "type", ZombieTypeName(type) },
				{ "instanceReady", false },
			};
			if (Zombie* gridPreview = almanac->GetGridZombiePreview(type)) {
				const auto gridAnim = gridPreview->GetAnimatorInternal();
				gridState["instanceReady"] = true;
				gridState["track"] = gridPreview->GetCurrentTrackName();
				gridState["animPlaying"] = gridAnim && gridAnim->IsPlaying();
				if (const auto* identity = ZombieIdentityVisuals::Find(type)) {
					gridState["identity"] = identity->stem;
					gridState["identityResourcesReady"] = ZombieIdentityVisuals::ResourcesReady(*identity);
					gridState["identityHeadgearVisible"] = gridAnim->GetTrackFollowerVisible("anim_head1", "identity_headgear");
				}
			}
			out["zombieAlmanacGridPreviews"].push_back(std::move(gridState));
		}
		if (auto button = almanac->GetPreviousPageButton()) {
			const Vector buttonCenter = button->GetCenter();
			out["zombieAlmanacPreviousPageButton"] = {
				{ "enabled", button->IsEnabled() },
				{ "visible", !button->IsSkipDraw() },
				{ "textureLoaded", ResourceManager::GetInstance().GetTexture(
					ResourceKeys::Textures::IMAGE_ZEN_NEXTGARDEN, false) != nullptr },
				{ "rotationDegrees", static_cast<int>(std::lround(
					button->GetImageRotationDegrees())) },
				{ "centerXInt", static_cast<int>(std::lround(buttonCenter.x)) },
				{ "centerYInt", static_cast<int>(std::lround(buttonCenter.y)) },
			};
		}
		if (auto button = almanac->GetNextPageButton()) {
			const Vector buttonCenter = button->GetCenter();
			out["zombieAlmanacNextPageButton"] = {
				{ "enabled", button->IsEnabled() },
				{ "visible", !button->IsSkipDraw() },
				{ "textureLoaded", ResourceManager::GetInstance().GetTexture(
					ResourceKeys::Textures::IMAGE_ZEN_NEXTGARDEN, false) != nullptr },
				{ "rotationDegrees", static_cast<int>(std::lround(
					button->GetImageRotationDegrees())) },
				{ "centerXInt", static_cast<int>(std::lround(buttonCenter.x)) },
				{ "centerYInt", static_cast<int>(std::lround(buttonCenter.y)) },
			};
		}
		const ZombieType selected = almanac->GetCurrentZombieType();
		out["zombieAlmanacSelected"] =
			selected == ZombieType::NUM_ZOMBIE_TYPES
			? nlohmann::json(nullptr)
			: nlohmann::json(ZombieTypeName(selected));
		out["zombieAlmanacInfo"] = {
			{ "name", almanac->GetCurrentZombieName() },
			{ "descriptionLineCount", static_cast<int>(
				almanac->GetDescriptionLineCount()) },
		};
		out["zombieAlmanacPreview"] = nullptr;
		if (Zombie* preview = almanac->GetPreviewZombie()) {
			const auto anim = preview->GetAnimatorInternal();
			nlohmann::json previewState = {
				{ "type", ZombieTypeName(preview->mZombieType) },
				{ "track", preview->GetCurrentTrackName() },
				{ "animPlaying", anim && anim->IsPlaying() },
				{ "isPreview", preview->IsPreview() },
			};
			if (auto* pogo = dynamic_cast<PogoZombie*>(preview)) {
				previewState["pogoPreviewBounceActive"] = pogo->IsPreviewBounceActive();
				previewState["pogoAltitudeOn1000"] = static_cast<int>(std::lround(
					pogo->GetPogoAltitude() * 1000.0f));
			}
			if (auto* healer = dynamic_cast<HealerZombie*>(preview)) {
				previewState["healerTreatmentState"] =
					HealerTreatmentStateName(healer->GetTreatmentState());
				previewState["healerCooldownMs"] = static_cast<int>(std::lround(
					healer->GetHealCooldownRemaining() * 1000.0f));
				previewState["healerDisabled"] =
					healer->IsHealingPermanentlyDisabled();
				previewState["healerGearTextureKey"] =
					healer->GetTreatmentGearTextureKey();
				previewState["healerGearVisible"] = healer->IsTreatmentGearVisible();
			}
			if (auto* bobsled = dynamic_cast<BobsledTeamZombie*>(preview)) {
				previewState["bobsledRole"] = bobsled->GetBobsledRole()
					== BobsledTeamZombie::Role::LEADER ? "LEADER" : "FOLLOWER";
				previewState["bobsledPhase"] = bobsled->GetBobsledPhase()
					== BobsledTeamZombie::Phase::RIDING ? "RIDING" : "WALKING";
				previewState["bobsledSlot"] = bobsled->GetBobsledSlot();
				int memberCount = 0;
				int slotMask = 0;
				float minX = std::numeric_limits<float>::max();
				float maxX = std::numeric_limits<float>::lowest();
				for (const auto& weakMember : almanac->GetPreviewZombieMembers()) {
					const auto member = weakMember.lock();
					auto* rider = dynamic_cast<BobsledTeamZombie*>(member.get());
					if (!rider || !rider->IsActive()) continue;
					const float x = rider->GetPosition().x;
					++memberCount;
					slotMask |= 1 << rider->GetBobsledSlot();
					minX = std::min(minX, x);
					maxX = std::max(maxX, x);
				}
				previewState["bobsledMemberCount"] = memberCount;
				previewState["bobsledSlotMask"] = slotMask;
				previewState["bobsledXSpanOn1000"] = memberCount > 0
					? static_cast<int>(std::lround((maxX - minX) * 1000.0f)) : 0;
			}
			if (auto* drill = dynamic_cast<IceCrackDrillZombie*>(preview)) {
				previewState["drillRigAnimatorReady"] = drill->HasDrillRigAnimator();
				previewState["drillRigVisible"] = drill->IsDrillRigVisible();
			}
			out["zombieAlmanacPreview"] = std::move(previewState);
		}
		return true;
	}

	if (auto* almanac = dynamic_cast<PlantAlmanacScene*>(currentScene)) {
		out["plantAlmanacReward"] = almanac->IsReward();
		out["plantAlmanacSelected"] = GameDataManager::GetInstance().PlantTypeToEnumName(almanac->GetSelectedPlant());
		out["plantAlmanacName"] = almanac->GetPlantName();
		out["plantAlmanacDescriptionLineCount"] = almanac->GetDescriptionLineCount();
		out["plantAlmanacPreviewReady"] = almanac->HasPreviewPlant();
		out["plantAlmanacPageIndex"] = almanac->GetCurrentPage();
		out["plantAlmanacPageCount"] = almanac->GetPageCount();
		out["plantAlmanacEntryCount"] = almanac->GetCards().size();
		out["plantAlmanacVisibleEntries"] = nlohmann::json::array();
		// 检查真正活动的 Card，而非用页码重新计算一份期望列表。
		for (const auto* card : almanac->GetCards()) {
			if (card->IsActive()) {
				out["plantAlmanacVisibleEntries"].push_back(PlantTypeName(card->GetPlantType()));
			}
		}
		out["plantAlmanacVisibleEntryCount"] = out["plantAlmanacVisibleEntries"].size();
		auto pageButtonState = [](const std::shared_ptr<Button>& button) -> nlohmann::json {
			if (!button) return nullptr;
			const Vector center = button->GetCenter();
			return {
				{ "enabled", button->IsEnabled() },
				{ "visible", !button->IsSkipDraw() },
				{ "textureLoaded", ResourceManager::GetInstance().GetTexture(
					ResourceKeys::Textures::IMAGE_ZEN_NEXTGARDEN, false) != nullptr },
				{ "rotationDegrees", static_cast<int>(std::lround(button->GetImageRotationDegrees())) },
				{ "centerXInt", static_cast<int>(std::lround(center.x)) },
				{ "centerYInt", static_cast<int>(std::lround(center.y)) },
			};
		};
		out["plantAlmanacPreviousPageButton"] = pageButtonState(almanac->GetPreviousPageButton());
		out["plantAlmanacNextPageButton"] = pageButtonState(almanac->GetNextPageButton());
		out["almanacReturnLevel"] = gameApp.mGameInfoSaver.GetAlmanacReturnLevel();
		return true;
	}
	if (currentScene->name == "AlmanacScene") {
		out["almanacReturnLevel"] = gameApp.mGameInfoSaver.GetAlmanacReturnLevel();
		return true;
	}

	GameScene* gs = dynamic_cast<GameScene*>(currentScene);
	if (!gs || !gs->GetBoard()) {
		Fail(opName + ": 当前 Scene 不支持状态导出 (" + currentScene->name + ")");
		return false;
	}
	Board* board = gs->GetBoard();
	out["crazyDave"] = {
		{ "supported", gs->IsCrazyDaveDialogSupported() },
		{ "active", gs->IsCrazyDaveDialogActive() },
		{ "phase", gs->GetCrazyDaveDialogPhaseName() },
		{ "level", board->mLevel },
		{ "messageIndex", gs->GetCrazyDaveDialogMessageIndex() },
		{ "messageNumber", gs->IsCrazyDaveDialogActive()
			? gs->GetCrazyDaveDialogMessageIndex() + 1 : 0 },
		{ "messageCount", gs->GetCrazyDaveDialogMessageCount() },
		{ "text", gs->GetCrazyDaveDialogText() },
		{ "track", gs->GetCrazyDaveDialogTrackName() },
		{ "voiceSoundKey", gs->GetCrazyDaveDialogVoiceSoundKey() },
		{ "voiceGroup", gs->GetCrazyDaveDialogVoiceGroupName() },
		{ "voicePlayRequestCount", CrazyDaveDialog::GetVoicePlayRequestCount() },
		{ "seen", gameApp.HasSeenCrazyDaveTutorial(board->mLevel) },
		{ "renderQuadCount", gs->GetCrazyDaveDialogRenderedQuadCount() },
		{ "renderedGeometry", gs->HasCrazyDaveDialogRenderedGeometry() },
		{ "usedInstancePath", gs->DidCrazyDaveDialogUseInstancePath() },
	};

	out["boardState"] = BoardStateName(board->GetState());
	out["izombie"] = board->SaveIZombie();
	if (board->IsIZombie()) {
		out["izombie"]["brainsRemaining"] = board->GetIZombieBrainsRemaining();
		out["izombie"]["catalogCount"] = IZombie::Cards().size();
		out["izombie"]["brainTextureReady"] = ResourceManager::GetInstance().GetTexture("IMAGE_IZOMBIE_BRAIN",false)!=nullptr;
		if (gs->GetIZombieCardBar()) {
			out["izombie"]["selectedSlot"] = gs->GetIZombieCardBar()->GetSelectedSlot();
			out["izombie"]["page"] = gs->GetIZombieCardBar()->GetPage();
		}
		out["izombie"]["brainPositions"] = nlohmann::json::array();
		for (int row=0;row<board->mRows;++row) {
			const auto pos=board->GetIZombieBrainPosition(row);
			out["izombie"]["brainPositions"].push_back({{"x",pos.x},{"y",pos.y}});
		}
	}
	out["cobCannonTargeting"] = board->IsCobCannonTargeting();
	out["targetingCobCannonID"] = board->GetTargetingCobCannonID();
	out["chooseCardReady"] = gs->IsChooseCardReady();
	out["chooseCardSelectedCards"] = nlohmann::json::array();
	out["chooseCardSelectedCardKeys"] = nlohmann::json::array();
	out["chooseCardSelectedCount"] = 0;
	out["chooseCardSelectedMovingCount"] = 0;
	out["restoreLastSelectionEnabled"] = false;
	out["chooseCardPageIndex"] = 0;
	out["chooseCardPageNumber"] = 0;
	out["chooseCardPageCount"] = 0;
	out["chooseCardVisibleCards"] = nlohmann::json::array();
	out["chooseCardHiddenCards"] = nlohmann::json::array();
	out["chooseCardVisibleCardCount"] = 0;
	out["chooseCardHiddenCardCount"] = 0;
	out["chooseCardImitaterDialogOpen"] = false;
	out["chooseCardImitaterDialogOptions"] = nlohmann::json::array();
	out["chooseCardImitaterDialogOptionCount"] = 0;
	out["chooseCardImitaterDialogHasUpgradeOption"] = false;
	out["chooseCardImitaterSidebarVisible"] = false;
	out["chooseCardImitaterTarget"] = nullptr;
	if (ChooseCardUI* chooseUI = gs->GetChooseCardUI()) {
		for (Card* card : chooseUI->GetSelectedCards()) {
			if (!card) continue;
			out["chooseCardSelectedCards"].push_back(
				PlantTypeName(card->GetPlantType()));
			if (card->IsMoving()) {
				out["chooseCardSelectedMovingCount"] =
					out["chooseCardSelectedMovingCount"].get<int>() + 1;
			}
		}
		out["chooseCardSelectedCount"] = static_cast<int>(
			out["chooseCardSelectedCards"].size());
		for (const std::string& key : chooseUI->GetSelectedCardKeys()) {
			out["chooseCardSelectedCardKeys"].push_back(key);
		}
		out["chooseCardImitaterDialogOpen"] = chooseUI->IsImitaterDialogOpen();
		out["imitaterPagination"] = {
			{ "pageIndex", chooseUI->GetImitaterDialogPage() },
			{ "pageCount", chooseUI->GetImitaterDialogPageCount() },
			{ "visibleOptions", nlohmann::json::array() }
		};
		auto& pagination = out["imitaterPagination"];
		for (PlantType type : chooseUI->GetVisibleImitaterDialogOptionTypes()) {
			pagination["visibleOptions"].push_back(PlantTypeName(type));
		}
		pagination["visibleCount"] = pagination["visibleOptions"].size();
		for (const bool previous : { true, false }) {
			auto button = previous ? chooseUI->GetImitaterPreviousPageButton()
				: chooseUI->GetImitaterNextPageButton();
			if (!button) continue;
			pagination[previous ? "previous" : "next"] = {
				{ "visible", !button->IsSkipDraw() },
				{ "enabled", button->IsEnabled() },
				{ "textureLoaded", ResourceManager::GetInstance().GetTexture(
					ResourceKeys::Textures::IMAGE_ZEN_NEXTGARDEN, false) != nullptr }
			};
		}
		for (PlantType type : chooseUI->GetImitaterDialogOptionTypes()) {
			out["chooseCardImitaterDialogOptions"].push_back(PlantTypeName(type));
			if (IsUpgradePlantType(type)) {
				out["chooseCardImitaterDialogHasUpgradeOption"] = true;
			}
		}
		out["chooseCardImitaterDialogOptionCount"] = static_cast<int>(
			out["chooseCardImitaterDialogOptions"].size());
		if (Card* imitaterCard = chooseUI->GetImitaterCard()) {
			out["chooseCardImitaterSidebarVisible"] =
				true; // AddOn 是固定背景，目标选定和弹窗期间都不随 Card 消失
			out["chooseCardImitaterEntryCardVisible"] = imitaterCard->IsActive();
			if (imitaterCard->HasImitaterTarget()) {
				out["chooseCardImitaterTarget"] =
					PlantTypeName(imitaterCard->GetImitaterTarget());
			}
			if (Transform* transform = imitaterCard->GetTransform()) {
				out["chooseCardImitaterCard"] = {
					{ "active", imitaterCard->IsActive() },
					{ "xInt", static_cast<int>(std::lround(
						transform->GetPosition().x)) },
					{ "yInt", static_cast<int>(std::lround(
						transform->GetPosition().y)) },
				};
			}
		}
		out["chooseCardPageIndex"] = chooseUI->GetCurrentPage();
		out["chooseCardPageNumber"] = chooseUI->GetCurrentPage() + 1;
		out["chooseCardPageCount"] = chooseUI->GetPageCount();
		for (PlantType type : chooseUI->GetVisibleCardTypes()) {
			out["chooseCardVisibleCards"].push_back(PlantTypeName(type));
		}
		for (PlantType type : chooseUI->GetHiddenCardTypes()) {
			out["chooseCardHiddenCards"].push_back(PlantTypeName(type));
		}
		out["chooseCardVisibleCardCount"] = static_cast<int>(
			out["chooseCardVisibleCards"].size());
		out["chooseCardHiddenCardCount"] = static_cast<int>(
			out["chooseCardHiddenCards"].size());
		if (auto button = chooseUI->GetRestoreButton()) {
			out["restoreLastSelectionEnabled"] = button->IsEnabled();
			const Vector panelPosition = chooseUI->GetPosition();
			const Vector buttonCenter = button->GetCenter();
			out["restoreLastSelectionButton"] = {
				{ "centerXInt", static_cast<int>(std::lround(buttonCenter.x)) },
				{ "centerYInt", static_cast<int>(std::lround(buttonCenter.y)) },
				{ "relativeCenterXInt", static_cast<int>(std::lround(
					buttonCenter.x - panelPosition.x)) },
				{ "relativeCenterYInt", static_cast<int>(std::lround(
					buttonCenter.y - panelPosition.y)) },
			};
		}
		if (auto button = chooseUI->GetPageButton()) {
			const Vector panelPosition = chooseUI->GetPosition();
			const Vector buttonCenter = button->GetCenter();
			out["chooseCardPageButton"] = {
				{ "enabled", button->IsEnabled() },
				{ "visible", !button->IsSkipDraw() },
				{ "textureLoaded", ResourceManager::GetInstance().GetTexture(
					ResourceKeys::Textures::IMAGE_ZEN_NEXTGARDEN, false) != nullptr },
				{ "rotationDegrees", static_cast<int>(std::lround(
					button->GetImageRotationDegrees())) },
				{ "centerXInt", static_cast<int>(std::lround(buttonCenter.x)) },
				{ "centerYInt", static_cast<int>(std::lround(buttonCenter.y)) },
				{ "relativeCenterXInt", static_cast<int>(std::lround(
					buttonCenter.x - panelPosition.x)) },
				{ "relativeCenterYInt", static_cast<int>(std::lround(
					buttonCenter.y - panelPosition.y)) },
			};
		}
	}
	out["paused"] = DeltaTime::IsPaused();
	out["spacePauseActive"] = gs->IsSpacePauseActiveForTesting();
	out["pauseMenuOpen"] = gs->IsPauseMenuOpenForTesting();
	out["pauseGameplayInputBlocked"] = gs->GetCardSlotManager()
		? !gs->GetCardSlotManager()->CanAcceptGameplayInput() : false;
	out["selectedTimeScaleOn1000"] = static_cast<int>(std::lround(
		DeltaTime::GetSelectedTimeScale() * 1000.0f));
	out["level"] = board->mLevel;
	out["levelName"] = board->mLevelName;
	out["background"] = BackgroundName(board->mBackGround);
	if (board->IsColdStorage()) {
		out["weatherStation"]=board->SaveWeatherStation();
		out["weatherStation"]["active"]=board->IsWeatherStation();
		out["weatherStation"]["hidden"]=board->HidesStationForecasts();
		out["weatherStation"]["resourcesReady"]=!board->IsWeatherStation() || ResourceManager::GetInstance().GetTexture("IMAGE_BACKGROUND_WEATHER_STATION",false)!=nullptr;
		out["coldStorage"] = board->SaveColdStorage();
		auto& ice = out["coldStorage"];
		ice["spawnModeChosen"] = board->mColdStorage.spawnModeChosen;
		ice["spawnChoiceSupported"] = board->SupportsColdStorageSpawnChoice();
		ice["precisionStrikeAvailable"] = board->CanUseColdStoragePrecisionStrike();
		ice["pendingCount"] = board->mColdStorage.pending.size();
		ice["hostileCount"] = board->GetColdStorageHostileCount();
		ice["deploymentLimit"] = board->GetColdStorageDeploymentLimit();
		ice["trainingAllUnits"] = ColdStoragePolicy::AllUnits();
		ice["availableUnits"] = nlohmann::json::array();
		ice["zombieCosts"] = nlohmann::json::object();
		ice["purchaseUnlocked"] = nlohmann::json::object();
		for (auto type : board->GetSpawnZombieList()) {
			const auto name=GameDataManager::GetInstance().ZombieTypeToEnumName(type);
			ice["availableUnits"].push_back(name);
			ice["purchaseUnlocked"][name]=board->IsColdStorageZombieUnlocked(type);
			ice["zombieCosts"][name]=board->GetZombieIceCost(type); // 经营验收按正式价格核对投资，不在脚本复制数值。
		}
		for(auto& paid:ice["pending"])
			paid["typeName"]=GameDataManager::GetInstance().ZombieTypeToEnumName(static_cast<ZombieType>(paid.at("type").get<int>()));
		ice["deploymentTypes"] = nlohmann::json::object();
		for (const auto& [type,count] : board->mColdStorage.deploymentTypes)
			ice["deploymentTypes"][GameDataManager::GetInstance().ZombieTypeToEnumName(type)] = count;
		ice["trophySpawned"] = board->mTrophySpawned;
		ice["candidatesEvaluated"] = board->mColdStorage.candidatesEvaluated;
        ice["searchRawWorlds"]={{"evaluations",board->mColdStorage.searchRawWorldEvaluations},
            {"cacheHits",board->mColdStorage.searchRawWorldCacheHits},{"entries",board->mColdStorage.searchRawWorldCacheEntries},
            {"bytes",board->mColdStorage.searchRawWorldCacheBytes},
            {"entryLimit",ColdStorageSearch::RawWorldCacheEntryLimit},{"byteLimit",ColdStorageSearch::RawWorldCacheByteLimit}};
		ice["searchCombination"] = {{"routeEvaluated",board->mColdStorage.searchRouteEvaluated},
			{"evaluated",board->mColdStorage.searchCombinationEvaluated},
			{"cohortEvaluated",board->mColdStorage.searchCohortEvaluated},
			{"unevenMixEvaluated",board->mColdStorage.searchUnevenMixEvaluated},
			{"duplicatesSkipped",board->mColdStorage.searchDuplicatesSkipped},
			{"reinforcementEvaluated",board->mColdStorage.searchReinforcementEvaluated},
			{"refinementEvaluated",board->mColdStorage.searchRefinementEvaluated},
			{"incomeEvaluated",board->mColdStorage.searchIncomeEvaluated},
			{"assaultEvaluated",board->mColdStorage.searchAssaultEvaluated},{"proposalEvaluated",board->mColdStorage.searchProposalEvaluated},
			{"pruningEvaluated",board->mColdStorage.searchPruningEvaluated},
			{"baseScore",board->mColdStorage.searchCombinationBaseScore},{"bestScore",board->mColdStorage.searchCombinationBestScore},
			{"baseBreach",board->mColdStorage.searchCombinationBaseBreach},{"bestBreach",board->mColdStorage.searchCombinationBestBreach},
			{"baseBreachSeconds",board->mColdStorage.searchCombinationBaseBreachSeconds},
			{"bestBreachSeconds",board->mColdStorage.searchCombinationBestBreachSeconds}};
		ice["productionRules"] = {{"intervalMs",static_cast<int>(IceProduction::Interval*1000)},
			{"initialYield",IceProduction::InitialYield},{"maximumYield",IceProduction::MaximumYield},
			{"growth",IceProduction::YieldGrowth},{"workerCost",IceProduction::WorkerCost}};
		ice["searchSerial"] = board->mColdStorage.searchSerial;
		ice["searchFeatures"] = board->mColdStorage.searchFeatures;
		ice["searchElapsed"] = board->mColdStorage.searchElapsed;
		ice["searchRawProduction"] = board->mColdStorage.searchRawProduction;
		ice["searchRowStrikeCount"] = board->mColdStorage.searchRowStrikeCount;
		ice["searchBurstOptions"] = board->mColdStorage.searchBurstOptions;
		ice["searchAttackAuraCount"] = board->mColdStorage.searchAttackAuraCount;
		ice["searchGrowingPlants"] = board->mColdStorage.searchGrowingPlants;
		ice["searchMovementBoundsApplied"] = board->mColdStorage.searchMovementBoundsApplied;
		ice["searchGoldenAccelerationSteps"]=board->mColdStorage.searchGoldenAccelerationSteps;
		ice["searchGoldenDrumSteps"]=board->mColdStorage.searchGoldenDrumSteps;
		ice["searchGoldenResidualSteps"]=board->mColdStorage.searchGoldenResidualSteps;
		ice["searchGoldenMaxStacks"]=board->mColdStorage.searchGoldenMaxStacks;
		ice["searchInstantCrushTypes"]=nlohmann::json::array();
		for (auto type:board->mColdStorage.searchInstantCrushTypes) ice["searchInstantCrushTypes"].push_back(ZombieTypeName(type));
		ice["searchCapitalRejected"] = board->mColdStorage.searchCapitalRejected;
		ice["searchCapitalRiskAllowance"] = board->mColdStorage.searchCapitalRiskAllowance;
		ice["searchUnitCandidates"] = nlohmann::json::array();
		for (const auto& candidate : board->mColdStorage.searchUnitCandidates) {
			ice["searchUnitCandidates"].push_back({{"type",GameDataManager::GetInstance().ZombieTypeToEnumName(static_cast<ZombieType>(candidate.type))},
				{"row",candidate.row},{"evaluated",candidate.evaluated},{"standalone",candidate.standalone},{"allowed",candidate.allowed},
				{"regroupRejected",candidate.regroupRejected},{"capitalRejected",candidate.capitalRejected},
				{"bestBreach",candidate.bestBreach},{"bestDenial",candidate.bestDenial},{"bestScore",candidate.bestScore},
				{"bestCash",candidate.bestCash},{"bestProduction",candidate.bestProduction},{"bestCost",candidate.bestCost},
				{"bestBlastLoss",candidate.bestBlastLoss},{"bestAllowedScore",candidate.bestAllowedScore},
				{"bestAllowedBreach",candidate.bestAllowedBreach}});
		}
		ice["searchUnitCandidatesScope"] = "final_formation_before_precision";
		ice["searchPaidCounterCasts"] = board->mColdStorage.searchPaidCounterCasts;
		ice["searchPaidDefensesRetained"] = board->mColdStorage.searchPaidDefensesRetained;
        ice["searchVisibleCounterResponse"] = board->mColdStorage.searchVisibleCounterResponse;
		if (mCommanderForecastTrace) {
			ice["searchWorkerTrace"] = nlohmann::json::array();
			for (const auto& sample : board->mColdStorage.searchWorkerTrace)
				ice["searchWorkerTrace"].push_back({{"id",sample.id},{"row",sample.row},{"at",sample.at},
					{"x",sample.x},{"health",sample.health},{"income",sample.income}});
			ice["searchCounterTrace"] = nlohmann::json::array();
			for (const auto& sample : board->mColdStorage.searchCounterTrace)
				ice["searchCounterTrace"].push_back({{"at",sample.at},{"x",sample.x},{"damage",sample.damage},
					{"row",sample.row},{"column",sample.column},{"clearsCell",sample.clearsCell}});
		}
		ice["searchAbilityIce"] = board->mColdStorage.searchAbilityIce;
		ice["searchRepairOptions"] = board->mColdStorage.searchRepairOptions;
		ice["searchRepairPlants"] = board->mColdStorage.searchRepairPlants;
		ice["searchAdaptationOptions"] = board->mColdStorage.searchAdaptationOptions;
		ice["searchRitualOptions"] = board->mColdStorage.searchRitualOptions;
		ice["searchRitualReleases"] = board->mColdStorage.searchRitualReleases;
		ice["searchRiftSummons"] = board->mColdStorage.searchRiftSummons;
		ice["searchRiftRedirects"] = board->mColdStorage.searchRiftRedirects;
		ice["searchDrumOptions"] = board->mColdStorage.searchDrumOptions;
		ice["searchDeploymentSniperOptions"] = board->mColdStorage.searchDeploymentSniperOptions;
		ice["searchEngineerBlocks"] = board->mColdStorage.searchEngineerBlocks;
		ice["searchThunderStuns"] = board->mColdStorage.searchThunderStuns;
		ice["searchEngineerReloadIce"] = board->mColdStorage.searchEngineerReloadIce;
		ice["searchDeploymentShots"] = board->mColdStorage.searchDeploymentShots;
		ice["searchDeploymentHits"] = board->mColdStorage.searchDeploymentHits;
		ice["searchClockOptions"] = board->mColdStorage.searchClockOptions;
		ice["searchClockAnchors"] = board->mColdStorage.searchClockAnchors;
		ice["searchClockTargets"] = board->mColdStorage.searchClockTargets;
		ice["searchFerryTransfers"] = board->mColdStorage.searchFerryTransfers;
        ice["searchFerryPassengers"] = board->mColdStorage.searchFerryPassengers;
		ice["searchClockRewinds"] = board->mColdStorage.searchClockRewinds;
		ice["searchClockRevivals"] = board->mColdStorage.searchClockRevivals;
		ice["searchClockRedirects"] = board->mColdStorage.searchClockRedirects;
		ice["searchEliteReplacementOptions"] = board->mColdStorage.searchEliteReplacementOptions;
		ice["searchEliteRemainingUses"] = board->mColdStorage.searchEliteRemainingUses;
		ice["searchDrumBeats"] = board->mColdStorage.searchDrumBeats;
		ice["searchDrumRecipients"] = board->mColdStorage.searchDrumRecipients;
		ice["searchAssaultTiming"] = AssaultTimingJson(board->mColdStorage.searchAssaultTiming);
		ice["searchObservedDecision"]=ObservedDecisionJson(board->mColdStorage.searchObservedDecision);
		ice["searchTrialDecision"]=TrialDecisionJson(board->mColdStorage.searchTrialDiagnostics);
		ice["searchTrialCommit"]={{"checks",board->mColdStorage.trialCommitChecks},
			{"rejections",board->mColdStorage.trialCommitRejections},{"bookkeepingFailures",board->mColdStorage.trialBookkeepingFailures},
			{"riskCap",board->mColdStorage.trialCommitRiskCap},
			{"outstandingPaidCapital",board->mColdStorage.trialCommitOutstandingPaidCapital},
			{"reason",board->mColdStorage.trialCommitReason}};
		ice["searchObservedResponse"]=ObservedResponseJson(board->mColdStorage.searchObservedResponse);
		ice["searchObservedCommit"]={{"checks",board->mColdStorage.searchObservedCommitChecks},
			{"rejections",board->mColdStorage.searchObservedCommitRejections},{"rejected",board->mColdStorage.searchObservedCommitRejected},
			{"riskCap",board->mColdStorage.searchObservedCommitRiskCap},
			{"outstandingPaidCapital",board->mColdStorage.searchObservedCommitOutstandingPaidCapital}};
		ice["observedResponse"]=ObservedResponseJson(board->mColdStorageResponse.BuildForecast(board->mColdStorage.elapsed));
        // 此字段在半秒采样节流之前每帧更新，是检查时刻，不能冒充最后一次Observe或证明中间无漏采。
		ice["observedResponse"]["lastCheckedAt"]=board->mColdStorageResponseLastTime;
		const auto& observed=board->mColdStorageResponse.LastObservation();
		auto& observation=ice["observedResponse"]["observation"];
		observation={{"context",ObservedContextJson(observed.context)},{"eligible",observed.eligible},
			{"visibleHostiles",observed.visibleHostiles},{"targetSignature",observed.targetSignature},
			{"targets",nlohmann::json::array()}};
		for(const auto& target:observed.targets) observation["targets"].push_back({{"id",target.id},{"row",target.row},
			{"x",target.x},{"y",target.y},{"health",target.health},{"nominalCapital",target.nominalCapital},
			{"economic",target.economic},{"bitePressure",target.bitePressure},{"committedCovered",target.committedCovered}});
		ice["cobRebuildForecast"]={{"upgrades",board->mColdStorage.searchCobUpgrades},
			{"shots",board->mColdStorage.searchConstructedCobShots},{"transferredAssets",board->mColdStorage.searchCobTransferredAssets}};

		ice["assaultObservation"]={{"activeCannons",board->mColdStorage.assaultActiveCannons},
			{"readyCannons",board->mColdStorage.assaultReadyCannons},{"committedShots",board->mColdStorage.assaultCommittedShots},
			{"intentActive",board->mColdStorage.assaultIntentActive},{"revision",board->mColdStorage.assaultIntentRevision},
			{"intentsArmed",board->mColdStorage.assaultIntentsArmed},{"eventReplans",board->mColdStorage.assaultEventReplans},
			{"followupPurchases",board->mColdStorage.assaultFollowupPurchases},{"followupTroops",board->mColdStorage.assaultFollowupTroops},
			{"continuationSelected",board->mColdStorage.assaultContinuationSelected}};

		ice["searchPrecisionEvaluated"] = board->mColdStorage.searchPrecisionEvaluated;
		ice["searchPrecisionTargetID"] = board->mColdStorage.searchPrecisionTargetID;
		ice["searchPrecisionAdditionalTargetIDs"] = board->mColdStorage.searchPrecisionAdditionalTargetIDs;
		ice["searchForecastPrecisionTargetID"] = board->mColdStorage.searchForecastPrecisionTargetID;
		ice["searchForecastPrecisionAdditionalTargetIDs"] = board->mColdStorage.searchForecastPrecisionAdditionalTargetIDs;
		ice["searchForecastPrecisionIce"] = board->mColdStorage.searchForecastPrecisionIce;
		ice["searchForecastPrecisionAimStartSeconds"] = board->mColdStorage.searchForecastPrecisionAimStartSeconds;
		ice["strikeTargetLimit"] = ColdStorageSkillRules::StrikeTargetLimit;
		ice["strikeTargetCount"] = board->mColdStorage.strikeTargetID>=0 ? 1+board->mColdStorage.strikeAdditionalTargetIDs.size() : 0;
		ice["searchPrecisionGain"] = board->mColdStorage.searchPrecisionGain;
		ice["searchArmorRepairs"] = board->mColdStorage.searchArmorRepairs;
		ice["searchPlantRepairs"] = board->mColdStorage.searchPlantRepairs;
		ice["searchArmorRepairIce"] = board->mColdStorage.searchArmorRepairIce;
		ice["searchPlantRepairIce"] = board->mColdStorage.searchPlantRepairIce;
		ice["searchBurstActivations"] = board->mColdStorage.searchBurstActivations;
		ice["searchAuraActivations"] = board->mColdStorage.searchAuraActivations;
		ice["searchFormation"] = {{"baseScore",board->mColdStorage.searchFormationBaseScore},
			{"scores",board->mColdStorage.searchFormationScores},{"tested",board->mColdStorage.searchFormationTested},
			{"rejected",board->mColdStorage.searchFormationRejected},{"chosenRow",board->mColdStorage.searchFormationChosenRow}};
		ice["unlockProbe"] = board->mColdStorage.unlockProbe;
		ice["searchProductionInputs"] = board->mColdStorage.searchProductionInputs;
		ice["productionCalibrated"] = ColdStoragePolicy::ProductionModel() != nullptr;
		ice["productionEvents"] = nlohmann::json::array();
		for (const auto& event : board->mColdStorage.productionEvents)
			ice["productionEvents"].push_back({{"at",event.at},{"wave",event.wave},{"amount",event.amount}});
		ice["searchBaselineFeatures"] = board->mColdStorage.searchBaselineFeatures;
		ice["searchPreferenceScore"] = board->mColdStorage.searchPreferenceScore;
		ice["searchRawPreferenceScore"] = board->mColdStorage.searchRawPreferenceScore;
		ice["searchOpponent"] = {{"assets",board->mColdStorage.searchOpponentAssets},{"baselineAssets",board->mColdStorage.searchBaselineOpponentAssets},
			{"weight",board->mColdStorage.searchOpponentWeight},{"score",board->mColdStorage.searchOpponentScore}};
		ice["searchStateInputs"] = board->mColdStorage.searchStateInputs;
		ice["searchEffectiveWeights"] = board->mColdStorage.searchEffectiveWeights;
		ice["searchCapitalInputs"] = CapitalInputsJson(board->mColdStorage.searchCapitalInputs);
		ice["searchWidestComposition"]=board->mColdStorage.searchWidestComposition;
		ice["searchExperiencedEvaluated"]=board->mColdStorage.searchExperiencedEvaluated;
		ice["searchExperiencedAshEvaluated"]=board->mColdStorage.searchExperiencedAshEvaluated;
		ice["searchExperiencedAshSelected"]=board->mColdStorage.searchExperiencedAshSelected;
		ice["searchExperiencedSelected"]=board->mColdStorage.searchExperiencedSelected;
		ice["stallDiagnosticSaved"]=board->mColdStorage.stallDiagnosticSaved;
		ice["stallReviewRunning"]=board->mColdStorage.stallReviewRunning;
		ice["stallSurrendered"]=board->mColdStorage.stallSurrendered;
		ice["defenseSurrendered"]=board->mColdStorage.defenseSurrendered;
		ice["finalAssaultActive"]=board->mColdStorage.troopNoKillSeconds>=ColdStorageDefenseRules::WarningSeconds(board->mColdStorage.decisions) && !board->mColdStorage.defenseSurrendered;
		ice["finalAssaultRemainingMs"]=static_cast<int>(std::lround(std::max(0.0f,ColdStorageDefenseRules::SurrenderSeconds(board->mColdStorage.decisions)-board->mColdStorage.troopNoKillSeconds)*1000));
		ice["stallWaitDecisions"]=board->mColdStorage.stallWaitDecisions;
		ice["stallReviewsStarted"]=board->mColdStorage.stallReviewsStarted;
		ice["stallReviewsCompleted"]=board->mColdStorage.stallReviewsCompleted;
		ice["stallReviewsDiscarded"]=board->mColdStorage.stallReviewsDiscarded;
		ice["stallDiagnosticPath"]=board->mColdStorage.stallDiagnosticPath;
		ice["searchAdaptive"] = board->mColdStorage.searchAdaptive;
		ice["searchExpandedForecast"] = board->mColdStorage.searchExpandedForecast;
		ice["searchCounterHoldSeconds"] = board->mColdStorage.searchCounterHoldSeconds;
		ice["searchPlanternResponseGear"] = board->mColdStorage.searchPlanternResponseGear;
		ice["searchFogCounters"] = board->mColdStorage.searchFogCounters;
		ice["searchCounterSpaceReserved"] = board->mColdStorage.searchCounterSpaceReserved;
		ice["searchCounterShovels"] = board->mColdStorage.searchCounterShovels;
		ice["searchCounterShovelAssets"] = board->mColdStorage.searchCounterShovelAssets;
		ice["planning"] = board->mColdStorage.planning;
		ice["planningStarted"] = board->mColdStorage.planningStarted;
		ice["planningApplied"] = board->mColdStorage.planningApplied;
		ice["planningDiscarded"] = board->mColdStorage.planningDiscarded;
		ice["planningDiscardReasons"] = {{"failed",board->mColdStorage.planningDiscardReasons[0]},
			{"age",board->mColdStorage.planningDiscardReasons[1]},{"policy",board->mColdStorage.planningDiscardReasons[2]},
			{"budget",board->mColdStorage.planningDiscardReasons[3]},{"worldChanged",board->mColdStorage.planningDiscardReasons[4]},
			{"paidArrival",board->mColdStorage.planningDiscardReasons[5]},{"escortLoss",board->mColdStorage.planningDiscardReasons[6]}};
		ice["planningLastDiscardMask"] = board->mColdStorage.planningLastDiscardMask;
		ice["planningLastAgeMs"] = board->mColdStorage.planningLastAgeMs;
		ice["planningWorkerMs"] = board->mColdStorage.planningWorkerMs;
		ice["planningComputing"] = board->mColdStoragePlanner && board->mColdStoragePlanner->Computing();
		ice["planningWorkerThreads"] = board->mColdStorage.planningWorkerThreads;
		ice["planningParallelPlans"] = board->mColdStorage.planningParallelPlans;
        ice["planningBudgetMs"] = board->mColdStorage.planningBudgetMs;
        ice["planningTimeLimited"] = board->mColdStorage.planningTimeLimited;
		ice["planningMainMaxMs"] = board->mColdStorage.planningMainMaxMs;
		ice["searchQueue"] = {{"committed",board->mColdStorage.searchCommittedCount},
			{"evaluated",board->mColdStorage.searchQueueEvaluated},{"changed",board->mColdStorage.searchQueueChanged},
			{"beforeScore",board->mColdStorage.searchQueueBeforeScore},{"afterScore",board->mColdStorage.searchQueueAfterScore},
			{"beforeBreach",board->mColdStorage.searchQueueBeforeBreach},{"afterBreach",board->mColdStorage.searchQueueAfterBreach}};
		ice["searchVersion"] = board->mColdStorage.searchVersion;
		ice["searchLargestPlan"] = board->mColdStorage.searchLargestPlan;
		ice["searchNetEconomy"] = board->mColdStorage.searchNetEconomy;
		ice["searchAnticipateBuilding"] = board->mColdStorage.searchAnticipateBuilding;
		ice["searchConstructionOptions"] = board->mColdStorage.searchConstructionOptions;
		ice["searchPredictedPlantings"] = board->mColdStorage.searchPredictedPlantings;
		const auto& economy = board->mColdStorage;
		ice["searchPlayerEconomy"] = {{"enabled",economy.searchAnticipateEconomy},{"cards",economy.searchExchangeCards},
			{"exchanges",economy.searchExchanges},{"orders",economy.searchOrders},{"sunGained",economy.searchExchangeSun},
			{"iceSpent",economy.searchExchangeIce},{"sunSpent",economy.searchOrderSun},
			{"iceOrdered",economy.searchOrderIce},{"pendingIce",economy.searchPendingIce}};
		ice["lastBestScoreOn100"] = static_cast<int>(std::lround(board->mColdStorage.lastBestScore * 100));
		ice["predictedProductionOn100"] = static_cast<int>(std::lround(board->mColdStorage.predictedProduction * 100.0f));
		ice["economyValueOn100"] = static_cast<int>(std::lround(board->mColdStorage.economyValue * 100.0f));
		ice["economyRow"] = board->mColdStorage.economyRow;
		ice["commanderStrategy"] = board->mColdStorage.commanderStrategy;
		ice["spendingHorizonMs"] = static_cast<int>(std::lround(board->mColdStorage.spendingHorizon * 1000.0f));
		ice["playerGrowthDpsOn100"] = static_cast<int>(std::lround(board->mColdStorage.playerGrowthDps * 100.0f));
		ice["predictedKillIncomeOn100"] = static_cast<int>(std::lround(board->mColdStorage.predictedKillIncome * 100.0f));
		ice["economicFollowups"] = board->mColdStorage.economicFollowups;
		ice["attackDeferred"] = board->mColdStorage.attackDeferred;
		ice["formationBlastLossOn100"] = static_cast<int>(std::lround(board->mColdStorage.formationBlastLoss * 100.0f));
		ice["raidNetByRowOn100"] = nlohmann::json::array();
		ice["splashRiskByRowOn100"] = nlohmann::json::array();
		for (int row = 0; row < board->mRows; ++row)
			ice["splashRiskByRowOn100"].push_back(static_cast<int>(std::lround(board->mColdStorage.splashRiskByRow[row] * 100.0f)));
		for (int row = 0; row < board->mRows; ++row)
			ice["raidNetByRowOn100"].push_back(static_cast<int>(std::lround(board->mColdStorage.raidNetByRow[row] * 100.0f)));
		ice["economyRows"] = nlohmann::json::array();
		for (int row = 0; row < board->mRows; ++row) ice["economyRows"].push_back({
			{"netOn100", static_cast<int>(std::lround(board->mColdStorage.economyNetByRow[row] * 100.0f))},
			{"blastLossOn100", static_cast<int>(std::lround(board->mColdStorage.economyBlastLossByRow[row] * 100.0f))},
			{"guardCost", board->mColdStorage.economyGuardCostByRow[row]},
			{"entryDelayMs", static_cast<int>(std::lround(board->mColdStorage.economyEntryDelayByRow[row] * 1000.0f))},
			{"coverMs", static_cast<int>(std::lround(board->mColdStorage.economyCoverByRow[row] * 1000.0f))}});
		ice["unitResourcesReady"] = ResourceManager::GetInstance().HasReanimation("IceMint")
			&& ResourceManager::GetInstance().HasReanimation("IceWorkerZombie")
			&& ResourceManager::GetInstance().GetTexture("IMAGE_ICEMINT", false)
			&& ResourceManager::GetInstance().GetTexture("IMAGE_ICE_MINT_CRYSTAL", false)
			&& ResourceManager::GetInstance().GetTexture("IMAGE_ICE_WORKER_MACHINE", false);
		ice["troopActivity"] = board->HasColdStorageTroopActivity();
		ice["commanderMode"] = board->mColdStorage.commanderMode;
		ice["commanderBudget"] = board->mColdStorage.commanderBudget;
		ice["commanderSpent"] = board->mColdStorage.commanderSpent;
		ice["commanderReserve"] = board->mColdStorage.commanderReserve;
		ice["commanderFocusRow"] = board->mColdStorage.commanderFocusRow;
		ice["responseWindowMs"] = static_cast<int>(std::lround(board->mColdStorage.responseWindow * 1000));
		ice["resourcesReady"] = ResourceManager::GetInstance().GetTexture("IMAGE_BACKGROUND_HOT_COLD_STORAGE", false)
			&& ResourceManager::GetInstance().GetTexture("IMAGE_COLD_STORAGE_ICE_HEAD", false);
		ice["cellCenters"] = nlohmann::json::array();
		for (int row=0; row<board->mRows; ++row) for (int col=0; col<board->mColumns; ++col) {
			const Vector center=board->GetCellCenterPosition(row,col);
			ice["cellCenters"].push_back({static_cast<int>(center.x),static_cast<int>(center.y)});
		}
		ice["plantCosts"] = nlohmann::json::object();
		for (const auto& entry : kPlantNames) ice["plantCosts"][entry.first]=board->GetPlantIceCost(entry.second);
		ice["plantPaymentCosts"] = nlohmann::json::object();
		for (const auto& entry : kPlantNames) ice["plantPaymentCosts"][entry.first]=board->GetPlantIcePaymentCost(entry.second);
		ice["interferenceSupported"] = board->SupportsTemporalInterference();
		ice["interferenceReady"] = board->CanUseTemporalInterference();
		ice["interferenceRemainingMs"] = static_cast<int>(std::lround(board->mColdStorage.interferenceRemaining * 1000));
		ice["interferenceCooldownRemainingMs"] = static_cast<int>(std::lround(board->mColdStorage.interferenceCooldownRemaining * 1000));
		ice["discountRemainingMs"] = static_cast<int>(std::lround(board->mColdStorage.discountRemaining * 1000));
		ice["strikeAimRemainingMs"] = static_cast<int>(std::lround(board->mColdStorage.strikeAimRemaining * 1000));
		ice["strikeCooldownRemainingMs"] = static_cast<int>(std::lround(board->mColdStorage.strikeCooldownRemaining * 1000));
		ice["strikeReady"] = board->CanUseColdStoragePrecisionStrike();
		ice["unlockRounds"] = nlohmann::json::object();
		for (ZombieType type : board->GetSpawnZombieList()) ice["unlockRounds"][ZombieTypeName(type)] = board->GetColdStorageUnlockWave(type);
		ice["zombieCosts"] = nlohmann::json::object();
		for (const auto& entry : kZombieNames) ice["zombieCosts"][entry.first]=board->GetZombieIceCost(entry.second);
	}

	if (board->IsMineBackground()) {
		bool resourcesReady = true;
		for (const char* key : {"IMAGE_BACKGROUND_GLOOMCRYSTAL_MINE", "IMAGE_MINE_ROCK_A", "IMAGE_MINE_ROCK_B",
			"IMAGE_MINE_ROCK_C", "IMAGE_MINE_ROCK_CRACKED", "IMAGE_MINE_RUBBLE", "IMAGE_MINE_CHUNKS", "IMAGE_MINE_PICKAXE", "IMAGE_MINE_ENTRANCE", "IMAGE_MINE_ROUTE_BUTTON"}) {
			resourcesReady = resourcesReady && ResourceManager::GetInstance().GetTexture(key, false) != nullptr;
		}
		out["mine"] = { {"rocks", board->mMineGrid.rock}, {"distances", board->mMineGrid.distance},
			{"rockCount",std::count(board->mMineGrid.rock.begin(),board->mMineGrid.rock.end(),true)},
			{"fogStrength1000",static_cast<int>(std::lround(board->GetMineFogStrength()*1000))},
			{"fogElapsedMs",static_cast<int>(std::lround(board->mMineFogElapsed*1000))},
			{"fogNextWave",board->mMineFogNextWave}, {"fogTutorialSeen",board->mMineFogTutorialSeen},
			{"crystalSpawnedThisWave",board->GetCrystalMinersSpawnedThisWave()},
			{"sunThievesSpawnedThisWave",board->GetSunThievesSpawnedThisWave()},
			{"goldenFog",board->HasGoldenMineFog()}, {"drummersSpawnedThisWave",board->GetCrystalDrummersSpawnedThisWave()},
			{"purpleFog",board->HasPurpleMineFog()}, {"fogFirstColumn",board->GetMineFogFirstColumn()},
			{"layoutRevision", board->mMineGrid.layoutRevision},
			{"connected", board->mMineGrid.connected}, {"entrances", board->mMineGrid.entrance},
			{"pathValid", board->mMineGrid.Validate()}, {"digCell", board->mMineDigCell},
			{"digRemainingMs", static_cast<int>(std::lround(board->mMineDigRemaining * 1000))},
			{"toolActive", board->mMineToolActive},
			{"cursorObjectType", static_cast<int>(board->mCursorObjectManager.GetActiveType())}, {"routesVisible", board->mMineRoutesVisible},
			{"previewCell", board->mMinePreviewCell}, {"resourcesReady", resourcesReady},
			{"forecastWave", board->mMinePlannedWave}, {"forecastMask", board->GetMineForecastEntranceMask()},
			{"wavePlan", board->mMineWavePlan} };
		out["mine"]["wavePlanDetails"] = nlohmann::json::array();
		out["mine"]["forecastMainMask"] = board->GetMineForecastMainEntranceMask();
		for (const auto& entry : board->mMineWavePlan)
			out["mine"]["wavePlanDetails"].push_back({{"type",ZombieTypeName(entry.first)},{"row",entry.second},
				{"role",GameDataManager::GetInstance().GetZombieMineFormationRole(entry.first)}});
	}
	out["echoWaves"] = nlohmann::json::array();
	out["sunTheftLedger"] = nlohmann::json::object();
	for (const auto& [id, record] : board->mSunTheftLedger)
		out["sunTheftLedger"][std::to_string(id)] = {{"stolen",record.stolen},{"carried",record.carried},
			{"escaped",record.escaped},{"disabled",record.disabled}};
	bool thirdPairReady = ResourceManager::GetInstance().HasReanimation("PrismFlower")
		&& ResourceManager::GetInstance().HasReanimation("SunThiefZombie");
	for (const char* key : {"IMAGE_PRISMFLOWER","IMAGE_PRISM_MARK","IMAGE_SUNTHIEF_TANK0",
		"IMAGE_SUNTHIEF_TANK1","IMAGE_SUNTHIEF_TANK2","IMAGE_SUNTHIEF_TANK3",
		"IMAGE_SUNTHIEF_NOZZLE","IMAGE_SUNTHIEF_APRON","IMAGE_SUNTHIEF_HOSE"})
		thirdPairReady = thirdPairReady && ResourceManager::GetInstance().GetTexture(key,false);
	for (int part = 0; part < 7; ++part)
		thirdPairReady = thirdPairReady && ResourceManager::GetInstance().GetTexture("IMAGE_REANIM_PRISMFLOWER_PART"+std::to_string(part),false);
	out["mineThirdResourcesReady"] = thirdPairReady;
	bool fourthReady = ResourceManager::GetInstance().HasReanimation("AmberLichen")
		&& ResourceManager::GetInstance().HasReanimation("CrystalDrummerZombie");
	for (const char* key : {"IMAGE_AMBERLICHEN", "IMAGE_AMBERLICHEN_RESIN", "IMAGE_CRYSTALDRUMMER_DRUM", "IMAGE_CRYSTALDRUMMER_MALLET"})
		fourthReady = fourthReady && ResourceManager::GetInstance().GetTexture(key,false);
	for (int part=0; part<5; ++part)
		fourthReady = fourthReady && ResourceManager::GetInstance().GetTexture("IMAGE_REANIM_AMBERLICHEN_PART"+std::to_string(part),false);
	out["mineFourthResourcesReady"] = fourthReady;
	out["echoWaveCount"] = board->mEchoWaves.size();
	for (const auto& wave : board->mEchoWaves) out["echoWaves"].push_back({
		{"row",wave.row},{"column",wave.column},{"elapsedMs",static_cast<int>(std::lround(wave.elapsed*1000))},
		{"distances",wave.distances},{"hitIDs",wave.hitIDs},{"hitIceWall",wave.hitIceWall}});
	out["minePairResourcesReady"] = ResourceManager::GetInstance().HasReanimation("EchoShroom")
		&& ResourceManager::GetInstance().HasReanimation("CrystalHornMinerZombie")
		&& ResourceManager::GetInstance().GetTexture("IMAGE_ECHOSHROOM",false)
		&& ResourceManager::GetInstance().GetTexture("IMAGE_REANIM_ECHOSHROOM_HEAD",false)
		&& ResourceManager::GetInstance().GetTexture("IMAGE_CRYSTALHORN_INTACT",false)
		&& ResourceManager::GetInstance().GetTexture("IMAGE_CRYSTALHORN_CRACKED",false)
		&& ResourceManager::GetInstance().GetTexture("IMAGE_CRYSTALHORN_BROKEN",false)
		&& ResourceManager::GetInstance().GetTexture("PARTICLE_CRYSTALHORNHEAD",false);
	out["winterGardenBackgroundLoaded"] = ResourceManager::GetInstance().GetTexture(
		ResourceKeys::Textures::IMAGE_BACKGROUND_WINTERGARDEN, false) != nullptr;
	out["polarNightBackgroundLoaded"] = ResourceManager::GetInstance().GetTexture(
		ResourceKeys::Textures::IMAGE_BACKGROUND_POLAR_NIGHT, false) != nullptr;
	out["snowHoleTextureLoaded"] = ResourceManager::GetInstance().GetTexture(
		ResourceKeys::Textures::IMAGE_SNOW_HOLE, false) != nullptr;
	out["winterFrostOverlayLoaded"] = ResourceManager::GetInstance().GetTexture(
		ResourceKeys::Textures::IMAGE_WINTER_FROST_OVERLAY_V2, false) != nullptr;
	out["winterFrostFrontierVariant1Loaded"] = ResourceManager::GetInstance().GetTexture(
		ResourceKeys::Textures::IMAGE_WINTER_FROST_FRONTIER_VARIANT_1, false) != nullptr;
	out["winterFrostFrontierVariant2Loaded"] = ResourceManager::GetInstance().GetTexture(
		ResourceKeys::Textures::IMAGE_WINTER_FROST_FRONTIER_VARIANT_2, false) != nullptr;
	out["winterThermometerLoaded"] = ResourceManager::GetInstance().GetTexture(
		ResourceKeys::Textures::IMAGE_WINTER_THERMOMETER_FRAME_V1, false) != nullptr;
	out["snowAnchorNutResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_SNOWANCHORNUT) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_SNOWANCHORNUT, false) != nullptr },
		{ "bodyTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_SNOWANCHORNUT_BODY, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_SNOWANCHORNUT_CRACKED1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_SNOWANCHORNUT_CRACKED2, false) != nullptr },
		{ "bracedTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_SNOWANCHORNUT_BRACED_BODY, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_SNOWANCHORNUT_BRACED_CRACKED1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_SNOWANCHORNUT_BRACED_CRACKED2, false) != nullptr },
	};
	out["meltSnowPultResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_MELTSNOWPULT) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_MELTSNOWPULT, false) != nullptr },
		{ "snowClodTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_MELTSNOWPULT_SNOWCLOD, false) != nullptr },
		{ "saltCrystalTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_MELTSNOWPULT_SALTCRYSTAL, false) != nullptr },
		{ "hitParticleTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_MELT_SNOW_SPLATS_PART_0, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_MELT_SNOW_PARTICLES_PART_0, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_SALT_CRYSTAL_SPLATS_PART_0, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_SALT_CRYSTAL_PARTICLES_PART_0, false) != nullptr },
	};
	out["gatlingPeaResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_GATLINGPEA) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_GATLINGPEA, false) != nullptr },
		{ "barrelLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_GATLINGPEA_BARREL", false) != nullptr },
	};
	out["auroraTorchwoodResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_AURORATORCHWOOD) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_AURORATORCHWOOD, false) != nullptr },
		{ "bodyLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_AURORATORCHWOOD_BODY", false) != nullptr },
		{ "mouthLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_AURORATORCHWOOD_MOUTH", false) != nullptr },
		{ "prismLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_AURORATORCHWOOD_PRISM1", false) != nullptr },
		{ "projectileLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PROJECTILEAURORAPEA, false) != nullptr },
		{ "snowProjectileLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PROJECTILEAURORASNOWPEA, false) != nullptr },
		{ "toxicProjectileLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PROJECTILEAURORATOXICPEA, false) != nullptr },
	};
	out["snowBurrowResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_SNOW_BURROW_ZOMBIE) },
		{ "bodyLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_ZOMBIE_SNOWBURROW_BODY", false) != nullptr },
		{ "shovelLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_ZOMBIE_SNOWBURROW_SHOVEL", false) != nullptr },
		{ "brokenArmLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_SNOWBURROW_OUTERARM_UPPER2,
			false) != nullptr },
		{ "sleeveLoaded", ResourceManager::GetInstance().GetTexture(
			"IMAGE_REANIM_ZOMBIE_SNOWBURROW_OUTERARM_LOWER", false) != nullptr },
		{ "headParticleLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIE_SNOWBURROWHEAD, false) != nullptr },
		{ "armParticleLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIE_SNOWBURROWARM, false) != nullptr },
	};
	out["potatoMineResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_POTATOMINE) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_POTATOMINE, false) != nullptr },
		{ "mashedTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_POTATOMINE_MASHED, false) != nullptr },
		{ "particleTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_POTATOMINE_PARTICLES_PART_0, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_POTATOMINE_PARTICLES_PART_5, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_POTATOMINEFLASH, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_EXPLOSIONSPUDOW, false) != nullptr },
	};
	out["frostMineResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_FROSTMINE) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_FROSTMINE, false) != nullptr },
		{ "stateTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_FROSTMINE_DORMANT, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_FROSTMINE_CALIBRATED, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_FROSTMINE_ARMED, false) != nullptr },
		{ "particleTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_FROSTMINESHARDS_PART_0, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_FROSTMINESHARDS_PART_3, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_FROSTMINEPULSE, false) != nullptr },
	};
	out["alarmBellFlowerResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_ALARMBELLFLOWER) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ALARMBELLFLOWER, false) != nullptr },
		{ "rigTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ALARMBELLFLOWER_DIRT_BACK, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ALARMBELLFLOWER_DIRT_FRONT, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ALARMBELLFLOWER_STEM1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ALARMBELLFLOWER_STEM2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ALARMBELLFLOWER_PETAL, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ALARMBELLFLOWER_HEAD, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ALARMBELLFLOWER_HEAD2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ALARMBELLFLOWER_CHARM, false) != nullptr },
		{ "particleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ALARMBELLROWPULSE, false) != nullptr },
	};
	const auto& finaleDraws=board->GetPolarFinaleRenderCounts();
	out["polarFinaleVisuals"] = {
		{"auroraChannels",finaleDraws[0]}, {"rifts",finaleDraws[1]}, {"arrivals",finaleDraws[2]},
		{"clockChannels",finaleDraws[3]}, {"clockMarks",finaleDraws[4]},
		{"rewinds",finaleDraws[5]}, {"trails",finaleDraws[6]}
	};
	out["area8FinaleResources"] = {
		{ "spellStreakTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_WINDSTREAK, false) != nullptr },
		{ "dawnStrikeTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_DAWNFLARE, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_STAR40, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture("PARTICLE_RAIN_CIRCLE", false) != nullptr },
		{ "boundaryReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_BOUNDARYFLOWER) },
		{ "dawnReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_DAWNLOTUS) },
		{ "plantCardsLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_BOUNDARYFLOWER, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_DAWNLOTUS, false) != nullptr },
		{ "plantFollowersLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_BOUNDARYFLOWER_MONUMENT, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_DAWNLOTUS_CROWN, false) != nullptr },
		{ "zombieFollowersLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_AURORA_DEVICE, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_AURORA_PRISM, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_POLAR_CLOCK_DISK, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_POLAR_PENDULUM, false) != nullptr },
		{ "particleTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_AURORARIFT, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_TEMPORALGEAR, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_BOUNDARYSHARD, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_DAWNFLARE, false) != nullptr },
	};
	out["furnaceCoreFlowerResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_FURNACECOREFLOWER) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_FURNACECOREFLOWER, false) != nullptr },
		{ "coreTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_FURNACECOREFLOWER_CORE, false)
				!= nullptr },
		{ "flameTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_TORCHWOOD_FIRE1A, false)
				!= nullptr },
	};
	out["isBossLevel"] = AdventureProgression::IsBossLevel(board->mLevel);
	out["bossSlot"] = BossSlotName(AdventureProgression::GetBossSlot(board->mLevel));
	out["poolEffectCounter"] = gs->GetPoolEffectCounter();
	const auto shipHealthBar = gs->GetEngineeringShipBossHealthBarState();
	out["engineeringShipBossHealthBar"] = {
		{"visible", shipHealthBar.visible}, {"currentHealth", shipHealthBar.currentHealth},
		{"maxHealth", shipHealthBar.maxHealth}, {"halfHealthThreshold", shipHealthBar.halfHealthThreshold},
		{"fillPermille", static_cast<int>(std::lround(shipHealthBar.fillRatio * 1000.0f))},
		{"phase", shipHealthBar.phase},
		{"phaseRemainingMs", static_cast<int>(std::lround(shipHealthBar.phaseRemaining * 1000.0f))},
	};
	const RoofMarshalBossHealthBarState bossHealthBar =
		gs->GetRoofMarshalBossHealthBarState();
	out["roofMarshalBossHealthBar"] = {
		{ "visible", bossHealthBar.visible },
		{ "currentHealth", bossHealthBar.currentHealth },
		{ "maxHealth", bossHealthBar.maxHealth },
		{ "fillPermille", static_cast<int>(std::lround(
			bossHealthBar.fillRatio * 1000.0f)) },
		{ "highThreatThreshold", bossHealthBar.highThreatThreshold },
		{ "desperateThreshold", bossHealthBar.desperateThreshold },
		{ "highThreatMarkerPermille", bossHealthBar.maxHealth > 0
			? static_cast<int>(std::lround(1000.0f
				* bossHealthBar.highThreatThreshold / bossHealthBar.maxHealth)) : 0 },
		{ "desperateMarkerPermille", bossHealthBar.maxHealth > 0
			? static_cast<int>(std::lround(1000.0f
				* bossHealthBar.desperateThreshold / bossHealthBar.maxHealth)) : 0 },
		{ "xInt", static_cast<int>(std::lround(bossHealthBar.x)) },
		{ "yInt", static_cast<int>(std::lround(bossHealthBar.y)) },
		{ "widthInt", static_cast<int>(std::lround(bossHealthBar.width)) },
		{ "heightInt", static_cast<int>(std::lround(bossHealthBar.height)) },
	};
	out["rows"] = board->mRows;
	out["columns"] = board->mColumns;
	out["cellHeightInt"] = static_cast<int>(std::lround(board->GetCellHeight()));
	out["roofSlopeEndXInt"] = static_cast<int>(std::lround(board->GetRoofSlopeEndX()));
	out["roofResources"] = {
		{ "dayBackgroundLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_BACKGROUND_ROOF, false) != nullptr },
		{ "rainBackgroundLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_BACKGROUND_ROOF_RAIN, false) != nullptr },
		{ "nightBackgroundLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_BACKGROUND_NIGHTROOF, false) != nullptr },
		{ "nightRainBackgroundLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_BACKGROUND_NIGHTROOF_RAIN, false) != nullptr },
		{ "roofCleanerReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_ROOF_CLEANER) },
	};
	out["previewZombies"] = nlohmann::json::array();
	int previewBobsledMemberCount = 0;
	int previewBobsledSlotMask = 0;
	float previewBobsledMinX = std::numeric_limits<float>::max();
	float previewBobsledMaxX = std::numeric_limits<float>::lowest();
	for (Zombie* preview : board->mPreviewZombieList) {
		if (!preview || !preview->IsActive()) continue;
		const Vector pos = preview->GetPosition();
		const float terrainY = preview->mRow >= 0
			? board->GetZombieSpawnY(preview->mRow, pos.x) : pos.y;
		nlohmann::json previewState = {
			{ "type", ZombieTypeName(preview->mZombieType) },
			{ "row", preview->mRow },
			{ "xInt", static_cast<int>(std::lround(pos.x)) },
			{ "yInt", static_cast<int>(std::lround(pos.y)) },
			{ "terrainYOffsetOn1000", static_cast<int>(std::lround(
				(pos.y - terrainY) * 1000.0f)) },
		};
		if (auto* bobsled = dynamic_cast<BobsledTeamZombie*>(preview)) {
			const int slot = bobsled->GetBobsledSlot();
			previewState["bobsledSlot"] = slot;
			++previewBobsledMemberCount;
			previewBobsledSlotMask |= 1 << slot;
			previewBobsledMinX = std::min(previewBobsledMinX, pos.x);
			previewBobsledMaxX = std::max(previewBobsledMaxX, pos.x);
		}
		out["previewZombies"].push_back(std::move(previewState));
	}
	out["previewZombieCount"] = static_cast<int>(out["previewZombies"].size());
	out["previewBobsledMemberCount"] = previewBobsledMemberCount;
	out["previewBobsledSlotMask"] = previewBobsledSlotMask;
	out["previewBobsledXSpanOn1000"] = previewBobsledMemberCount > 0
		? static_cast<int>(std::lround((previewBobsledMaxX - previewBobsledMinX) * 1000.0f))
		: 0;
	out["supportsWeather"] = board->SupportsWeather();
	out["poolRows"] = nlohmann::json::array();
	for (int row = 0; row < board->mRows; ++row) {
		if (board->IsPoolRow(row)) out["poolRows"].push_back(row);
	}
	// 锁定集中禁水名单：当前应为空；未来新增禁水类型时测试与设计需同步显式更新。
	out["poolBlockedZombieTypes"] = nlohmann::json::array();
	for (int i = 0; i < static_cast<int>(ZombieType::NUM_ZOMBIE_TYPES); ++i) {
		const auto type = static_cast<ZombieType>(i);
		if (!board->CanZombieTypeSpawnInPool(type)) {
			out["poolBlockedZombieTypes"].push_back(ZombieTypeName(type));
		}
	}
	out["poolBlockedZombieTypeCount"] =
		static_cast<int>(out["poolBlockedZombieTypes"].size());
	Graphics& graphics = gameApp.GetGraphics();
	auto* vulkanContext = gameApp.GetVulkanContext();
	auto* openGLRenderer = gameApp.GetOpenGLRenderer();
	out["graphics"] = {
		{ "renderer", pvz::RendererBackendName(gameApp.GetSelectedRenderer()) },
		{ "lastFrameDrawCalls", graphics.GetLastFrameDrawCallCount() },
		{ "lastFrameScissorChanges", graphics.GetLastFrameScissorChangeCount() },
		{ "vulkanApiMajor", vulkanContext
			? static_cast<int>(VK_VERSION_MAJOR(vulkanContext->ApiVersion())) : 0 },
		{ "vulkanApiMinor", vulkanContext
			? static_cast<int>(VK_VERSION_MINOR(vulkanContext->ApiVersion())) : 0 },
		{ "dynamicRenderingPath", vulkanContext
			? vulkanContext->DynamicRenderingPathName() : "unavailable" },
		{ "synchronizationPath", vulkanContext
			? vulkanContext->SynchronizationPathName() : "unavailable" },
		{ "openGLQuadCount", openGLRenderer
			? openGLRenderer->LastFrameStats().quadCount : 0 },
		{ "openGLBatchCount", openGLRenderer
			? openGLRenderer->LastFrameStats().batchCount : 0 },
		{ "openGLCpuBatchUploadCount", openGLRenderer
			? openGLRenderer->LastFrameStats().cpuBatchUploadCount : 0 },
		{ "openGLTextureFlushCount", openGLRenderer
			? openGLRenderer->LastFrameStats().textureFlushCount : 0 },
		{ "openGLStateFlushCount", openGLRenderer
			? openGLRenderer->LastFrameStats().stateFlushCount : 0 },
		{ "openGLPeakVboBytes", openGLRenderer
			? openGLRenderer->LastFrameStats().peakVboBytes : 0 },
		{ "openGLPeakIboBytes", openGLRenderer
			? openGLRenderer->LastFrameStats().peakIboBytes : 0 },
		{ "openGLPeakSsboBytes", openGLRenderer
			? openGLRenderer->LastFrameStats().peakSsboBytes : 0 },
		{ "openGLBatchPath", openGLRenderer
			? openGLRenderer->BatchPathName() : "unavailable" },
		{ "openGLContextMajor", openGLRenderer
			? openGLRenderer->ContextMajorVersion() : 0 },
		{ "openGLContextMinor", openGLRenderer
			? openGLRenderer->ContextMinorVersion() : 0 },
		{ "openGLFrameMilliseconds", openGLRenderer
			? openGLRenderer->LastFrameStats().frameMilliseconds : 0.0 },
	};
	out["sun"] = board->GetSun();
	out["miniGame"] = MiniGame::IsMiniGame(board->mLevel);
	if (MiniGame::IsStorm(board->mLevel)) {
		int current = 0;
		const auto& pair = StormSiege::GetReinforcements(board->GetStormPlan());
		int firstCount = 0, secondCount = 0;
		std::array<bool, 6> occupied{};
		for (int id : board->mEntityRegistry.GetAllZombieIDs()) {
			const Zombie* z = board->mEntityRegistry.GetZombie(id);
			if (!z || !z->IsActive() || z->mSpawnWave != board->GetCurrentWave()) continue;
			++current;
			if (z->mZombieType == pair.first) ++firstCount;
			if (z->mZombieType == pair.second) ++secondCount;
			if (z->mRow >= 0 && z->mRow < static_cast<int>(occupied.size())) occupied[z->mRow] = true;
		}
		out["stormSiege"] = {
			{"reinforcements", {ZombieTypeName(pair.first), ZombieTypeName(pair.second)}},
			{"currentWaveReinforcements", {firstCount, secondCount}},
			{"currentWaveCount", current},
			{"currentWaveRows", std::count(occupied.begin(), occupied.end(), true)},
			{"elapsedMs", static_cast<int>(std::lround(board->GetStormElapsed() * 1000))},
			{"plan", static_cast<int>(board->GetStormPlan())},
			{"calm", board->IsStormCalm()},
			{"flashPct", static_cast<int>(std::lround(board->GetStormSilhouetteFlash() * 100))},
			{"silhouetteReady", ResourceManager::GetInstance().HasReanimation(ResourceKeys::Reanimations::REANIM_NORMAL_ZOMBIE)
				&& ResourceManager::GetInstance().GetTexture(ResourceKeys::Textures::IMAGE_FOG_PART_3, false) != nullptr}
		};
	}
	out["skySunCountdownMs"] =
		static_cast<int>(std::lround(board->mSunCountDown * 1000.0f));
	out["poolSunCountdownMs"] =
		static_cast<int>(std::lround(board->mPoolSunCountDown * 1000.0f));
	int normalSunCount = 0;
	int smallSunCount = 0;
	out["suns"] = nlohmann::json::array();
	for (int id : board->mEntityRegistry.GetAllCoinIDs()) {
		Coin* coin = board->mEntityRegistry.GetCoin(id);
		auto* sun = dynamic_cast<Sun*>(coin);
		if (!sun || !sun->IsActive()) continue;
		const bool isSmall = dynamic_cast<SmallSun*>(sun) != nullptr;
		if (isSmall) ++smallSunCount;
		else ++normalSunCount;
		out["suns"].push_back({
			{ "id", id },
			{ "small", isSmall },
			{ "xInt", static_cast<int>(std::lround(sun->GetPosition().x)) },
			{ "yInt", static_cast<int>(std::lround(sun->GetPosition().y)) },
			{ "collected", sun->IsCollected() },
		});
	}
	out["normalSunCount"] = normalSunCount;
	out["smallSunCount"] = smallSunCount;
	out["wave"] = board->GetCurrentWave();
	out["currentWaveZombieHP"] = board->mCurrectWaveZombieHP;
	out["nextWaveSpawnZombieHP"] = board->mNextWaveSpawnZombieHP;
	out["maxWave"] = board->mMaxWave;
	out["nextWaveCountdownMs"] = static_cast<int>(std::lround(
		board->mZombieCountDown * 1000.0f));
	out["waveZombiePoints"] = board->GetCurrentWaveZombiePoints();
	out["boardHxyModeEnabled"] = board->mHxyModeEnabled;
	// 显式出生诊断可同时核对实例与新购画像；常规真人日志不会复制这张完整表。
	if(opName=="dump_state") {
		out["zombieBirthVitals"]=nlohmann::json::object();
		for(int type=0;type<static_cast<int>(ZombieType::NUM_ZOMBIE_TYPES);++type) {
			const auto kind=static_cast<ZombieType>(type);
			const auto value=ZombieBirthVitalsRules::Scaled(ZombieBirthVitalsRules::Get(kind),board->GetZombieHpMultiplier(),
				board->mHxyModeEnabled ? ZombieBirthVitalsRules::HxyArmorHealthMultiplier : 1.0);
			out["zombieBirthVitals"][GameDataManager::GetInstance().ZombieTypeToEnumName(kind)]={
				{"known",value.known},{"body",value.body},{"helm",value.helm},{"shield",value.shield},{"bite",value.bite}};
		}
	}
	out["zombieNumber"] = board->mZombieNumber;
	out["hostileZombieCountForMusic"] = board->GetHostileZombieCountForMusic();
	out["mowerCount"] = static_cast<int>(board->mEntityRegistry.GetAllMowerIDs().size());
	int movingMowerCount = 0;
	int floatingIdleMowerCount = 0;
	out["mowers"] = nlohmann::json::array();
	for (int id : board->mEntityRegistry.GetAllMowerIDs()) {
		Mower* mower = board->mEntityRegistry.GetMower(id);
		if (!mower) continue;
		const bool moving = mower->mState == MowerState::MOVING;
		if (moving) ++movingMowerCount;
		if (!moving && mower->mMowerHeight == MowerHeight::IN_POOL) ++floatingIdleMowerCount;
		const Vector mowerPosition = mower->GetPosition();
		const float terrainY = board->GetMowerTerrainY(
			mower->mRow, mowerPosition.x + 40.0f);
		const auto* mowerShadow = mower->GetShadow();
		const Vector mowerShadowOffset = mowerShadow
			? mowerShadow->GetOffset() : Vector::zero();
		out["mowers"].push_back({
			{ "id", id }, { "row", mower->mRow },
			{ "renderOrder", mower->GetRenderOrder() },
			{ "renderLayer", static_cast<int>(mower->GetLayer()) },
			{ "type", MowerTypeName(mower->mMowerType) },
			{ "state", moving ? "MOVING" : "IDLE" },
			{ "height", MowerHeightName(mower->mMowerHeight) },
			{ "track", mower->GetCurrentTrackName() },
			{ "animationType", static_cast<int>(mower->GetAnimationType()) },
			{ "animationPlaying", mower->IsAnimationPlaying() },
			{ "visualY", mower->GetVisualPosition().y },
			{ "shadowOffsetXInt", static_cast<int>(std::lround(mowerShadowOffset.x)) },
			{ "shadowOffsetYInt", static_cast<int>(std::lround(mowerShadowOffset.y)) },
			{ "xInt", static_cast<int>(std::lround(mowerPosition.x)) },
			{ "yInt", static_cast<int>(std::lround(mowerPosition.y)) },
			{ "terrainYOffsetOn1000", static_cast<int>(std::lround(
				(mowerPosition.y - terrainY) * 1000.0f)) },
		});
	}
	out["movingMowerCount"] = movingMowerCount;
	out["floatingIdleMowerCount"] = floatingIdleMowerCount;
	out["devNoCooldown"] = GameAPP::mDevNoCooldown;
	out["devFreePlant"] = GameAPP::mDevFreePlant;
	out["devSpawnPaused"] = GameAPP::mDevSpawnPaused;
	out["devSelectedLevel"] = gameApp.mDeveloperSelectedLevel;
	out["devSelectedZombie"] = gameApp.mDeveloperSelectedZombie;
	out["timeScaleOn1000"] =
		static_cast<int>(std::lround(DeltaTime::GetTimeScale() * 1000.0f));
	out["adventureLevel"] = gameApp.GetAdventureProgress().level;
	out["plantDefinitions"] = nlohmann::json::object();
	for (PlantType type : GameDataManager::GetInstance().GetAllPlantTypes()) {
		const PlantSimulationProfile& simulation =
			GameDataManager::GetInstance().GetPlantSimulationProfile(type);
		out["plantDefinitions"][PlantTypeName(type)] = {
			{ "sunCost", GameDataManager::GetInstance().GetPlantSunCost(type) },
			{ "skillCard", GameDataManager::GetInstance().IsSkillCard(type) },
			{ "cooldownMs", static_cast<int>(std::lround(
				GameDataManager::GetInstance().GetPlantCooldown(type) * 1000.0f)) },
			{ "simulationBaseHealth", simulation.baseHealth },
			{ "simulationAttackDpsOn100", static_cast<int>(
				std::lround(simulation.attackDps * 100.0f)) },
			{ "simulationAttackRowRadius", simulation.attackRowRadius },
			{ "simulationSunPerSecondOn100", static_cast<int>(
				std::lround(simulation.sunPerSecond * 100.0f)) },
			{ "simulationFirstSunDelayMs", static_cast<int>(
				std::lround(simulation.firstSunDelay * 1000.0f)) },
			{ "simulationMagneticPulseCooldownMs", static_cast<int>(
				std::lround(simulation.magneticPulseCooldown * 1000.0f)) },
			{ "simulationMagneticPulseRadius", static_cast<int>(
				std::lround(simulation.magneticPulseRadius)) },
			{ "simulationMagneticPulseParalysisMs", static_cast<int>(
				std::lround(simulation.magneticPulseParalysisDuration * 1000.0f)) },
			{ "simulationMagneticSearchRowRadius", simulation.magneticSearchRowRadius },
			{ "simulationMagneticSearchRadiusOn1000", static_cast<int>(
				std::lround(simulation.magneticSearchRadiusInCells * 1000.0f)) },
			{ "simulationMagneticEatingSearchRadiusOn1000", static_cast<int>(
				std::lround(simulation.magneticEatingSearchRadiusInCells * 1000.0f)) },
			{ "simulationCobBlastCooldownMs", static_cast<int>(
				std::lround(simulation.cobBlastCooldown * 1000.0f)) },
			{ "simulationCobBlastDamage", static_cast<int>(
				std::lround(simulation.cobBlastDamage)) },
			{ "simulationCobBlastRadius", static_cast<int>(
				std::lround(simulation.cobBlastRadius)) },
			{ "simulationCobBlastRowRadius", simulation.cobBlastRowRadius },
			{ "simulationDaytimeDormant", simulation.daytimeDormant },
			{ "simulationPersistent", simulation.persistent },
			{ "simulationFuturePlantable", simulation.futurePlantable },
			{ "simulationSupportOnly", simulation.supportOnly },
		};
	}
	out["polarMidgameResources"] = {
		{ "northStarReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_NORTHSTARFLOWER) },
		{ "northStarCardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_NORTHSTARFLOWER, false) != nullptr },
		{ "northStarHeadTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_NORTHSTARFLOWER_HEAD, false) != nullptr },
		{ "iceMirrorReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_ICEMIRRORGRASS) },
		{ "iceMirrorCardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ICEMIRRORGRASS, false) != nullptr },
		{ "iceMirrorBodyTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ICEMIRRORGRASS_BODY, false) != nullptr },
		{ "thermalPulseTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_PROJECTILETHERMALPULSE, false) != nullptr },
		{ "thermalLauncherReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_THERMAL_SNIPER_LAUNCHER) },
		{ "thermalGogglesTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_THERMAL_GOGGLES, false) != nullptr },
		{ "thermalPackTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_THERMAL_PACK, false) != nullptr },
		{ "thermalRifleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_THERMAL_RIFLE, false) != nullptr },
	};
	out["flowerPotResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_FLOWERPOT) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_FLOWERPOT, false) != nullptr },
	};
	out["cabbagePultResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_CABBAGEPULT) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_CABBAGEPULT, false) != nullptr },
		{ "projectileTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_CABBAGEPULT_CABBAGE, false) != nullptr },
	};
	out["kernelPultResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_KERNELPULT) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_CORNPULT, false) != nullptr },
		{ "kernelTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_CORNPULT_KERNAL, false) != nullptr },
		{ "butterTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_CORNPULT_BUTTER, false) != nullptr },
		{ "butterSplatTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_CORNPULT_BUTTER_SPLAT, false) != nullptr },
		{ "kernelSoundsLoaded", ResourceManager::GetInstance().HasSound(
			ResourceKeys::Sounds::SOUND_KERNELPULT)
			&& ResourceManager::GetInstance().HasSound(
				ResourceKeys::Sounds::SOUND_KERNELPULT2) },
		{ "butterSoundLoaded", ResourceManager::GetInstance().HasSound(
			ResourceKeys::Sounds::SOUND_BUTTER) },
	};
	out["melonPultResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_MELONPULT) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_MELONPULT, false) != nullptr },
		{ "projectileTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_MELONPULT_MELON, false) != nullptr },
		{ "bodyTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_MELONPULT_BLINK1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_MELONPULT_BLINK2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_MELONPULT_BODY, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_MELONPULT_EYEBROW, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_MELONPULT_STALK, false) != nullptr },
		{ "particleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_MELONPULT_PARTICLES, false) != nullptr },
		{ "impactSoundsLoaded", ResourceManager::GetInstance().HasSound(
			ResourceKeys::Sounds::SOUND_MELONIMPACT)
			&& ResourceManager::GetInstance().HasSound(
				ResourceKeys::Sounds::SOUND_MELONIMPACT2) },
	};
	out["winterMelonResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_WINTERMELON) },
		{ "cardTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_WINTERMELON, false) != nullptr },
		{ "projectileTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_WINTERMELON_PROJECTILE, false) != nullptr },
		{ "bodyTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_WINTERMELON_BASKET, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_WINTERMELON_BASKET_OVERLAY, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_WINTERMELON_BLINK1, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_WINTERMELON_BLINK2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_WINTERMELON_EYEBROW, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_WINTERMELON_MELON, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_WINTERMELON_STALK, false) != nullptr },
		{ "sharedLeafTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_PEASHOOTER_FRONTLEAF, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_LEFTTIP, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_PEASHOOTER_FRONTLEAF_RIGHTTIP, false) != nullptr },
		{ "particleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_WINTERMELON_PARTICLES, false) != nullptr },
		{ "impactSoundsLoaded", ResourceManager::GetInstance().HasSound(
			ResourceKeys::Sounds::SOUND_MELONIMPACT)
			&& ResourceManager::GetInstance().HasSound(
				ResourceKeys::Sounds::SOUND_MELONIMPACT2) },
		{ "chillSoundsLoaded", ResourceManager::GetInstance().HasSound(
			ResourceKeys::Sounds::SOUND_SNOW_PEA_SPARKLES)
			&& ResourceManager::GetInstance().HasSound(
				ResourceKeys::Sounds::SOUND_COOLDOWNZOMBIE) },
	};
	out["catapultResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_CATAPULT_ZOMBIE) },
		{ "charredReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_CATAPULT_CHARRED) },
		{ "basketballTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_CATAPULT_BASKETBALL, false) != nullptr },
		{ "sidingDamageTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_CATAPULT_SIDING_DAMAGE, false) != nullptr },
		{ "poleDamageTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_CATAPULT_POLE_DAMAGE, false) != nullptr },
		{ "poleDamageWithBallTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_CATAPULT_POLE_DAMAGE_WITHBALL, false) != nullptr },
		{ "basketballSoundLoaded", ResourceManager::GetInstance().HasSound(
			ResourceKeys::Sounds::SOUND_BASKETBALL) },
	};
	out["eliteCatapultResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_ELITE_CATAPULT_ZOMBIE) },
		{ "sidingTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_ELITE_CATAPULT_SIDING,
			false) != nullptr },
		{ "sidingDamageTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_CATAPULT_SIDING_DAMAGE,
			false) != nullptr },
		{ "manholeTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ELITE_CATAPULT_MANHOLE,
			false) != nullptr },
	};
	out["roofMarshalResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_ROOF_MARSHAL_ZOMBIE) },
		{ "assaultFlagReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_ROOF_MARSHAL_ASSAULT_FLAG) },
		{ "assaultFlagTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_FLAG1,
			false) != nullptr },
		{ "bodyTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_ROOFMARSHAL_BODY,
			false) != nullptr },
		{ "hatTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_ROOFMARSHAL_HAT,
			false) != nullptr },
		{ "tieTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_ROOFMARSHAL_TIE,
			false) != nullptr },
		{ "brokenArmTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_ROOFMARSHAL_OUTERARM_UPPER2,
			false) != nullptr },
		{ "headParticleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIE_ROOF_MARSHAL_HEAD,
			false) != nullptr },
	};
	out["hijackerResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_HIJACKER_ZOMBIE) },
		{ "bodyTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_HIJACKER_BODY1, false) != nullptr },
		{ "receiverTexturesLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_HIJACKER_BOX, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_HIJACKER_BOX2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_HIJACKER_HANDLE, false) != nullptr },
		{ "headTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_HIJACKER_HEAD, false) != nullptr },
		{ "brokenArmTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_HIJACKER_OUTERARM_LOWER2,
			false) != nullptr },
		{ "headParticleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIE_HIJACKER_HEAD, false) != nullptr },
		{ "armParticleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIE_HIJACKER_ARM, false) != nullptr },
		{ "humSoundLoaded", ResourceManager::GetInstance().HasSound(
			ResourceKeys::Sounds::SOUND_HIJACKER_HUM) },
		{ "executeSoundLoaded", ResourceManager::GetInstance().HasSound(
			ResourceKeys::Sounds::SOUND_HIJACKER_EXECUTE) },
		{ "executeSoundPlayRequests", AudioSystem::GetSoundPlayRequestCount(
			ResourceKeys::Sounds::SOUND_HIJACKER_EXECUTE) },
	};
	out["gargantuarResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_GARGANTUAR_ZOMBIE) },
		{ "charredReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_GARGANTUAR_CHARRED) },
		{ "telephonePoleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_GARGANTUAR_TELEPHONEPOLE,
			false) != nullptr },
		{ "duckSignTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_GARGANTUAR_DUCKXING,
			false) != nullptr },
		{ "zombieWeaponTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_ZOMBIE_GARGANTUAR_ZOMBIE,
			false) != nullptr },
		{ "damageTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_GARGANTUAR_BODY1_2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_GARGANTUAR_BODY1_3, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_GARGANTUAR_OUTERARM_LOWER2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_GARGANTUAR_FOOT2, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_GARGANTUAR_HEAD2, false) != nullptr },
		{ "redEyeHeadTexturesLoaded",
			ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_GARGANTUAR_HEAD_REDEYE, false) != nullptr
			&& ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_GARGANTUAR_HEAD2_REDEYE,
				false) != nullptr },
		{ "actionSoundsLoaded", ResourceManager::GetInstance().HasSound(
			ResourceKeys::Sounds::SOUND_GARGANTUAR_THUMP)
			&& ResourceManager::GetInstance().HasSound(ResourceKeys::Sounds::SOUND_LOWGROAN)
			&& ResourceManager::GetInstance().HasSound(ResourceKeys::Sounds::SOUND_LOWGROAN2)
			&& ResourceManager::GetInstance().HasSound(ResourceKeys::Sounds::SOUND_SWING)
			&& ResourceManager::GetInstance().HasSound(ResourceKeys::Sounds::SOUND_IMP)
			&& ResourceManager::GetInstance().HasSound(ResourceKeys::Sounds::SOUND_IMP2)
			&& ResourceManager::GetInstance().HasSound(ResourceKeys::Sounds::SOUND_GARGANTUDEATH) },
	};
	out["impResources"] = {
		{ "reanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_IMP_ZOMBIE) },
		{ "charredReanimationLoaded", ResourceManager::GetInstance().HasReanimation(
			ResourceKeys::Reanimations::REANIM_IMP_CHARRED) },
		{ "headParticleTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Particles::PARTICLE_ZOMBIE_IMPHEAD, false) != nullptr },
		{ "armBoneTextureLoaded", ResourceManager::GetInstance().GetTexture(
			ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_IMP_ARM1_BONE, false) != nullptr },
	};
	out["cards"] = nlohmann::json::array();
	out["carryVine"] = {
		{ "reanimLoaded", ResourceManager::GetInstance().HasReanimation(ResourceKeys::Reanimations::REANIM_CARRYVINE) },
		{ "cardLoaded", ResourceManager::GetInstance().GetTexture(ResourceKeys::Textures::IMAGE_CARRYVINE, false) != nullptr },
		{ "basketLoaded", ResourceManager::GetInstance().GetTexture(ResourceKeys::Textures::IMAGE_CARRYVINE_BASKET, false) != nullptr },
		{ "sourceID", gs->GetCardSlotManager() ? gs->GetCardSlotManager()->GetRelocationSourceID() : NULL_PLANT_ID },
	};
	if (CardSlotManager* cardManager = gs->GetCardSlotManager()) {
		for (Card* card : cardManager->GetCards()) {
			if (!card) continue;
			Transform* transform = card->GetTransform();
			if (!transform) continue;
			const double recharge = board->GetPlantCardRechargeMultiplier(card->GetGameplayPlantType());
			nlohmann::json cardState = {
				{ "type", PlantTypeName(card->GetPlantType()) },
				{ "gameplayType", PlantTypeName(card->GetGameplayPlantType()) },
				{ "xInt", static_cast<int>(std::lround(
					transform->GetPosition().x)) },
				{ "yInt", static_cast<int>(std::lround(
					transform->GetPosition().y)) },
				{ "ready", card->IsReady() },
				{ "selected", card->IsSelected() },
				{ "cooldown", card->IsCooldown() },
				{ "sunCost", card->GetSunCost() },
				{ "cooldownRemainingMs", static_cast<int>(std::lround(card->GetCooldownTimer() * 1000.0f)) },
				// 原字段保留基础工作量；有效秒数读取与真实冷却/预测相同的逐卡倍率。
				{ "rechargeMultiplier", recharge },
				{ "cooldownEffectiveRemainingMs", static_cast<int>(std::lround(card->GetCooldownTimer() / recharge * 1000.0)) },
				{ "cooldownEffectiveTimeMs", static_cast<int>(std::lround(card->GetCooldownTime() / recharge * 1000.0)) },
			};
			if (card->GetPlantType() == PlantType::PLANT_IMITATER) {
				cardState["imitaterTarget"] = PlantTypeName(card->GetImitaterTarget());
			}
			if (card->GetGameplayPlantType() == PlantType::PLANT_BLOVER) {
				cardState["bloverDirection"] =
					WindDirectionName(card->GetBloverDirection());
			}
			out["cards"].push_back(std::move(cardState));
		}
	}
	out["cardCount"] = static_cast<int>(out["cards"].size());

	// 奖杯（在场时给坐标，否则 null）——胜利路径冒烟测试的断言抓手
	if (auto trophy = board->mTrophy.lock()) {
		out["trophy"] = { { "x", trophy->GetPosition().x }, { "y", trophy->GetPosition().y } };
	}
	else {
		out["trophy"] = nullptr;
	}

	// 弹坑（毁灭菇）——阻种/消退/地形外观的断言抓手；timeLeftInt 整数投影供 equals，浮点勿断言
	out["craters"] = nlohmann::json::array();
	for (auto& weak : board->mCraters) {
		auto crater = weak.lock();
		if (!crater || !crater->IsActive()) continue;
		const std::string& textureKey = crater->GetTextureKey();
		out["craters"].push_back({
			{ "row", crater->mRow }, { "col", crater->mColumn },
			{ "timeLeftInt", static_cast<int>(crater->mTimeLeft) },
			{ "textureKey", textureKey },
			{ "textureLoaded",
				ResourceManager::GetInstance().GetTexture(textureKey, false) != nullptr },
		});
	}

	// 屏幕抖动：shakeOn 整数投影供 equals（1=抖动中）；offset 浮点仅供人工排查，勿断言
	{
		const Vector shake = board->GetShakeOffset();
		out["shake"] = {
			{ "shakeOn", (shake.x != 0.0f || shake.y != 0.0f) ? 1 : 0 },
			{ "offsetX", shake.x }, { "offsetY", shake.y },
		};
	}

	// 四大关迷雾：逐列 alpha、驱散比例和贴图分份数均给稳定整数抓手。
	{
		static const std::array<std::string, 8> fogTextureKeys = {
			ResourceKeys::Textures::IMAGE_FOG_PART_0,
			ResourceKeys::Textures::IMAGE_FOG_PART_1,
			ResourceKeys::Textures::IMAGE_FOG_PART_2,
			ResourceKeys::Textures::IMAGE_FOG_PART_3,
			ResourceKeys::Textures::IMAGE_FOG_PART_4,
			ResourceKeys::Textures::IMAGE_FOG_PART_5,
			ResourceKeys::Textures::IMAGE_FOG_PART_6,
			ResourceKeys::Textures::IMAGE_FOG_PART_7,
		};
		int loadedTextureParts = 0;
		for (const std::string& key : fogTextureKeys) {
			if (ResourceManager::GetInstance().GetTexture(key, false)) {
				++loadedTextureParts;
			}
		}
		out["fog"] = {
			{ "supported", board->SupportsStageFog() },
			{ "weatherSupported", board->SupportsFogWeather() },
			{ "planternMechanicsSupported", board->SupportsPlanternMechanics() },
			{ "initialized", board->IsFogWeatherInitialized() },
			{ "intensity", FogWeatherIntensityName(board->GetFogWeatherIntensity()) },
			{ "layerCount", board->GetFogLayerCount() },
			{ "baseLeftColumn", board->GetBaseFogLeftColumn() },
			{ "effectiveLeftColumn", board->GetEffectiveFogLeftColumn() },
			{ "drawRows", board->GetFogDrawRowCount() },
			{ "visibleCells", board->GetVisibleFogCellCount() },
			{ "maxAlpha", board->GetMaximumFogAlpha() },
			{ "dispersalPct", static_cast<int>(std::lround(
				board->GetFogDispersal() * 100.0f)) },
			{ "offsetXInt", static_cast<int>(std::lround(board->GetFogVisualOffsetX())) },
			{ "remaining", board->GetFogWeatherTimer() },
			{ "forecastReady", board->HasFogWeatherForecast() },
			{ "forecastDisrupted", board->IsFogWeatherForecastDisrupted() },
			{ "forecastIntensity", FogWeatherIntensityName(
				board->GetForecastFogWeatherIntensity()) },
			{ "lockedActualIntensity", FogWeatherIntensityName(
				board->GetActualForecastFogWeatherIntensity()) },
			{ "denseChancePct", board->GetDenseFogChancePercent() },
			{ "texturePartsLoaded", loadedTextureParts },
			{ "columnMaxAlpha", nlohmann::json::array() },
			{ "cellAlpha", nlohmann::json::array() },
		};
		for (int row = 0; row < board->GetFogDrawRowCount(); ++row) {
			nlohmann::json rowAlpha = nlohmann::json::array();
			for (int col = 0; col < board->mColumns; ++col) {
				rowAlpha.push_back(static_cast<int>(std::lround(
					board->GetFogCellAlpha(row, col))));
			}
			out["fog"]["cellAlpha"].push_back(std::move(rowAlpha));
		}
		for (int col = 0; col < board->mColumns; ++col) {
			float maximum = 0.0f;
			for (int row = 0; row < board->GetFogDrawRowCount(); ++row) {
				maximum = std::max(maximum, board->GetFogCellAlpha(row, col));
			}
			out["fog"]["columnMaxAlpha"].push_back(
				static_cast<int>(std::lround(maximum)));
		}
	}

	// 路灯花核心状态单独导出，避免把玩法控制塞进天气预报 UI 状态。
	{
		Plantern* plantern = board->GetActivePlantern();
		out["plantern"] = {
			{ "supported", board->SupportsPlanternMechanics() },
			{ "active", plantern != nullptr },
			{ "menuOpen", gs->GetCardSlotManager()
				&& gs->GetCardSlotManager()->IsPlanternGearMenuOpen() },
			{ "id", plantern ? plantern->mPlantID : NULL_PLANT_ID },
			{ "fuelTenths", static_cast<int>(std::lround(
				board->GetPlanternFuel() * 10.0f)) },
			{ "pendingFuelTenths", plantern ? static_cast<int>(std::lround(
				plantern->GetPendingFuel() * 10.0f)) : 0 },
			{ "fuelPct", static_cast<int>(std::lround(
				board->GetPlanternFuelRatio() * 100.0f)) },
			{ "capacity", static_cast<int>(Plantern::FUEL_CAPACITY) },
			{ "gear", plantern ? PlanternGearName(plantern->GetGear()) : "NONE" },
			{ "gearValue", board->GetPlanternGearValue() },
			{ "burnRateTenths", plantern ? static_cast<int>(std::lround(
				plantern->GetCurrentBurnRate() * 10.0f)) : 0 },
			{ "lowFuelWarningOn", board->SupportsPlanternMechanics()
				&& plantern && plantern->IsFuelLow() },
			{ "fullHintOn", board->GetPlanternFuelFullHintTimer() > 0.0f },
			{ "dropAccumulatorPct", static_cast<int>(std::lround(
				board->GetMistFuelDropAccumulator() * 100.0f)) },
			{ "assignedThisWave", board->GetMistFuelAssignedThisWave() },
			{ "scarcityPct", static_cast<int>(std::lround(
				board->GetMistFuelScarcityFactor() * 100.0f)) },
			{ "rewardAmount", board->GetMistFuelRewardAmount() },
			{ "waveBudget", board->GetMistFuelWaveBudget() },
			{ "intakeLimit", plantern ? static_cast<int>(std::lround(
				plantern->GetWaveIntakeLimit())) : board->GetMistFuelWaveBudget() },
			{ "baseCarrierChancePct", static_cast<int>(std::lround(
				board->GetMistFuelBaseCarrierChance() * 100.0f)) },
			{ "heavyCarrierBonusPct", static_cast<int>(std::lround(
				board->GetMistFuelHeavyCarrierBonus() * 100.0f)) },
			{ "fuelTextureLoaded", ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_MISTFUEL, false) != nullptr },
			{ "illuminationPct", nlohmann::json::array() },
		};
		for (int row = 0; row < board->mRows; ++row) {
			nlohmann::json rowIllumination = nlohmann::json::array();
			for (int col = 0; col < board->mColumns; ++col) {
				rowIllumination.push_back(static_cast<int>(std::lround(
					board->GetPlanternIllumination(row, col) * 100.0f)));
			}
			out["plantern"]["illuminationPct"].push_back(std::move(rowIllumination));
		}
	}

    out["watersideFlood"] = {
        {"enabled", board->SupportsWatersideFlood()},
        {"waterMilli", static_cast<int>(std::lround(board->GetWatersideWater() * 1000))},
        {"rateMilli", static_cast<int>(std::lround(board->GetWatersideWaterRate() * 1000))},
        {"drowningSeconds", WatersideFloodRules::DrowningSeconds},
        {"overflowMilli", static_cast<int>(std::lround(board->GetWatersideOverflow() * 1000))},
        {"overflowCapacity", WatersideFloodRules::OverflowCapacity},
        {"warningMs", static_cast<int>(std::lround(board->GetWatersideSurgeWarning() * 1000))},
        {"surgeTargets", board->GetWatersideSurgeTargets()},
        {"surgeTargetCount", board->GetWatersideSurgeTargets().size()},
        {"surgeCount", board->GetWatersideSurgeCount()},
        {"potGraceSeconds", WatersideFloodRules::PotGraceSeconds},
        {"floodedCells", 0}, {"fullRows", nlohmann::json::array()}
    };
    for (int r = 0; r < board->mRows; ++r) {
        if (board->IsEntireRowFlooded(r)) out["watersideFlood"]["fullRows"].push_back(r);
        for (int c = 0; c < board->mColumns; ++c)
            if (board->IsFloodedSquare(r,c)) out["watersideFlood"]["floodedCells"] = out["watersideFlood"]["floodedCells"].get<int>() + 1;
    }
    if (board->SupportsWatersideFlood()) {
        for (const auto& [name, grid] : std::array<std::pair<const char*, Vector>, 4>{
            std::pair{"left", Vector(-2, 2)}, std::pair{"right", Vector(board->mColumns+1, 2)},
            std::pair{"top", Vector(4, -2)}, std::pair{"bottom", Vector(4, board->mRows+1)}}) {
            const Vector point = board->GetCellCenterPosition(static_cast<int>(grid.y), static_cast<int>(grid.x));
            out["watersideFlood"]["outerWater"][name] = board->GetWatersideFloodDepthAt(point.x, point.y) >= 0.0f;
        }
    }
	// 黑夜天气：倍率与 alpha 另给整数投影，避免 AutoTest 对浮点做严格 equals。
	{
		const float zombieRain = board->GetZombieRainSpeedMultiplier();
		const float hostileWind = board->GetZombieWindMoveMultiplier(false);
		const float charmedWind = board->GetZombieWindMoveMultiplier(true);
		const float gustDrift = board->GetZombieGustDriftVelocity();
		const float plantRain = board->GetPlantRainActionSpeedMultiplier();
		const float weatherPressure = board->GetWeatherPressureFactor();
		const float perkAttack = static_cast<float>(
			board->GetPerkManager().GetPlantAttackSpeedMultiplier());
		out["weather"] = {
			{ "intensity", RainIntensityName(board->GetRainIntensity()) },
			{ "rainEffect", board->GetRainVisualEffectName() },
			{ "stormyNightForecast", board->IsStormyNightForecastActive() },
			{ "stormyNightActive", board->IsStormyNightActive() },
			{ "stormyNightInitialized", board->IsStormyNightInitialized() },
			{ "stormFlashPattern", board->GetStormyNightFlashPattern() },
			{ "stormFlashRemainingMs", static_cast<int>(std::lround(
				board->GetStormyNightFlashTimer() * 1000.0f)) },
			{ "stormFlashOn", board->IsStormyNightFlashOn() },
			{ "stormBlackAlpha", static_cast<int>(std::lround(
				board->GetStormyNightBlackAlpha())) },
			{ "stormWhiteAlpha", static_cast<int>(std::lround(
				board->GetStormyNightWhiteAlpha())) },
			{ "previousIntensity", RainIntensityName(board->GetPreviousRainIntensity()) },
			{ "initialized", board->IsWeatherInitialized() },
			{ "transitionOn", board->IsWeatherTransitionActive() },
			{ "transitionRemaining", board->GetWeatherTransitionTimer() },
			{ "canIntensify", board->CanRainIntensify() },
			{ "canHold", board->CanRainHold() },
			{ "forecastReady", board->HasWeatherForecast() },
			{ "forecastDisrupted", board->IsWeatherForecastDisrupted() },
			{ "disruptibleForecast", board->HasDisruptibleWeatherForecast() },
			{ "panelInterferenceActive", board->IsWeatherPanelInterferenceActive() },
			{ "panelInterferenceRemainingMs", static_cast<int>(std::lround(
				board->GetWeatherPanelInterferenceTimer() * 1000.0f)) },
			{ "panelInterferenceMaximumMs", static_cast<int>(std::lround(
				board->GetMaximumWeatherPanelInterferenceDuration() * 1000.0f)) },
			{ "forecastIntensity", RainIntensityName(board->GetForecastRainIntensity()) },
			{ "lockedActualIntensity", RainIntensityName(board->GetActualForecastRainIntensity()) },
			{ "forecastPlausible", board->IsWeatherForecastPlausible() },
			{ "forecastAccuracyPct", board->GetCurrentWeatherForecastAccuracyPercent() },
			{ "pendingTyphoonPrepared", board->HasPendingHeavyTyphoon() },
			{ "pendingTyphoonOpeningProtected", board->IsPendingHeavyTyphoonOpeningProtected() },
			{ "pendingTyphoonStrength", TyphoonStrengthName(board->GetPendingHeavyTyphoonStrength()) },
			{ "pendingPromptVariant", board->GetPendingHeavyRainPromptVariant() },
			{ "heavyRainPromptShown", board->HasShownHeavyRainPrompt() },
			{ "weakWeatherPhasesSinceHeavy", board->GetWeakWeatherPhasesSinceHeavy() },
			{ "heavyWeatherForced", board->IsHeavyWeatherForced() },
			{ "newClearWeight", board->GetCurrentNewWeatherWeight(RainIntensity::CLEAR) },
			{ "newLightWeight", board->GetCurrentNewWeatherWeight(RainIntensity::LIGHT) },
			{ "newMediumWeight", board->GetCurrentNewWeatherWeight(RainIntensity::MEDIUM) },
			{ "newHeavyWeight", board->GetCurrentNewWeatherWeight(RainIntensity::HEAVY) },
			{ "remaining", board->GetWeatherTimer() },
			{ "lightningRemaining", board->GetLightningTimer() },
			{ "pressurePct", static_cast<int>(std::lround(weatherPressure * 100.0f)) },
			{ "zombieSpeedPct", static_cast<int>(std::lround(zombieRain * 100.0f)) },
			{ "typhoonStrength", TyphoonStrengthName(board->GetTyphoonStrength()) },
			{ "typhoonSupported", board->SupportsTyphoon() },
			{ "openingTyphoonProtectionActive", board->IsOpeningTyphoonProtectionActive() },
			{ "typhoonChancePct", board->GetCurrentTyphoonChancePercent() },
			{ "heavyPhasesWithoutTyphoon", board->GetHeavyPhasesWithoutTyphoon() },
			{ "eliteDancersSpawnedThisWave", board->GetEliteDancersSpawnedThisWave() },
			{ "reinforcedDoorsSpawnedThisWave", board->GetReinforcedDoorsSpawnedThisWave() },
			{ "elitePolevaultersSpawnedThisWave", board->GetElitePolevaultersSpawnedThisWave() },
			{ "gildedZambonisSpawnedThisWave", board->GetGildedZambonisSpawnedThisWave() },
			{ "eliteDolphinRidersSpawnedThisWave", board->GetEliteDolphinRidersSpawnedThisWave() },
			{ "eliteJackInTheBoxesSpawnedThisWave", board->GetEliteJackInTheBoxesSpawnedThisWave() },
			{ "eliteDiggersSpawnedThisWave", board->GetEliteDiggersSpawnedThisWave() },
			{ "elitePogosSpawnedThisWave", board->GetElitePogosSpawnedThisWave() },
			{ "eliteLaddersSpawnedThisWave", board->GetEliteLaddersSpawnedThisWave() },
			{ "eliteCatapultsSpawnedThisWave", board->GetEliteCatapultsSpawnedThisWave() },
			{ "redeyeGargantuarsSpawnedThisWave",
				board->GetRedeyeGargantuarsSpawnedThisWave() },
			{ "insulatorsSpawnedThisWave", board->GetInsulatorsSpawnedThisWave() },
			{ "hijackersSpawnedThisWave", board->GetHijackersSpawnedThisWave() },
			{ "hijackerSpawnCooldownWavesRemaining",
				board->GetHijackerSpawnCooldownWavesRemaining() },
			{ "hijackerSpawnBlockedThisWave", board->IsHijackerSpawnBlockedThisWave() },
			{ "groundingZombiesSpawnedThisWave",
				board->GetGroundingZombiesSpawnedThisWave() },
			{ "bobsledTeamsSpawnedThisWave",
				board->GetBobsledTeamsSpawnedThisWave() },
			{ "iceWallEngineersSpawnedThisWave",
				board->GetIceWallEngineersSpawnedThisWave() },
			{ "iceCrackDrillsSpawnedThisWave",
				board->GetIceCrackDrillsSpawnedThisWave() },
			{ "weatherJammersSpawnedThisWave",
				board->GetWeatherJammersSpawnedThisWave() },
			{ "iceStatueExecutionersSpawnedThisWave",
				board->GetIceStatueExecutionersSpawnedThisWave() },
			{ "salvageZombiesSpawnedThisWave", board->GetSalvageZombiesSpawnedThisWave() },
            { "sludgeZombiesSpawnedThisWave", board->GetSludgeZombiesSpawnedThisWave() },
            { "lotusParasolsSpawnedThisWave", board->GetLotusParasolsSpawnedThisWave() },
			{ "snowBurrowsSpawnedThisWave",
				board->GetSnowBurrowsSpawnedThisWave() },
			{ "snowBurrowTutorialHoleSpawnConsumed",
				board->HasConsumedSnowBurrowTutorialHoleSpawn() },
			{ "adaptiveHelmetsSpawnedThisWave",
				board->GetAdaptiveHelmetsSpawnedThisWave() },
			{ "adaptiveHelmetTutorialWaveSpawned",
				board->HasSpawnedAdaptiveHelmetTutorialWave() },
			{ "thermalSnipersSpawnedThisWave",
				board->GetThermalSnipersSpawnedThisWave() },
			{ "thermalSniperTutorialSpawned",
				board->HasSpawnedThermalSniperTutorial() },
			{ "auroraPriestsSpawnedThisWave",
				board->GetAuroraPriestsSpawnedThisWave() },
			{ "clockmakersSpawnedThisWave",
				board->GetClockmakersSpawnedThisWave() },
			{ "auroraPriestGuaranteeConsumed",
				board->HasConsumedAuroraPriestGuarantee() },
			{ "clockmakerGuaranteeConsumed",
				board->HasConsumedClockmakerGuarantee() },
			{ "pendingAuroraRiftCount", board->GetPendingAuroraRiftCount() },
			{ "temporalAnchorCount", board->GetTemporalAnchorCount() },
			{ "temporalAnchorTargetCount", board->GetTemporalAnchorTargetCount() },
			{ "dawnNavigationRemainingMs", static_cast<int>(std::lround(
				board->GetDawnNavigationTimer() * 1000.0f)) },
			{ "typhoonDecayRemaining", board->GetTyphoonStrengthTimer() },
			{ "windDirection", WindDirectionName(board->GetWindDirection()) },
			{ "windDirectionRemaining", board->GetWindDirectionTimer() },
			{ "windGustRemaining", board->GetWindGustTimer() },
			{ "gustsRemaining", board->GetTyphoonGustsRemaining() },
			{ "gustActive", board->IsTyphoonGustActive() },
			{ "activeGustStrength", TyphoonStrengthName(board->GetActiveGustStrength()) },
			{ "activeGustDirection", WindDirectionName(board->GetActiveGustDirection()) },
			{ "activeGustRemainingMs", static_cast<int>(std::lround(
				board->GetActiveGustTimer() * 1000.0f)) },
			{ "activeGustPlantMoveRemainingMs", static_cast<int>(std::lround(
				board->GetActiveGustPlantMoveTimer() * 1000.0f)) },
			{ "activeGustPlantMoved", board->HasActiveGustMovedPlants() },
			{ "zombieGustDriftSpeed", static_cast<int>(std::lround(gustDrift)) },
			{ "gustWarning", board->IsTyphoonGustWarning() },
			{ "lastGustMovedPlants", board->GetLastTyphoonMovedPlants() },
			{ "lastGustLostPlants", board->GetLastTyphoonLostPlants() },
			{ "lastGustBlockedPlantSteps", board->GetLastTyphoonBlockedPlantSteps() },
			{ "hostileWindMovePct", static_cast<int>(std::lround(hostileWind * 100.0f)) },
			{ "charmedWindMovePct", static_cast<int>(std::lround(charmedWind * 100.0f)) },
			{ "hostileCombinedMovePct", static_cast<int>(std::lround(zombieRain * hostileWind * 100.0f)) },
			{ "charmedCombinedMovePct", static_cast<int>(std::lround(zombieRain * charmedWind * 100.0f)) },
			{ "plantActionSpeedPct", static_cast<int>(std::lround(plantRain * 100.0f)) },
			{ "overlayAlpha", static_cast<int>(std::lround(board->GetRainOverlayAlpha())) },
			{ "roofRainBackgroundAlpha", static_cast<int>(std::lround(
				gs->GetRoofRainBackgroundAlpha())) },
			{ "rainSoundPlaying", AudioSystem::IsLoopingSoundPlaying(ResourceKeys::Sounds::SOUND_RAIN) },
			{ "thunderSoundLoaded", ResourceManager::GetInstance().GetSound(
				ResourceKeys::Sounds::SOUND_THUNDER) != nullptr },
			{ "thunderSoundPlayRequests", AudioSystem::GetSoundPlayRequestCount(
				ResourceKeys::Sounds::SOUND_THUNDER) },
			{ "combinedAttackIntervalOn1500",
				static_cast<int>(1500.0f / (plantRain * perkAttack) + 0.5f) },
			{ "screenFlashOn", gs->IsScreenFlashActive() },
			{ "screenFlashPeakAlpha", static_cast<int>(std::lround(gs->GetScreenFlashPeakAlpha())) },
			{ "lightningFlashOn", gs->IsLightningStrikeActive() },
			{ "lightningMainSegments", gs->GetLightningMainSegmentCount() },
			{ "lightningBranchSegments", gs->GetLightningBranchSegmentCount() },
			{ "lightningStrikeX", static_cast<int>(std::lround(gs->GetLightningStrikeX())) },
			{ "panelSlidePct", static_cast<int>(std::lround(gs->GetWeatherPanelSlide() * 100.0f)) },
			{ "panelHeight", static_cast<int>(std::lround(gs->GetWeatherPanelHeight())) },
			{ "forecastDisplayText", gs->GetWeatherForecastPanelText() },
			{ "currentNoticeOn", gs->IsCurrentWeatherNoticeActive() },
			{ "currentNoticeRemainingMs", static_cast<int>(std::lround(
				gs->GetCurrentWeatherNoticeTimer() * 1000.0f)) },
			{ "forecastFailureOn", gs->IsWeatherForecastFailureActive() },
			{ "forecastFailureRemainingMs", static_cast<int>(std::lround(
				gs->GetWeatherForecastFailureTimer() * 1000.0f)) },
			{ "failedForecastIntensity", RainIntensityName(gs->GetFailedForecastRainIntensity()) },
			{ "actualForecastIntensity", RainIntensityName(gs->GetActualForecastRainIntensity()) },
			{ "failedForecastTyphoonStrength",
				TyphoonStrengthName(gs->GetFailedForecastTyphoonStrength()) },
			{ "actualForecastTyphoonStrength",
				TyphoonStrengthName(gs->GetActualForecastTyphoonStrength()) },
		};
		out["weather"]["winter"] = {
			{ "supported", board->SupportsWinterTemperature() },
			{ "initialized", board->IsWinterTemperatureInitialized() },
			{ "openingColdWaveScript",
				AdventureProgression::HasOpeningColdWaveScript(board->mLevel) },
			{ "openingColdWavePlanInitialized",
				board->IsOpeningColdWavePlanInitialized() },
			{ "coldWaveForecastActive", board->HasColdWaveForecast() },
			{ "coldWaveForecastDisrupted", board->IsColdWaveForecastDisrupted() },
			{ "coldWaveDisruptionVisible",
				board->IsColdWaveForecastDisruptionVisible() },
			{ "coldWaveActive", board->IsColdWaveActive() },
			{ "coldWaveDisplayText", gs->GetColdWavePanelText() },
			{ "thermometerVisible", board->GetState() == BoardState::GAME
				&& board->SupportsWinterTemperature() },
			{ "thermometerMinimumTenths", static_cast<int>(std::lround(
				board->GetWinterMinimumTemperatureC() * 10.0f)) },
			{ "thermometerMaximumTenths", static_cast<int>(std::lround(
				board->GetWinterMaximumTemperatureC() * 10.0f)) },
			{ "thermometerFreezingTenths", static_cast<int>(std::lround(
				board->GetWinterFreezingTemperatureC() * 10.0f)) },
			{ "thermometerFillPct", static_cast<int>(std::lround(
				board->GetWinterTemperatureGaugeRatio() * 100.0f)) },
			{ "temperatureTenths", static_cast<int>(std::lround(
				board->GetAmbientTemperatureC() * 10.0f)) },
			{ "phase", ColdWavePhaseName(board->GetColdWavePhase()) },
			{ "strength", ColdWaveStrengthName(board->GetColdWaveStrength()) },
			{ "targetTemperatureTenths", static_cast<int>(std::lround(
				board->GetColdWaveTargetTemperatureC() * 10.0f)) },
			{ "coolingDurationMs", static_cast<int>(std::lround(
				board->GetColdWaveCoolingDuration() * 1000.0f)) },
			{ "holdDurationMs", static_cast<int>(std::lround(
				board->GetColdWaveHoldDuration() * 1000.0f)) },
			{ "thawDurationMs", static_cast<int>(std::lround(
				board->GetColdWaveThawDuration() * 1000.0f)) },
			{ "frostVariant", board->GetWinterFrostVariant() },
			{ "phaseRemainingMs", static_cast<int>(std::lround(
				board->GetColdWaveTimer() * 1000.0f)) },
			{ "frozenColumns", board->GetFrozenColumnCount() },
			{ "forecastFrozenColumns", board->GetForecastFrozenColumnCount() },
			{ "frostVisualColumnsOn1000", static_cast<int>(std::lround(
				board->GetWinterFrostVisualColumnCount() * 1000.0f)) },
			{ "firstFrozenColumn", board->GetFirstFrozenColumn() },
			{ "snowing", board->IsWinterPrecipitationSnow() },
			{ "typhoonSupported", board->SupportsTyphoon() },
			{ "precipitationEffect", board->GetRainVisualEffectName() },
		};
		nlohmann::json snowHoles = nlohmann::json::array();
		for (int row = 0; row < board->mRows; ++row) {
			snowHoles.push_back({
				{ "row", row },
				{ "column", board->GetSnowHoleColumn(row) },
				{ "phase", SnowHolePhaseName(board->GetSnowHolePhase(row)) },
				{ "remainingMs", static_cast<int>(std::lround(
					board->GetSnowHoleTimer(row) * 1000.0f)) },
			});
		}
		out["weather"]["polarNight"] = {
			{ "supported", board->SupportsPolarNightEnvironment() },
			{ "initialized", board->IsPolarNightInitialized() },
			{ "phase", PolarNightPhaseName(board->GetPolarNightPhase()) },
			{ "temperatureTenths", static_cast<int>(std::lround(
				board->GetPolarTemperatureC() * 10.0f)) },
			{ "humidityTenths", static_cast<int>(std::lround(
				board->GetPolarHumidityPercent() * 10.0f)) },
			{ "windTenths", static_cast<int>(std::lround(
				board->GetPolarWindSpeedMps() * 10.0f)) },
			{ "targetTemperatureTenths", static_cast<int>(std::lround(
				board->GetPolarTargetTemperatureC() * 10.0f)) },
			{ "targetHumidityTenths", static_cast<int>(std::lround(
				board->GetPolarTargetHumidityPercent() * 10.0f)) },
			{ "targetWindTenths", static_cast<int>(std::lround(
				board->GetPolarTargetWindSpeedMps() * 10.0f)) },
			{ "temperatureDanger", board->IsPolarTemperatureDangerous() },
			{ "humidityDanger", board->IsPolarHumidityDangerous() },
			{ "windDanger", board->IsPolarWindDangerous() },
			{ "windVisualPct", static_cast<int>(std::lround(
				board->GetPolarWindVisualStrength() * 100.0f)) },
			{ "verticalWind", VerticalWindDirectionName(
				board->GetPolarVerticalWindDirection()) },
			{ "allDangerRemainingMs", static_cast<int>(std::lround(
				std::max(0.0f, 5.0f - board->GetPolarAllDangerTimer()) * 1000.0f)) },
			{ "whiteoutCommitted", board->IsPolarWhiteoutCommitted() },
			{ "snowBlind", board->IsPolarSnowBlindActive() },
			{ "whiteoutVisualPct", static_cast<int>(std::lround(
				board->GetPolarWhiteoutVisualStrength() * 100.0f)) },
			{ "whiteoutRemainingMs", static_cast<int>(std::lround(
				board->GetPolarWhiteoutTimer() * 1000.0f)) },
			{ "gaugeFluctuationRemainingMs", static_cast<int>(std::lround(
				board->GetPolarFluctuationRemaining() * 1000.0f)) },
			{ "activeHoleCount", board->GetActiveSnowHoleCount() },
			{ "lastHoleBatchCreated", board->GetLastSnowHoleBatchCreated() },
			{ "pendingSpawnCount", board->GetPendingSnowHoleSpawnCount() },
			{ "finalWaveUpgradeApplied", board->IsPolarFinalWaveUpgradeApplied() },
			{ "holes", std::move(snowHoles) },
		};
		nlohmann::json runoffRows = nlohmann::json::array();
		int firstRunoffRow = -1;
		for (int row = 0; row < board->mRows; ++row) {
			if (!board->IsRoofRunoffRowSelected(row)) continue;
			if (firstRunoffRow < 0) firstRunoffRow = row;
			runoffRows.push_back(row);
		}
		out["weather"]["roofRunoff"] = {
			{ "supported", board->SupportsRoofRunoff() },
			{ "chargePct", static_cast<int>(std::lround(
				board->GetRoofRunoffChargeRatio() * 100.0f)) },
			{ "retainedChargePct", static_cast<int>(std::lround(
				board->GetRoofRunoffRetainedCharge())) },
			{ "phase", RoofRunoffPhaseName(board->GetRoofRunoffPhase()) },
			{ "rowMask", board->GetRoofRunoffRowMask() },
			{ "rowCount", board->GetRoofRunoffRowCount() },
			{ "rows", runoffRows },
			{ "guideCandidateRow", board->GetRoofRunoffGuideCandidateRow() },
			{ "guideCandidateSelected", board->IsRoofRunoffRowSelected(
				board->GetRoofRunoffGuideCandidateRow()) },
			{ "phaseRemainingMs", static_cast<int>(std::lround(
				board->GetRoofRunoffPhaseTimer() * 1000.0f)) },
			{ "flowProgressPct", static_cast<int>(std::lround(
				board->GetRoofRunoffFlowProgress() * 100.0f)) },
			{ "zombieDriftSpeed", static_cast<int>(std::lround(
				board->GetRoofRunoffZombieDriftVelocity(
					firstRunoffRow, board->GetRoofSlopeEndX() - 1.0f))) },
		};
		out["weather"]["nightRoofCharge"] = {
			{ "supported", board->SupportsNightRoofCharge() },
			{ "chargePct", static_cast<int>(std::lround(
				board->GetNightRoofChargeRatio() * 100.0f)) },
			{ "overchargePct", static_cast<int>(std::lround(
				board->GetNightRoofOvercharge())) },
			{ "phase", NightRoofChargePhaseName(board->GetNightRoofChargePhase()) },
			{ "row", board->GetNightRoofChargeRow() },
			{ "guided", board->IsNightRoofChargeGuided() },
			{ "guideID", board->GetNightRoofChargeGuideID() },
			{ "guideCandidateCount", board->mEntityRegistry.GetActiveNightRoofChargeGuideCount() },
			{ "routeUsedMonteCarlo", board->DidNightRoofChargeRouteUseMonteCarlo() },
			{ "routeDecisionMicros", board->GetNightRoofChargeRouteDecisionMicros() },
			{ "routeRolloutCount", board->GetNightRoofChargeRouteStats().rolloutCount },
			{ "routeCandidateCount", board->GetNightRoofChargeRouteStats().candidateCount },
			{ "routeSampledZombieCount", board->GetNightRoofChargeRouteStats().sampledZombieCount },
			{ "routeSampledPlantCount", board->GetNightRoofChargeRouteStats().sampledPlantCount },
			{ "routeBestScore", board->GetNightRoofChargeRouteStats().bestScore },
			{ "phaseRemainingMs", static_cast<int>(std::lround(
				board->GetNightRoofChargePhaseTimer() * 1000.0f)) },
			{ "dischargeProgressPct", static_cast<int>(std::lround(
				board->GetNightRoofChargeDischargeProgress() * 100.0f)) },
			{ "hijackerSelectionAttempted", board->HasNightRoofHijackerSelectionAttempted() },
			{ "hijackerID", board->GetNightRoofHijackerID() },
			{ "hijackerCandidateCount", board->mEntityRegistry.GetActiveNightRoofHijackerCount() },
			{ "hijackerRainChargeBonusPerSecondOn1000", static_cast<int>(std::lround(
				board->GetNightRoofHijackerRainChargeBonusPerSecond() * 1000.0f)) },
			{ "hijackerWarningExtended", board->IsNightRoofHijackerWarningExtended() },
			{ "hijackerFinalizing", board->IsNightRoofHijackerFinalizing() },
			{ "executionLine", board->GetNightRoofExecutionLine() },
			{ "executionLineVisible", gs->IsNightRoofExecutionLineVisible() },
			{ "hijackerPulseAlpha", static_cast<int>(std::lround(
				board->GetNightRoofHijackerPulseAlpha())) },
			{ "hijackersSpawnedThisWave", board->GetHijackersSpawnedThisWave() },
		};
	}
	out["prompts"] = {
		{ "activeCount", static_cast<int>(gs->GetPromptsForTesting().size()) },
		{ "entries", nlohmann::json::array() },
	};
	for (const PromptAnimation& prompt : gs->GetPromptsForTesting()) {
		out["prompts"]["entries"].push_back({
			{ "kind", prompt.contentType == PromptContentType::IMAGE ? "IMAGE" : "TEXT" },
			{ "isHeavyRainWarning",
				prompt.purpose == PromptPurpose::HEAVY_RAIN_WARNING },
			{ "content", prompt.content },
			{ "fontSize", prompt.fontSize },
			{ "colorR", static_cast<int>(std::lround(prompt.textColor.r)) },
			{ "colorG", static_cast<int>(std::lround(prompt.textColor.g)) },
			{ "colorB", static_cast<int>(std::lround(prompt.textColor.b)) },
			{ "usesUnscaledTime", prompt.useUnscaledTime },
			{ "appearDurationMs", static_cast<int>(std::lround(
				prompt.appearDuration * 1000.0f)) },
			{ "holdDurationMs", static_cast<int>(std::lround(
				prompt.holdDuration * 1000.0f)) },
			{ "fadeDurationMs", static_cast<int>(std::lround(
				prompt.fadeDuration * 1000.0f)) },
			{ "totalDurationMs", static_cast<int>(std::lround(
				(prompt.appearDuration + prompt.holdDuration
					+ prompt.fadeDuration) * 1000.0f)) },
		});
	}

	out["survivalRound"] = board->mIsSurvival ? board->mSurvivalRound : -1;
	out["loadRestoreActive"] = board->IsLoadRestoreActive();
    out["recoveredFromLevelLoadFailure"] = gs->RecoveredFromLevelLoadFailure();
	out["eliteScaredyShroomsPlanted"] = board->GetEliteScaredyShroomsPlanted();
	out["eliteScaredyShroomPlantLimit"] = board->GetEliteScaredyShroomPlantLimit();
	out["eliteScaredyShroomTotalPlantLimit"] = board->GetEliteScaredyShroomTotalPlantLimit();
	out["activeEliteScaredyShrooms"] = board->GetActiveEliteScaredyShroomCount();
	out["coldStorageBonusSelectActive"] = gs->IsColdStorageBonusSelectActive();
	// 兼容旧通用卡槽诊断；具体卡片（含炮卡）以 cards 的逐卡倍率为准。
	out["plantCardRechargeMultiplier"] = board->GetPlantCardRechargeMultiplier(PlantType::NUM_PLANT_TYPES);
	// 出怪池不分模式都 dump：冒险关卡验证 spawnlists.json 也要抓手（原先只在生存模式导出）
	out["spawnList"] = nlohmann::json::array();
	bool spawnListHasBobsledTeam = false;
	bool spawnListHasIceWallEngineer = false;
	bool spawnListHasIceCrackDrill = false;
	bool spawnListHasWeatherJammer = false;
	bool spawnListHasIceStatueExecutioner = false;
	bool spawnListHasGildedZamboni = false;
	for (ZombieType t : board->GetSpawnZombieList()) {
		out["spawnList"].push_back(ZombieTypeName(t));
		spawnListHasBobsledTeam = spawnListHasBobsledTeam
			|| t == ZombieType::ZOMBIE_BOBSLED_TEAM;
		spawnListHasIceWallEngineer = spawnListHasIceWallEngineer
			|| t == ZombieType::ZOMBIE_ICE_WALL_ENGINEER;
		spawnListHasIceCrackDrill = spawnListHasIceCrackDrill
			|| t == ZombieType::ZOMBIE_ICE_CRACK_DRILL;
		spawnListHasWeatherJammer = spawnListHasWeatherJammer
			|| t == ZombieType::ZOMBIE_WEATHER_JAMMER;
		spawnListHasIceStatueExecutioner = spawnListHasIceStatueExecutioner
			|| t == ZombieType::ZOMBIE_ICE_STATUE_EXECUTIONER;
		spawnListHasGildedZamboni = spawnListHasGildedZamboni
			|| t == ZombieType::ZOMBIE_GILDED_ZAMBONI;
	}
	out["spawnTypeCount"] = static_cast<int>(board->GetSpawnZombieList().size());
	out["spawnListHasBobsledTeam"] = spawnListHasBobsledTeam;
	out["spawnListHasIceWallEngineer"] = spawnListHasIceWallEngineer;
	out["spawnListHasIceCrackDrill"] = spawnListHasIceCrackDrill;
	out["spawnListHasWeatherJammer"] = spawnListHasWeatherJammer;
	out["spawnListHasIceStatueExecutioner"] = spawnListHasIceStatueExecutioner;
	out["spawnListHasGildedZamboni"] = spawnListHasGildedZamboni;
	out["survivalPoolGildedZamboniEligible"] = board->CanZombieTypeEnterSurvivalPool(
		ZombieType::ZOMBIE_GILDED_ZAMBONI, board->mSurvivalRound);
	out["survivalPoolZamboniEligible"] = board->CanZombieTypeEnterSurvivalPool(
		ZombieType::ZOMBIE_ZAMBONI, board->mSurvivalRound);
	out["survivalPoolSnowBurrowEligible"] = board->CanZombieTypeEnterSurvivalPool(
		ZombieType::ZOMBIE_SNOW_BURROW, board->mSurvivalRound);
	out["survivalPoolAdaptiveHelmetEligible"] = board->CanZombieTypeEnterSurvivalPool(
		ZombieType::ZOMBIE_ADAPTIVE_HELMET, board->mSurvivalRound);
	out["survivalPoolThermalSniperEligible"] = board->CanZombieTypeEnterSurvivalPool(
		ZombieType::ZOMBIE_THERMAL_SNIPER, board->mSurvivalRound);
	out["survivalPoolAuroraPriestEligible"] = board->CanZombieTypeEnterSurvivalPool(
		ZombieType::ZOMBIE_AURORA_PRIEST, board->mSurvivalRound);
	out["survivalPoolPolarClockmakerEligible"] = board->CanZombieTypeEnterSurvivalPool(
		ZombieType::ZOMBIE_POLAR_CLOCKMAKER, board->mSurvivalRound);

	int charredZombieCount = 0;
	int zamboniCharredCount = 0;
	int catapultCharredCount = 0;
	int gargantuarCharredCount = 0;
	int impCharredCount = 0;
	int jalapenoFireCount = 0;
	std::vector<Vector> jalapenoFirePositions;
	int mistFuelVisualCount = 0;
	for (const auto& object : GameObjectManager::GetInstance().GetAllGameObjects()) {
		if (object && object->IsActive() && dynamic_cast<ZombieCharred*>(object.get())) {
			++charredZombieCount;
		}
		if (object && object->IsActive() && dynamic_cast<ZamboniCharred*>(object.get())) {
			++zamboniCharredCount;
		}
		if (object && object->IsActive() && dynamic_cast<CatapultCharred*>(object.get())) {
			++catapultCharredCount;
		}
		if (object && object->IsActive() && dynamic_cast<GargantuarCharred*>(object.get())) {
			++gargantuarCharredCount;
		}
		if (object && object->IsActive() && dynamic_cast<ImpCharred*>(object.get())) {
			++impCharredCount;
		}
		if (object && object->IsActive() && object->GetTag() == "JalapenoFire") {
			++jalapenoFireCount;
			if (auto* fire = dynamic_cast<AnimatedObject*>(object.get())) {
				jalapenoFirePositions.push_back(fire->GetVisualPosition());
			}
		}
		if (object && object->IsActive() && object->GetName() == "MistFuel") {
			++mistFuelVisualCount;
		}
	}
	out["charredZombieCount"] = charredZombieCount;
	out["zamboniCharredCount"] = zamboniCharredCount;
	out["catapultCharredCount"] = catapultCharredCount;
	out["gargantuarCharredCount"] = gargantuarCharredCount;
	out["impCharredCount"] = impCharredCount;
	out["jalapenoFireCount"] = jalapenoFireCount;
	std::sort(jalapenoFirePositions.begin(), jalapenoFirePositions.end(),
		[](const Vector& lhs, const Vector& rhs) { return lhs.x < rhs.x; });
	out["jalapenoFirePath"] = nlohmann::json::array();
	for (const Vector& position : jalapenoFirePositions) {
		out["jalapenoFirePath"].push_back({
			{ "xInt", static_cast<int>(std::lround(position.x)) },
			{ "yInt", static_cast<int>(std::lround(position.y)) },
		});
	}
	out["mistFuelVisualCount"] = mistFuelVisualCount;
	auto* particles = GetParticleSystem();
	out["zamboniExplosionParticleCount"] = particles
		? particles->GetEffectActiveParticleCount("ZamboniExplosion") : 0;
	out["zamboniSmokeParticleCount"] = particles
		? particles->GetEffectActiveParticleCount("ZamboniSmoke") : 0;
	out["zamboniTireParticleCount"] = particles
		? particles->GetEffectActiveParticleCount("ZamboniTire") : 0;
	out["catapultExplosionParticleCount"] = particles
		? particles->GetEffectActiveParticleCount("CatapultExplosion") : 0;
	out["eliteCatapultExplosionParticleCount"] = particles
		? particles->GetEffectActiveParticleCount("EliteCatapultExplosion") : 0;
	out["cooldownZombieSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_COOLDOWNZOMBIE);
	out["snowPeaSparklesSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_SNOW_PEA_SPARKLES);
	out["caltropTirePopSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BALLOON_POP);
	out["basketballSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BASKETBALL);
	out["gargantuarThumpSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_GARGANTUAR_THUMP);
	out["gargantuarGroanSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_LOWGROAN)
		+ AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_LOWGROAN2);
	out["gargantuarSwingSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_SWING);
	out["impVoiceSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_IMP)
		+ AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_IMP2);
	out["gargantuarDeathSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_GARGANTUDEATH);
	out["impHeadParticleCount"] = particles
		? particles->GetEffectActiveParticleCount("ImpZombieHeadOff") : 0;
	out["impArmParticleCount"] = particles
		? particles->GetEffectActiveParticleCount("ImpZombieArmOff") : 0;
	out["bobsledHeadParticleCount"] = particles
		? particles->GetEffectActiveParticleCount("ZombieBobsledHeadOff") : 0;
	out["bobsledArmParticleCount"] = particles
		? particles->GetEffectActiveParticleCount("ZombieBobsledArmOff") : 0;
	out["bobsledPlantImpactParticleCount"] = particles
		? particles->GetEffectActiveParticleCount("ZombieBobsledPlantImpact") : 0;
	out["puffSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_PUFF);
	out["firePeaSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_FIREPEA);
	out["igniteSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_IGNITE);
	out["kernelImpactSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_KERNELPULT)
		+ AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_KERNELPULT2);
	out["butterImpactSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_BUTTER);
	out["melonImpactSoundRequestCount"] =
		AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_MELONIMPACT)
		+ AudioSystem::GetSoundPlayRequestCount(ResourceKeys::Sounds::SOUND_MELONIMPACT2);
	out["iceTrails"] = nlohmann::json::array();
	out["goldenIceTrails"] = nlohmann::json::array();
	for (int row = 0; row < board->mRows; ++row) {
		int startCol = -1;
		int goldenStartCol = -1;
		for (int col = 0; col < board->mColumns; ++col) {
			if (board->IsIceAt(row, col)) {
				startCol = col;
			}
			if (board->IsGoldenIceAtWorld(row, board->GetCellCenterPosition(row, col).x)) {
				goldenStartCol = col;
			}
			if (startCol >= 0 && goldenStartCol >= 0) {
				break;
			}
		}
		out["iceTrails"].push_back({
			{ "row", row },
			{ "active", board->GetIceTrailTimeRemaining(row) > 0.0f },
			{ "minXInt", static_cast<int>(std::lround(board->GetIceTrailMinX(row))) },
			{ "rightXInt", static_cast<int>(std::lround(board->GetIceTrailRightX())) },
			{ "remainingMs", static_cast<int>(std::lround(
				board->GetIceTrailTimeRemaining(row) * 1000.0f)) },
			{ "startCol", startCol },
			{ "leftTopYInt", static_cast<int>(std::lround(
				board->GetRowCenterYAtX(row, board->GetIceTrailMinX(row))
				- board->GetCellHeight() * 0.5f + 20.0f)) },
			{ "slopeEndTopYInt", static_cast<int>(std::lround(
				board->GetRowCenterYAtX(row, board->GetRoofSlopeEndX())
				- board->GetCellHeight() * 0.5f + 20.0f)) },
		});
		out["goldenIceTrails"].push_back({
			{ "row", row },
			{ "active", board->GetGoldenIceTrailTimeRemaining(row) > 0.0f },
			{ "minXInt", static_cast<int>(std::lround(board->GetGoldenIceTrailMinX(row))) },
			{ "rightXInt", static_cast<int>(std::lround(board->GetIceTrailRightX())) },
			{ "remainingMs", static_cast<int>(std::lround(
				board->GetGoldenIceTrailTimeRemaining(row) * 1000.0f)) },
			{ "startCol", goldenStartCol },
		});
	}

	// 半透明植物预览来自落点幽灵；鼠标跟随预览保持不透明，分开导出便于验证卡片状态传递。
	int cellPlantPreviewCount = 0;
	int plantPreviewCount = 0;
	out["cellPlantPreview"] = nullptr;
	out["plantPreview"] = nullptr;
	// 只读实际绘制视图。逻辑容器保持创建顺序，不能用它验证同格换号或临时抬层。
	out["plantDrawOrder"] = nlohmann::json::array();
	for (const auto* object : GameObjectManager::GetInstance().GetCurrentDrawObjects()) {
		const auto* plant = dynamic_cast<const Plant*>(object);
		if (plant && plant->IsActive() && !plant->IsPreview())
			out["plantDrawOrder"].push_back(plant->mPlantID);
	}
	const auto* cardManager = gs->GetCardSlotManager();
	for (const auto& object : GameObjectManager::GetInstance().GetAllGameObjects()) {
		auto* preview = object ? dynamic_cast<Plant*>(object.get()) : nullptr;
		if (!preview || !preview->IsActive() || !preview->IsPreview()) continue;
		++plantPreviewCount;
		const Vector pos = preview->GetPosition();
		nlohmann::json previewState = {
			{ "type", PlantTypeName(preview->mPlantType) },
			{ "imitated", preview->IsImitated() },
			{ "renderOrder", preview->GetRenderOrder() },
			{ "xInt", static_cast<int>(std::lround(pos.x)) },
			{ "yInt", static_cast<int>(std::lround(pos.y)) },
		};
		if (auto* blover = dynamic_cast<Blover*>(preview)) {
			previewState["blowDirection"] =
				WindDirectionName(blover->GetBlowDirection());
			const auto animator = blover->GetAnimatorInternal();
			previewState["flipX"] = animator && animator->GetFlipX();
		}
		// 落点使用整株合成透明度，根动画 Alpha 和手持预览相同。
		if (cardManager && preview == cardManager->GetCellPlantPreview()) {
			if (const Cell* cell = cardManager->GetPlacementPreviewCell()) {
				if (const Plant* top = board->GetTopPlantAt(cell->mRow, cell->mColumn))
					previewState["aboveTopPlant"] = top->IsDrawnBefore(*preview);
			}
			++cellPlantPreviewCount;
			out["cellPlantPreview"] = std::move(previewState);
		}
		else {
			if (cardManager) {
				previewState["renderProbeReady"] =
					cardManager->IsPreviewRenderProbeReady();
				previewState["renderMouseOffsetXInt"] =
					cardManager->GetPreviewRenderMouseOffsetX();
				previewState["renderMouseOffsetYInt"] =
					cardManager->GetPreviewRenderMouseOffsetY();
			}
			out["plantPreview"] = std::move(previewState);
		}
	}
	out["cellPlantPreviewCount"] = cellPlantPreviewCount;
	out["plantPreviewCount"] = plantPreviewCount;

	out["ladders"] = nlohmann::json::array();
	for (int row = 0; row < board->mRows; ++row) {
		for (int column = 0; column < board->mColumns; ++column) {
			Ladder* ladder = board->GetLadderAt(row, column);
			if (!ladder) continue;
			const Vector center = ladder->GetVisualCenter();
			const Vector gridMoveOffset = ladder->GetGridMoveVisualOffset();
			Plant* host = board->GetTopPlantAt(row, column);
			const Vector hostGridMoveOffset = host
				? host->GetGridMoveVisualOffset() : Vector::zero();
			out["ladders"].push_back({
				{ "row", row },
				{ "col", column },
				{ "style", ladder->GetStyleName() },
				{ "textureKey", ladder->GetTextureKey() },
				{ "visualCenterXInt", static_cast<int>(std::lround(center.x)) },
				{ "visualCenterYInt", static_cast<int>(std::lround(center.y)) },
				{ "attachedToPlant", host != nullptr },
				{ "gridMoveVisualOffsetXOn1000", static_cast<int>(std::lround(
					gridMoveOffset.x * 1000.0f)) },
				{ "gridMoveVisualOffsetYOn1000", static_cast<int>(std::lround(
					gridMoveOffset.y * 1000.0f)) },
				{ "attachedPlantOffsetErrorXOn1000", static_cast<int>(std::lround(
					(gridMoveOffset.x - hostGridMoveOffset.x) * 1000.0f)) },
				{ "attachedPlantOffsetErrorYOn1000", static_cast<int>(std::lround(
					(gridMoveOffset.y - hostGridMoveOffset.y) * 1000.0f)) },
			});
		}
	}
	out["ladderCount"] = static_cast<int>(out["ladders"].size());
	out["iceWall"] = nullptr;
	if (IceWall* wall = board->GetIceWall()) {
		out["iceWall"] = {
			{ "row", wall->GetRow() },
			{ "centerXInt", static_cast<int>(std::lround(wall->GetCenterX())) },
			{ "health", wall->GetHealth() },
			{ "maxHealth", wall->GetMaxHealth() },
			{ "constructionComplete", wall->IsConstructionComplete() },
			{ "builderZombieID", wall->GetBuilderZombieID() },
			{ "thawDamageRemainderOn1000", static_cast<int>(std::lround(
				wall->GetThawDamageRemainder() * 1000.0f)) },
			{ "aimXInt", static_cast<int>(std::lround(
				wall->GetProjectileAimPosition().x)) },
			{ "aimYInt", static_cast<int>(std::lround(
				wall->GetProjectileAimPosition().y)) },
		};
	}

	if (opName=="dump_state") {
		out["zombieBirthMovement"]=nlohmann::json::object();
		for (auto type : GameDataManager::GetInstance().GetAllZombieTypes()) {
			const auto motion=GameDataManager::GetInstance().GetZombieBirthMoveSpeeds(type);
			out["zombieBirthMovement"][ZombieTypeName(type)]={
				{"valid",motion.valid},{"phaseDependent",motion.phaseDependent},
				{"minimum",motion.speed[0]},{"mean",motion.speed[1]},{"maximum",motion.speed[2]},
				{"lowerQuartile",motion.lowerQuartile},{"upperQuartile",motion.upperQuartile}};
		}
	}
	out["zombies"] = nlohmann::json::array();
	out["zombiesByType"] = nlohmann::json::object();
	out["bobsledTeam"] = nlohmann::json::array();
	out["jack"] = nullptr;
	out["eliteJack"] = nullptr;
	int jackZombieCount = 0;
	int eliteJackZombieCount = 0;
	int poolRowZombieCount = 0;
	int earlyWavePoolZombieCount = 0;
	int zamboniCount = 0;
	int zamboniRowMask = 0;
	int gildedZamboniCount = 0;
	int diggerZombieCount = 0;
	int eliteDiggerZombieCount = 0;
	int snowBurrowZombieCount = 0;
	int normalZombieCount = 0;
	int adaptiveHelmetZombieCount = 0;
	int thermalSniperZombieCount = 0;
	int auroraPriestZombieCount = 0;
	int polarClockmakerZombieCount = 0;
	int adaptedHelmetZombieCount = 0;
	int elitePogoZombieCount = 0;
	int eliteLadderZombieCount = 0;
	int eliteCatapultZombieCount = 0;
	int gargantuarZombieCount = 0;
	int redEyeGargantuarZombieCount = 0;
	int impZombieCount = 0;
	int roofMarshalZombieCount = 0;
	int healerZombieCount = 0;
	int bobsledTeamZombieCount = 0;
	int bobsledRidingCount = 0;
	int bobsledLandingCount = 0;
	int bobsledWalkingCount = 0;
	int bobsledRowMask = 0;
	float bobsledMinX = std::numeric_limits<float>::max();
	float bobsledMaxX = std::numeric_limits<float>::lowest();
	int healerWave3Count = 0;
	int roofMarshalAssaultBoostedZombieCount = 0;
	int roofMarshalAssaultBoostedRowMask = 0;
	int roofMarshalAssaultFlagAnimatorCount = 0;
	int roofMarshalAssaultFlagVisibleCount = 0;
	int roofMarshalAssaultMoveMultiplierPctMax = 100;
	int roofMarshalAssaultBiteMultiplierPctMax = 100;
	int zombieBodyHealthTotal = 0;
	int zombieShieldHealthTotal = 0;
	int slowedZombieCount = 0;
	int toxicZombieCount = 0;
	int fireResistantZombieCount = 0;
	const GargantuarZombie* releasedGargantuar = nullptr;
	const ImpZombie* thrownImp = nullptr;
	for (int id : board->mEntityRegistry.GetAllZombieIDs()) {
		Zombie* z = board->mEntityRegistry.GetZombie(id);
		// Die() 会立即把对象标为 inactive，EntityRegistry 的 weak 引用到下一次清理才过期；
		// 状态快照只导出画面上仍存在的实体，才能验证冰车等“本帧直接消失”的死亡契约。
		if (!z || !z->IsActive()) continue;
		if (board->IsPoolRow(z->mRow)) {
			++poolRowZombieCount;
			if (z->mSpawnWave >= 1 && z->mSpawnWave <= 4) {
				++earlyWavePoolZombieCount;
			}
		}
		if (z->mZombieType == ZombieType::ZOMBIE_ZAMBONI) {
			++zamboniCount;
			if (z->mRow >= 0 && z->mRow < board->mRows) {
				zamboniRowMask |= 1 << z->mRow;
			}
		}
		if (z->mZombieType == ZombieType::ZOMBIE_GILDED_ZAMBONI) {
			++gildedZamboniCount;
		}
		if (z->mZombieType == ZombieType::ZOMBIE_DIGGER) {
			++diggerZombieCount;
		}
		if (z->mZombieType == ZombieType::ZOMBIE_ELITE_DIGGER) {
			++eliteDiggerZombieCount;
		}
		if (z->mZombieType == ZombieType::ZOMBIE_SNOW_BURROW) {
			++snowBurrowZombieCount;
		}
		if (z->mZombieType == ZombieType::ZOMBIE_NORMAL) ++normalZombieCount;
		if (z->mZombieType == ZombieType::ZOMBIE_ADAPTIVE_HELMET) {
			++adaptiveHelmetZombieCount;
		}
		if (z->mZombieType == ZombieType::ZOMBIE_THERMAL_SNIPER) {
			++thermalSniperZombieCount;
		}
		if (z->mZombieType == ZombieType::ZOMBIE_AURORA_PRIEST) ++auroraPriestZombieCount;
		if (z->mZombieType == ZombieType::ZOMBIE_POLAR_CLOCKMAKER) ++polarClockmakerZombieCount;
		if (z->mZombieType == ZombieType::ZOMBIE_ELITE_CATAPULT) {
			++eliteCatapultZombieCount;
		}
		if (z->mZombieType == ZombieType::ZOMBIE_GARGANTUAR) ++gargantuarZombieCount;
		if (z->mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR) {
			++redEyeGargantuarZombieCount;
		}
		if (z->mZombieType == ZombieType::ZOMBIE_IMP) ++impZombieCount;
		if (z->mZombieType == ZombieType::ZOMBIE_ROOF_MARSHAL) ++roofMarshalZombieCount;
		if (z->IsRoofMarshalAssaultActive()) {
			++roofMarshalAssaultBoostedZombieCount;
			if (z->mRow >= 0 && z->mRow < board->mRows) {
				roofMarshalAssaultBoostedRowMask |= 1 << z->mRow;
			}
			roofMarshalAssaultMoveMultiplierPctMax = std::max(
				roofMarshalAssaultMoveMultiplierPctMax, static_cast<int>(std::lround(
					z->GetRoofMarshalAssaultMoveMultiplier() * 100.0f)));
			roofMarshalAssaultBiteMultiplierPctMax = std::max(
				roofMarshalAssaultBiteMultiplierPctMax, static_cast<int>(std::lround(
					z->GetRoofMarshalAssaultBiteMultiplier() * 100.0f)));
		}
		if (z->HasRoofMarshalAssaultFlagAnimator()) {
			++roofMarshalAssaultFlagAnimatorCount;
		}
		if (z->IsRoofMarshalAssaultFlagVisible()) {
			++roofMarshalAssaultFlagVisibleCount;
		}
		zombieBodyHealthTotal += z->mBodyHealth;
		zombieShieldHealthTotal += z->mShieldHealth;
		if (z->GetCooldownTimer() > 0.0f) ++slowedZombieCount;
		if (z->GetToxinLayerCount() > 0) ++toxicZombieCount;
		if (z->IsFireResistant()) ++fireResistantZombieCount;
		const Vector pos = z->GetPosition();
		const float terrainY = board->GetZombieSpawnY(z->mRow, pos.x);
		const auto anim = z->GetAnimatorInternal();
		// 陪练只接受最近真实绘制的非透明屏内像素；原始屏外坐标不能变成免费观察。
		nlohmann::json publicCobAim = nullptr;
		if (anim && anim->GetAlpha() >= 0.5f && !z->IsDying() && !z->IsMindControlled()
			&& z->mBodyHealth > 0 && z->CanBeAffectedByCobCannonExplosion()
			&& !board->IsZombieObscuredByFog(z)) {
			const auto& probe = anim->GetLastRenderProbe();
			if (probe.hasPublicOpaqueWitness && CobSparringVisibility::IsFresh(
				probe.drawUnscaledTime, DeltaTime::GetUnscaledTotalTime())) {
				publicCobAim = {{"x", std::clamp(static_cast<int>(std::floor(probe.publicWitnessX)),
					0, SCENE_WIDTH - 1)}, {"row", z->mRow}};
			}
		}
		const auto* zombieShadow = z->GetShadow();
		float colliderCenterX = pos.x;
		if (const ColliderComponent* collider = z->GetColliderComponent()) {
			const SDL_FRect bounds = collider->GetBoundingBox();
			colliderCenterX = bounds.x + bounds.w * 0.5f;
		}
		const float horizontalMoveSpeed = z->GetCurrentHorizontalMoveSpeed();
		const float targetLeadDistance = std::fabs(
			z->GetTargetLeadX(1.2f) - colliderCenterX);
		const bool bodyTrackGlowing = anim && anim->GetGlowEffectEnabled();
		// bit0=本体/头盔/飞行额外生命，bit1=二类护盾；逻辑与实际渲染各导出一份。
		const int hitFlashMask = (z->IsBodyHitFlashing() ? 1 : 0)
			| (z->IsShieldHitFlashing() ? 2 : 0);
		const int renderedHitGlowMask = (bodyTrackGlowing ? 1 : 0)
			| (z->IsShieldTrackGlowing() ? 2 : 0);
		nlohmann::json zombieState = {
			{ "id", id },
			{ "type", ZombieTypeName(z->mZombieType) },
			{ "row", z->mRow },
			{ "spawnWave", z->mSpawnWave },
			{ "renderOrder", z->GetRenderOrder() },
			{ "renderLayer", static_cast<int>(z->GetLayer()) },
			{ "x", pos.x }, { "y", pos.y },
			{ "xInt", static_cast<int>(std::lround(pos.x)) },
			{ "yInt", static_cast<int>(std::lround(pos.y)) },
			{ "gridColumnOn1000", static_cast<int>(std::lround(
				(pos.x - CELL_INITALIZE_POS_X) / CELL_COLLIDER_SIZE_X * 1000.0f)) },
			{ "terrainYOffsetOn1000", static_cast<int>(std::lround(
				(pos.y - terrainY) * 1000.0f)) },
			{ "bodyHealth", z->mBodyHealth }, { "bodyMaxHealth", z->mBodyMaxHealth },
			{ "canBeCharred", z->CanBeCharred() },
			{ "canBeCharmed", z->CanBeCharmed() },
			{ "canBeKilledByMower", z->CanBeKilledByMower() },
			{ "resistsTangleKelpDrowning", z->ResistsTangleKelpDrowning() },
			{ "countableExecutionHealth", z->GetCountableExecutionHealth() },
			{ "countableMaxHealth", z->GetCountableMaxHealth() },
			{ "stationFogMovePct",static_cast<int>(std::lround(board->GetStationFogMoveMultiplier(z)*100)) },
			{ "hijackerDoomed", board->IsZombieThreatenedByNightRoofHijacker(z) },
			{ "groundHazardEligible", z->CanBeAffectedByGroundHazards() },
			{ "canBeParalyzed", z->CanBeParalyzed() },
			{ "roofRunoffGuideEligible", z->CanGuideRoofRunoff() },
			{ "roofRunoffDriftMultiplierOn1000", static_cast<int>(std::lround(
				z->GetRoofRunoffDriftMultiplier() * 1000.0f)) },
			{ "roofRunoffDriftVelocity", static_cast<int>(std::lround(
				board->GetRoofRunoffZombieDriftVelocity(z->mRow, pos.x)
				* z->GetRoofRunoffDriftMultiplier())) },
			{ "attackDamage", z->mAttackDamage },
			{ "currentBiteDamage", z->GetCurrentBiteDamage() },
			{ "roofMarshalAssaultTimerMs", static_cast<int>(std::lround(
				z->GetRoofMarshalAssaultTimer() * 1000.0f)) },
			{ "roofMarshalAssaultMoveMultiplierPct", static_cast<int>(std::lround(
				z->GetRoofMarshalAssaultMoveMultiplier() * 100.0f)) },
			{ "roofMarshalAssaultBiteMultiplierPct", static_cast<int>(std::lround(
				z->GetRoofMarshalAssaultBiteMultiplier() * 100.0f)) },
			{ "roofMarshalAssaultFlagAnimator", z->HasRoofMarshalAssaultFlagAnimator() },
			{ "roofMarshalAssaultFlagVisible", z->IsRoofMarshalAssaultFlagVisible() },
			{ "helmType", ZombieHelmTypeName(z->mHelmType) },
			{ "helmHealth", z->mHelmHealth }, { "shieldHealth", z->mShieldHealth },
			{ "publicCobAim", publicCobAim },
			{ "cobBlastTargetable", z->CanBeAffectedByCobCannonExplosion() && !z->IsMindControlled() && !z->IsDying() },
			{ "helmMaxHealth", z->mHelmMaxHealth }, { "shieldMaxHealth", z->mShieldMaxHealth },
			{ "fireResistant", z->IsFireResistant() },
			{ "mindControlled", z->IsMindControlled() },
			{ "mineTargetCell", z->mMineTargetCell },
			{ "mineTargetReturning", z->mMineTargetReturning },
			{ "mineTargetOffsetXOn1000", z->mMineTargetCell < 0 ? 0 : static_cast<int>(std::lround(
				(board->GetCellCenterPosition(z->mMineTargetCell / board->mColumns,
					z->mMineTargetCell % board->mColumns).x - pos.x) * 1000.0f)) },
			{ "mineTargetOffsetYOn1000", z->mMineTargetCell < 0 ? 0 : static_cast<int>(std::lround(
				(board->GetZombieSpawnY(z->mMineTargetCell / board->mColumns, pos.x) - pos.y) * 1000.0f)) },
			{ "mineRowOffsetOn1000", static_cast<int>(std::lround((z->GetPosition().y
				- board->GetZombieSpawnY(z->mRow, z->GetPosition().x)) * 1000.0f)) },
			{ "mistFuelReward", static_cast<int>(std::lround(z->GetMistFuelReward())) },
			{ "fogObscured", board->IsZombieObscuredByFog(z) },
			{ "inPool", z->IsInPool() },
			{ "groundShadowVisible", z->GetShadow() && z->GetShadow()->IsVisible() && z->GetShadow()->IsEnabled() },
			{ "groundShadowDrawn", z->GetShadow() && z->GetShadow()->IsLastDrawReady() },
			{ "isEating", z->IsEating() },
			{ "isDying", z->IsDying() },
			{ "eatPlantID", z->GetEatingPlantID() },
			{ "garlicRedirecting", z->IsGarlicRedirecting() },
			{ "garlicRedirectElapsedMs", static_cast<int>(std::lround(
				z->GetGarlicRedirectElapsed() * 1000.0f)) },
			{ "garlicRowChanged", z->HasGarlicChangedRow() },
			{ "garlicYuckFaceVisible", z->IsGarlicYuckFaceVisible() },
			{ "ladderClimbPhase", LadderClimbPhaseName(z->GetLadderClimbPhase()) },
			{ "ladderAltitudeOn1000", static_cast<int>(std::lround(
				z->GetLadderAltitude() * 1000.0f)) },
			{ "useLadderColumn", z->GetUseLadderColumn() },
			{ "hasHead", z->HasHead() }, { "hasArm", z->HasArm() },
			{ "flying", z->IsFlying() },
			{ "slowCooldown", z->GetCooldownTimer() },
			// slowed 供 assert_state（bool 可 equals）；slowCooldown 浮点仅供肉眼核对勿断言
			{ "slowed", z->GetCooldownTimer() > 0.0f },
			// frozen 供 assert_state（bool 可 equals）；frozenTimer 浮点仅供肉眼核对勿断言
			{ "frozen", z->IsFrozen() },
			{ "frozenTimer", z->GetFrozenTimer() },
			{ "buttered", z->IsButtered() },
			{ "butterTimerMs", static_cast<int>(std::lround(
				z->GetButterTimer() * 1000.0f)) },
			{ "paralyzed", z->IsParalyzed() },
			{ "paralysisTimerMs", static_cast<int>(std::lround(
				z->GetParalysisTimeRemaining() * 1000.0f)) },
			{ "controlImmunityMask", static_cast<std::uint32_t>(
				z->GetActiveControlImmunityMask()) },
			{ "slowImmunityTimerMs", static_cast<int>(std::lround(
				z->GetControlImmunityTimeRemaining(
					ZombieControlEffect::SLOW) * 1000.0f)) },
			{ "frozenImmunityTimerMs", static_cast<int>(std::lround(
				z->GetControlImmunityTimeRemaining(
					ZombieControlEffect::FROZEN) * 1000.0f)) },
			{ "butterImmunityTimerMs", static_cast<int>(std::lround(
				z->GetControlImmunityTimeRemaining(
					ZombieControlEffect::BUTTER) * 1000.0f)) },
			{ "paralysisImmunityTimerMs", static_cast<int>(std::lround(
				z->GetControlImmunityTimeRemaining(
					ZombieControlEffect::PARALYSIS) * 1000.0f)) },
			{ "nightRoofChargeGuideType", z->IsNightRoofChargeGuideType() },
			{ "nightRoofChargeGuideEligible", z->CanGuideNightRoofCharge() },
			{ "butterSplatTrack", z->GetButterSplatTrackName() },
			{ "butterSplatAfterAllTracks", z->ShouldDrawButterSplatAfterAllTracks() },
			{ "butterSplatFollowerConfigured", z->IsButterSplatFollowerConfigured() },
			{ "butterSplatFollowerVisible", z->IsButterSplatFollowerVisible() },
			{ "butterSplatFollowerInheritsOverlay",
				z->DoesButterSplatFollowerInheritOverlayEffect() },
			{ "butterSplatFollowerGlowing", z->IsButterSplatFollowerGlowing() },
			{ "toxic", z->GetToxinLayerCount() > 0 },
			{ "toxinStacks", z->GetToxinLayerCount() },
			{ "toxinMaxRemainingMs", static_cast<int>(std::lround(
				z->GetToxinMaxRemaining() * 1000.0f)) },
			{ "toxinDamageRemainderOn1000", static_cast<int>(std::lround(
				z->GetToxinDamageRemainder() * 1000.0f)) },
			{ "track", z->GetCurrentTrackName() },
			{ "simulationMoveSpeedOn1000", static_cast<int>(std::lround(z->GetMineSimulationMoveSpeed()*1000)) },
			{ "animFrame", anim ? anim->GetCurrentFrame() : -1 },
			{ "flipX", anim && anim->GetFlipX() },
			{ "animPlaying", anim && anim->IsPlaying() },
			{ "animPlayState", PlayStateName(z->GetPlayingState()) },
			{ "animExtraSpeedPct", anim
				? static_cast<int>(std::lround(anim->GetExtraSpeedMultiplier() * 100.0f)) : 0 },
			{ "effectiveAnimSpeed", anim ? anim->EffectiveSpeed() : 0.0f },
			{ "animationScalePct", static_cast<int>(std::lround(
				z->GetAnimationScale() * 100.0f)) },
			{ "shadowScaleXPct", zombieShadow ? static_cast<int>(std::lround(
				zombieShadow->GetScale().x * 100.0f)) : 0 },
			{ "shadowScaleYPct", zombieShadow ? static_cast<int>(std::lround(
				zombieShadow->GetScale().y * 100.0f)) : 0 },
			{ "horizontalMoveSpeedOn1000", static_cast<int>(std::lround(
				horizontalMoveSpeed * 1000.0f)) },
			{ "targetLeadDistance1200On1000", static_cast<int>(std::lround(
				targetLeadDistance * 1000.0f)) },
			{ "goldenIceSpeedActive", z->IsGoldenIceSpeedActive() },
			{ "goldenIceEffectStacks", z->GetGoldenIceEffectStacks() },
			{ "freeHitsRemaining", z->mFreeHitsRemaining },
			{ "fogBreakoutTriggered", z->HasTriggeredFogBreakout() },
			{ "armorBreakRushSpent", z->HasSpentArmorBreakRush() },
			{ "armorBreakRushTimerMs", static_cast<int>(std::lround(
				z->GetArmorBreakRushTimeRemaining() * 1000.0f)) },
			{ "bodyHitFlashing", z->IsBodyHitFlashing() },
			{ "shieldHitFlashing", z->IsShieldHitFlashing() },
			{ "bodyTrackGlowing", bodyTrackGlowing },
			{ "shieldTrackGlowing", z->IsShieldTrackGlowing() },
			{ "hitFlashMask", hitFlashMask },
			{ "renderedHitGlowMask", renderedHitGlowMask },
			{ "tangleKelpTarget", z->IsTangleKelpTarget() },
			{ "hasMagneticItem", z->HasMagneticItem() },
			{ "tangleKelpPlantID", z->GetTangleKelpPlantID() },
			{ "draggedUnderByTangleKelp", z->IsDraggedUnderByTangleKelp() },
			{ "tangleKelpSinkOffsetOn1000", static_cast<int>(std::lround(
				z->GetTangleKelpSinkOffset() * 1000.0f)) },
			{ "tangleKelpGrabFrameOn1000", static_cast<int>(std::lround(
				z->GetTangleKelpGrabFrame() * 1000.0f)) },
			{ "magneticItemAvailable", z->CanBeTargetedByMagnetShroom() },
			{ "colliderEnabled", z->GetColliderComponent()
				&& z->GetColliderComponent()->mEnabled },
			// 时间回溯不仅要恢复 hasHead，还必须撤销 HeadDrop 留在 Animator 上的隐藏覆盖。
			{ "headVisible", anim && anim->GetTrackVisible("anim_head1") },
			// 铁门僵尸常规手臂（藏门后/啃食露出）当前可见性——手臂显隐类 bug 的断言抓手；
			// 无此轨道的僵尸 GetTrackVisible 安全返回 false。
			{ "armVisible", anim && anim->GetTrackVisible("Zombie_outerarm_hand") },
			// 铁门僵尸「持门手臂」（Zombie_*_screendoor*）可见性：死亡/断臂时本应随门消失。
			{ "doorArmVisible", anim && (anim->GetTrackVisible("Zombie_outerarm_screendoor")
				|| anim->GetTrackVisible("Zombie_innerarm_screendoor")
				|| anim->GetTrackVisible("Zombie_innerarm_screendoor_hand")) },
			{ "doorVisible", anim && anim->GetTrackVisible("anim_screendoor") },
			{ "coneVisible", anim && anim->GetTrackVisible("anim_cone") },
			{ "bucketVisible", anim && anim->GetTrackVisible("anim_bucket") },
			{ "footballHelmetVisible", anim && anim->GetTrackVisible("zombie_football_helmet") },
		};
		// 读取品种的正式持久状态，核对回溯后的破损阶段，避免只验血量漏掉出生贴图。
		nlohmann::json equipmentState = nlohmann::json::object();
		z->SaveExtraData(equipmentState);
		zombieState["helmStage"] = equipmentState.value("helmStage", -1);
		zombieState["shieldStage"] = equipmentState.value("shieldStage", -1);
		if (auto* thermal = dynamic_cast<ThermalSniperZombie*>(z)) {
			zombieState["thermalSniperPhase"] = static_cast<int>(thermal->GetSniperPhase());
			zombieState["thermalReloadRemainingMs"] = static_cast<int>(std::lround(
				thermal->GetReloadRemaining() * 1000.0f));
			zombieState["thermalAimRemainingMs"] = static_cast<int>(std::lround(
				thermal->GetAimRemaining() * 1000.0f));
			zombieState["thermalLockedPlantID"] = thermal->GetLockedPlantID();
		}
		if (auto* priest = dynamic_cast<AuroraPriestZombie*>(z)) {
			zombieState["auroraRitualReleaseCount"] = priest->GetRitualReleaseCount();
			zombieState["auroraRitualPhase"] = static_cast<int>(priest->GetRitualPhase());
			zombieState["auroraRitualRemainingMs"] = static_cast<int>(std::lround(
				priest->GetRitualRemaining() * 1000.0f));
			zombieState["auroraOverloaded"] = priest->IsOverloaded();
			zombieState["auroraFollowersConfigured"] = priest->HasFinaleFollowersConfigured();
			zombieState["auroraDeviceTextureLoaded"] = ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_AURORA_DEVICE, false) != nullptr;
		}
		if (auto* clock = dynamic_cast<PolarClockmakerZombie*>(z)) {
			zombieState["clockPhase"] = static_cast<int>(clock->GetClockPhase());
			zombieState["clockRemainingMs"] = static_cast<int>(std::lround(
				clock->GetClockRemaining() * 1000.0f));
			zombieState["clockFollowersConfigured"] = clock->HasFinaleFollowersConfigured();
			zombieState["clockDiskTextureLoaded"] = ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_ZOMBIE_POLAR_CLOCK_DISK, false) != nullptr;
			zombieState["clockFaceTextureLoaded"] = ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_TEMPORALCLOCKFACE, false) != nullptr;
			zombieState["clockHourHandTextureLoaded"] = ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_TEMPORALCLOCKHOURHAND, false) != nullptr;
			zombieState["clockMinuteHandTextureLoaded"] = ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_TEMPORALCLOCKMINUTEHAND, false) != nullptr;
		}
		if(z->mZombieType==ZombieType::ZOMBIE_DANCER || z->mZombieType==ZombieType::ZOMBIE_BACKUP_DANCER) {
			const auto dance=z->mZombieType==ZombieType::ZOMBIE_DANCER
				? static_cast<const DancerZombie*>(z)->GetDanceForecast() : static_cast<const BackupDancerZombie*>(z)->GetDanceForecast();
			zombieState["dancePhase"]=static_cast<int>(dance.phase);
			zombieState["danceRemainingMs"]=static_cast<int>(std::lround(dance.remaining*1000));
			zombieState["danceFollowers"]=dance.followers;
		}
		if (auto* elite = dynamic_cast<EliteDancerZombie*>(z)) {
			zombieState["eliteBackupCount"] = elite->GetActiveBackupCount();
			zombieState["eliteSummonRemainingMs"] = static_cast<int>(std::lround(
				elite->GetSummonTimer() * 1000.0f));
			zombieState["eliteTyphoonSpeedPct"] = static_cast<int>(std::lround(
				elite->GetTyphoonAbilitySpeedMultiplier() * 100.0f));
		}
		if (auto* insulator = dynamic_cast<InsulatorZombie*>(z)) {
			zombieState["insulatorWet"] = insulator->IsWet();
			zombieState["insulatorWetTimerMs"] = static_cast<int>(std::lround(
				insulator->GetWetTimeRemaining() * 1000.0f));
			zombieState["insulatorOverloaded"] = insulator->IsOverloaded();
			zombieState["insulatorOverloadTimerMs"] = static_cast<int>(std::lround(
				insulator->GetOverloadTimeRemaining() * 1000.0f));
			zombieState["insulatorArmorStage"] = static_cast<int>(
				insulator->GetArmorStage());
			zombieState["insulatorArmorFollower"] = insulator->HasArmorFollower();
			zombieState["insulatorArmorVisible"] = insulator->IsArmorVisible();
			zombieState["insulatorArmorGlowing"] = anim
				&& anim->GetTrackFollowerGlowEffectEnabled("Zombie_body", "insulator_armor");
			zombieState["insulatorArmorTexture1Loaded"] =
				ResourceManager::GetInstance().GetTexture(
					ResourceKeys::Textures::IMAGE_ZOMBIE_INSULATOR_ARMOR1, false) != nullptr;
			zombieState["insulatorArmorTexture2Loaded"] =
				ResourceManager::GetInstance().GetTexture(
					ResourceKeys::Textures::IMAGE_ZOMBIE_INSULATOR_ARMOR2, false) != nullptr;
			zombieState["insulatorArmorTexture3Loaded"] =
				ResourceManager::GetInstance().GetTexture(
					ResourceKeys::Textures::IMAGE_ZOMBIE_INSULATOR_ARMOR3, false) != nullptr;
		}
		if (auto* hijacker = dynamic_cast<HijackerZombie*>(z)) {
			zombieState["hijackerPhase"] = static_cast<int>(hijacker->GetPhase());
			zombieState["hijackerCandidate"] =
				hijacker->CanBeNightRoofHijackerCandidate();
			zombieState["hijackerLocked"] =
				board->GetNightRoofHijackerID() == hijacker->mZombieID;
		}
		if (auto* boiler = dynamic_cast<BoilerZombie*>(z)) {
			zombieState["boilerPhase"] = static_cast<int>(boiler->GetBoilerPhase());
			zombieState["boilerRemainingMs"] = static_cast<int>(std::lround(boiler->GetPhaseRemaining() * 1000));
			zombieState["boilerSpent"] = boiler->HasSpentOverdrive();
			zombieState["boilerRetryMs"] = static_cast<int>(std::lround(boiler->GetRetryRemaining() * 1000));
			zombieState["boilerResourceReady"] = ResourceManager::GetInstance().HasReanimation("BoilerZombie")
				&& ResourceManager::GetInstance().GetTexture("IMAGE_BOILER_PACK", false)
				&& boiler->GetAnimatorInternal()->GetTrackFollowerVisible("Zombie_body", "boiler_pack");
		}
		if (const auto* identity = ZombieIdentityVisuals::Find(z->mZombieType)) {
			zombieState["identity"] = identity->stem;
			zombieState["identityResourcesReady"] = ZombieIdentityVisuals::ResourcesReady(*identity);
			zombieState["identityHeadgearVisible"] = anim->GetTrackFollowerVisible("anim_head1", "identity_headgear");
			zombieState["identityStumpVisible"] = anim->GetTrackImageOverride("Zombie_outerarm_upper")
				== ResourceManager::GetInstance().GetTexture(ZombieIdentityVisuals::TextureKey(*identity, "outerarm_upper2"), false);
			zombieState["identityHeadVisible"] = anim->GetTrackVisible("anim_head1");
			zombieState["identityHairVisible"] = anim->GetTrackVisible("anim_hair");
			zombieState["identityTongueVisible"] = anim->GetTrackVisible("anim_tongue");
		}
        zombieState["pressureProtectorID"] = z->mPressureProtectorID;
        if (auto* guard = dynamic_cast<PressureGuardZombie*>(z)) {
            zombieState["pressureWindowUsed"] = static_cast<int>(std::lround(guard->GetDamageWindowUsed()));
            zombieState["pressureCanProtect"] = guard->CanProtect();
            zombieState["pressureStage"] = guard->GetPressureStage();
            zombieState["pressureEquipmentVisible"] = anim && anim->GetTrackFollowerVisible("Zombie_body", "pressure_guard_equipment");
            zombieState["pressureResourcesReady"] = ResourceManager::GetInstance().HasReanimation("PressureGuardZombie")
                && ResourceManager::GetInstance().GetTexture("IMAGE_PRESSURE_GUARD_EQUIPMENT", false)
                && ResourceManager::GetInstance().GetTexture("IMAGE_PRESSURE_GUARD_EQUIPMENT_DAMAGED1", false)
                && ResourceManager::GetInstance().GetTexture("IMAGE_PRESSURE_GUARD_EQUIPMENT_DAMAGED2", false)
                && ResourceManager::GetInstance().GetTexture("IMAGE_PRESSURE_GUARD_EQUIPMENT_SPENT", false);
        }
		if (auto* guard = dynamic_cast<ColdChainGuardZombie*>(z)) {
			zombieState["guardRepairMs"] = static_cast<int>(std::lround(guard->GetRepairRemaining() * 1000));
			zombieState["guardHasShield"] = guard->HasIceShield();
			zombieState["guardShieldStage"] = guard->GetShieldDamageStage();
			zombieState["guardShieldVisible"] = guard->GetAnimatorInternal()->GetTrackFollowerVisible("anim_innerarm2", "cold_chain_shield");
			zombieState["guardShieldGlowing"] = anim
				&& anim->GetTrackFollowerGlowEffectEnabled("anim_innerarm2", "cold_chain_shield");
			zombieState["guardResourcesReady"] = ResourceManager::GetInstance().HasReanimation("ColdChainGuardZombie")
				&& ResourceManager::GetInstance().GetTexture("IMAGE_COLDCHAIN_SHIELD", false)
				&& ResourceManager::GetInstance().GetTexture("IMAGE_COLDCHAIN_SHIELD_CRACKED1", false)
				&& ResourceManager::GetInstance().GetTexture("IMAGE_COLDCHAIN_SHIELD_CRACKED2", false);
		}
        zombieState["anchorRooted"] = z->IsAnchorRooted();
        zombieState["anchorRootPlantID"] = z->GetAnchorRootPlantID();
        zombieState["anchorRootMs"] = static_cast<int>(std::lround(z->GetAnchorRootRemaining()*1000));
        zombieState["anchorRootImmunityMs"] = static_cast<int>(std::lround(z->GetAnchorRootImmunity()*1000));
        if (const auto* ship = dynamic_cast<const EngineeringShipZombie*>(z)) {
            zombieState["shipPhase"] = ship->GetPhaseName();
            zombieState["shipPhaseRemainingMs"] = static_cast<int>(std::lround(ship->GetPhaseRemaining() * 1000));
            zombieState["shipTargetRow"] = ship->GetTargetRow();
            zombieState["shipTargetColumn"] = ship->GetTargetColumn();
            zombieState["shipShotCount"] = ship->GetShotCount();
            zombieState["shipVolleyShotsRemaining"] = ship->GetVolleyShotsRemaining();
            zombieState["shipLastShotHitCount"] = ship->GetLastShotHitCount();
            zombieState["shipShellRemainder"] = ship->GetShellDamageRemainder();
            zombieState["shipReinforced"] = ship->HasReinforced();
            zombieState["shipReinforcementCount"] = ship->GetReinforcementCount();
            zombieState["shipLaneSwitchCount"] = ship->GetLaneSwitchCount();
            zombieState["shipLaneDestinationRow"] = ship->GetLaneDestinationRow();
            zombieState["shipLaneProgressOn1000"] = static_cast<int>(std::lround(ship->GetLaneProgress() * 1000));
            zombieState["shipLaneFromY"] = ship->GetLaneFromY();
            if (const auto* collider = ship->GetColliderComponent()) {
                const SDL_FRect bounds = collider->GetBoundingBox();
                zombieState["shipColliderVisualYDeltaOn1000"] = static_cast<int>(std::lround(
                    (bounds.y + bounds.h * .5f - ship->GetVisualPosition().y) * 1000));
            }
            zombieState["shipLeftHatchVisible"] = anim && anim->GetTrackFollowerVisible("Zombie_body", "engineering_hatch_left");
            zombieState["shipRightHatchVisible"] = anim && anim->GetTrackFollowerVisible("Zombie_body", "engineering_hatch_right");
            zombieState["shipCoolingMs"] = static_cast<int>(std::lround(ship->GetCoolingDuration() * 1000));
            zombieState["shipEnraged"] = ship->IsEnraged();
            zombieState["shipButterImmunityMs"] = static_cast<int>(std::lround(ship->GetButterImmunityRemaining() * 1000));
            zombieState["shipShotVisualMs"] = static_cast<int>(std::lround(ship->GetShotVisualRemaining() * 1000));
            zombieState["shipDeathRemainingMs"] = static_cast<int>(std::lround(ship->GetDeathRemaining() * 1000));
            out["engineeringShipCount"] = out["engineeringShipCount"].get<int>() + 1;
            out["engineeringShip"] = zombieState;
        }
        if (const auto* parasol = dynamic_cast<const LotusParasolZombie*>(z)) {
            zombieState["parasolHealthOn2"] = static_cast<int>(std::lround(parasol->GetParasolHealth()*2));
            zombieState["parasolActive"] = parasol->IsParasolActive();
            zombieState["parasolReflections"] = parasol->GetReflectedCount();
            zombieState["parasolVisible"] = parasol->GetAnimatorInternal()->GetTrackFollowerVisible("anim_innerarm2", "lotus_parasol");
            out["lotusParasolCount"] = out["lotusParasolCount"].get<int>() + (parasol->IsDying() ? 0 : 1);
            out["lotusParasolActiveCount"] = out["lotusParasolActiveCount"].get<int>() + (parasol->IsParasolActive() ? 1 : 0);
            out["lotusParasolReflectedCount"] = out["lotusParasolReflectedCount"].get<int>() + parasol->GetReflectedCount();
            out["lotusParasolDurabilityOn2"] = out["lotusParasolDurabilityOn2"].get<int>() + zombieState["parasolHealthOn2"].get<int>();
        }
        if (const auto* sludge = dynamic_cast<const SludgeZombie*>(z)) {
            const Vector muzzleOffset = sludge->GetMuzzlePosition() - sludge->GetVisualPosition();
            zombieState["sludgeMuzzleOffsetOn1000"] = {
                static_cast<int>(std::lround(muzzleOffset.x * 1000)),
                static_cast<int>(std::lround(muzzleOffset.y * 1000)) };
            zombieState["sludgeWindupMs"] = static_cast<int>(std::lround(sludge->GetWindup()*1000));
            zombieState["sludgeReloadMs"] = static_cast<int>(std::lround(sludge->GetReload()*1000));
            zombieState["sludgeShots"] = sludge->GetShots();
            zombieState["sludgeRepaired"] = sludge->GetRepairedTotal();
            zombieState["sludgeRepairs"] = sludge->GetRepairCount();
            zombieState["coneStage"] = static_cast<int>(sludge->mHelmStage);
        }
        if (const auto* salvage = dynamic_cast<const SalvageZombie*>(z)) {
            zombieState["salvageHasHook"] = salvage->HasHook();
            zombieState["salvageTargetID"] = salvage->GetSalvageTargetID();
            zombieState["salvageWindupMs"] = static_cast<int>(std::lround(salvage->GetSalvageWindup()*1000));
            zombieState["salvageCooldownMs"] = static_cast<int>(std::lround(salvage->GetSalvageCooldown()*1000));
            zombieState["salvageCount"] = salvage->GetSalvageCount();
        }
        if (const auto* diver = dynamic_cast<const HeavyDiverZombie*>(z)) {
            zombieState["diverSubmerged"] = diver->IsSubmerged();
            zombieState["diverBreathing"] = diver->IsBreathing();
            zombieState["diverAirMs"] = static_cast<int>(std::lround(diver->GetAirRemaining()*1000));
            zombieState["diverSmashMs"] = static_cast<int>(std::lround(diver->GetSmashRemaining()*1000));
            zombieState["diverSmashCount"] = diver->GetSmashCount();
            zombieState["diverPeaDamage100"] = diver->ModifyProjectileDamage(100, BulletType::BULLET_PEA);
            zombieState["diverCabbageDamage100"] = diver->ModifyProjectileDamage(100, BulletType::BULLET_CABBAGE);
            zombieState["diverResourcesReady"] = ResourceManager::GetInstance().HasReanimation("HeavyDiverZombie")
                && ResourceManager::GetInstance().GetTexture("IMAGE_HEAVYDIVER_HELMET", false)
                && ResourceManager::GetInstance().GetTexture("IMAGE_HEAVYDIVER_TANKS", false)
                && ResourceManager::GetInstance().GetTexture("IMAGE_HEAVYDIVER_ANCHOR", false);
        }
		zombieState["thunderResistanceMs"] = static_cast<int>(std::lround(z->GetThunderResistanceRemaining()*1000));
        if(auto* mortar=dynamic_cast<FloodMortarZombie*>(z)) {
            zombieState["floodReloadMs"]=static_cast<int>(std::round(mortar->GetReloadRemaining()*1000));
            zombieState["floodShots"]=mortar->GetShotCount();zombieState["floodTargetRow"]=mortar->GetTargetRow();
            zombieState["floodTargetColumn"]=mortar->GetTargetColumn();zombieState["floodMonteCarlo"]=mortar->UsedMonteCarlo();
            zombieState["floodRollouts"]=mortar->GetRollouts();
            zombieState["floodResourcesReady"]=ResourceManager::GetInstance().HasReanimation("FloodMortarZombie")
                && ResourceManager::GetInstance().GetTexture("IMAGE_FLOOD_MORTAR_PACK",false)
                && ResourceManager::GetInstance().GetTexture("PARTICLE_WATER_BLAST",false)
                && ResourceManager::GetInstance().GetTexture("PARTICLE_WATER_MIST",false)
                && ResourceManager::GetInstance().GetTexture("PARTICLE_WATER_DROPLETS",false);
        }
        if (auto* ferry=dynamic_cast<FogFerryZombie*>(z)) {
            zombieState["ferryPhase"]=static_cast<int>(ferry->GetFerryPhase());
            zombieState["ferryRemainingMs"]=static_cast<int>(std::lround(ferry->GetFerryRemaining()*1000));
            zombieState["ferryUses"]=ferry->GetFerryUses();
            zombieState["ferryMovedCount"]=ferry->GetFerryMovedCount();
            zombieState["ferryTargetColumn"]=ferry->GetFerryTargetColumn();
            zombieState["ferryChannelRatePct"]=static_cast<int>(std::lround(ferry->GetChannelRate()*100));
            const auto* stump=ResourceManager::GetInstance().GetTexture("IMAGE_FOG_FERRY_OUTERARM_UPPER2",false);
            zombieState["ferryStumpVisible"]=stump && anim && anim->GetTrackImageOverride("Zombie_outerarm_upper")==stump;
            zombieState["ferryLimbResourcesReady"]=stump
                && ResourceManager::GetInstance().GetTexture("PARTICLE_FOG_FERRY_HEAD",false)
                && ResourceManager::GetInstance().GetTexture("PARTICLE_FOG_FERRY_ARM",false);
            zombieState["ferryResourcesReady"]=ResourceManager::GetInstance().HasReanimation("FogFerryZombie")
                && ResourceManager::GetInstance().GetTexture("IMAGE_FOG_FERRY_PACK",false)
                && ResourceManager::GetInstance().GetTexture("PARTICLE_FOG_FERRY_SQUARE",false)
                && ResourceManager::GetInstance().GetTexture("PARTICLE_FOG_FERRY_MIST",false);
        }
        if(auto* shooter=dynamic_cast<PressureShooterZombie*>(z)) {
            zombieState["pressureShots"]=shooter->GetShotsFired();
            zombieState["pressureBurstShot"]=shooter->GetBurstShot();
            zombieState["pressureReloadMs"]=static_cast<int>(std::lround(shooter->GetReloadRemaining()*1000));
            zombieState["pressureGunFrame"]=shooter->GetGunFrame();
            zombieState["pressureResourcesReady"]=ResourceManager::GetInstance().HasReanimation("PressureShooterHead")
                && ResourceManager::GetInstance().HasReanimation("PressureShooterZombie")
                && ResourceManager::GetInstance().GetTexture("IMAGE_PRESSURE_PROJECTILE",false)
                && ResourceManager::GetInstance().GetTexture("IMAGE_PRESSURE_TANK",false);
        }
		if (auto* engineer = dynamic_cast<DisasterEngineerZombie*>(z)) {
			zombieState["engineerFull"] = engineer->HasFullCanister();
			zombieState["engineerReloadPaid"] = engineer->IsReloadPaid();
			zombieState["engineerReloadMs"] = static_cast<int>(std::lround(engineer->GetReloadRemaining()*1000));
			zombieState["engineerProtectionUses"] = engineer->GetProtectionUses();
			bool canisterResourcesReady = ResourceManager::GetInstance().HasReanimation("DisasterEngineerZombie");
			for (int stage = 0; stage <= 4; ++stage) {
				canisterResourcesReady = canisterResourcesReady && ResourceManager::GetInstance().GetTexture(
					"IMAGE_DISASTER_CANISTER_" + std::to_string(stage), false);
			}
			zombieState["engineerResourcesReady"] = canisterResourcesReady;
		}
		if (auto* worker = dynamic_cast<IceWorkerZombie*>(z)) {
			zombieState["iceRemainingMs"] = static_cast<int>(std::lround(worker->GetIceRemaining() * 1000.0f));
			zombieState["nextIceYieldOn1000"] = static_cast<int>(std::lround(worker->GetNextIceYield() * 1000.0f));
			zombieState["iceBatches"] = worker->GetIceBatches();
			zombieState["iceMachineVisible"] = worker->HasIceMachine();
		}
		if (auto* healer = dynamic_cast<HealerZombie*>(z)) {
			++healerZombieCount;
			if (healer->mSpawnWave == 3) ++healerWave3Count;
			zombieState["healerTreatmentState"] =
				HealerTreatmentStateName(healer->GetTreatmentState());
			zombieState["healerCooldownMs"] = static_cast<int>(std::lround(
				healer->GetHealCooldownRemaining() * 1000.0f));
			zombieState["healerRetryMs"] = static_cast<int>(std::lround(
				healer->GetRetryRemaining() * 1000.0f));
			zombieState["healerCastRemainingMs"] = static_cast<int>(std::lround(
				healer->GetCastRemaining() * 1000.0f));
			zombieState["healerFocusedTargetID"] = healer->GetFocusedTargetID();
			zombieState["healerLastTargetCount"] = healer->GetLastHealTargetCount();
			zombieState["healerLastTotalAmount"] = healer->GetLastHealTotalAmount();
			zombieState["healerStrategicWaitMs"] = static_cast<int>(std::lround(
				healer->GetStrategicWaitElapsed() * 1000.0f));
			zombieState["healerDecisionMode"] =
				HealerDecisionModeName(healer->GetLastDecisionMode());
			zombieState["healerDecisionAction"] =
				HealerDecisionActionName(healer->GetLastDecisionAction());
			zombieState["healerMonteCarloRolloutCount"] =
				healer->GetLastMonteCarloRolloutCount();
			zombieState["healerMonteCarloCandidateCount"] =
				healer->GetLastMonteCarloCandidateCount();
			zombieState["healerMonteCarloZombieCount"] =
				healer->GetLastMonteCarloZombieCount();
			zombieState["healerMonteCarloCardCount"] =
				healer->GetLastMonteCarloCardCount();
			zombieState["healerMonteCarloBestScoreOn100"] =
				static_cast<int>(std::lround(
					healer->GetLastMonteCarloBestScore() * 100.0f));
			zombieState["healerDisabled"] = healer->IsHealingPermanentlyDisabled();
			zombieState["healerGearFollower"] = healer->HasTreatmentGearFollower();
			zombieState["healerGearVisible"] = healer->IsTreatmentGearVisible();
			zombieState["healerGearTextureKey"] =
				healer->GetTreatmentGearTextureKey();
		}
		if (auto* eliteLadder = dynamic_cast<EliteLadderZombie*>(z)) {
			++eliteLadderZombieCount;
			zombieState["eliteLadderScanComplete"] = eliteLadder->IsRowScanComplete();
			zombieState["eliteLadderScanRemainingMs"] = static_cast<int>(std::lround(
				eliteLadder->GetRowScanTimeRemaining() * 1000.0f));
			zombieState["eliteLadderScannedPlantHealth"] =
				eliteLadder->GetScannedPlantHealth();
			zombieState["eliteLadderScannedPultCount"] =
				eliteLadder->GetScannedPultCount();
			zombieState["eliteLadderScannedShooterCount"] =
				eliteLadder->GetScannedShooterCount();
			zombieState["eliteLadderInfinite"] =
				eliteLadder->HasInfiniteLadderAbility();
			zombieState["eliteLadderDoubleAnim"] =
				eliteLadder->HasDoubledAnimationSpeed();
			zombieState["eliteLadderBodyBonus"] =
				eliteLadder->HasBodyHealthBonus();
			zombieState["eliteLadderShieldDoubled"] =
				eliteLadder->HasDoubledShieldHealth();
		}
		if (auto* ladder = dynamic_cast<LadderZombie*>(z)) {
			zombieState["ladderPhase"] = ladder->GetPhaseName();
			zombieState["ladderShieldStage"] = static_cast<int>(ladder->GetShieldStage());
			zombieState["ladderTextureKey"] = ladder->GetCurrentLadderTextureKey();
			zombieState["ladderPlacementRow"] = ladder->GetPlacementRow();
			zombieState["ladderPlacementColumn"] = ladder->GetPlacementColumn();
			zombieState["ladderTrackVisible"] = anim
				&& anim->GetTrackVisible("Zombie_ladder_1");
		}
		if (auto* polevaulter = dynamic_cast<Polevaulter*>(z)) {
			const char* vaultState = "RUNNING";
			if (polevaulter->mVaultState == Polevaulter::VaultState::JUMPING) {
				vaultState = "JUMPING";
			}
			else if (polevaulter->mVaultState == Polevaulter::VaultState::WALKING) {
				vaultState = "WALKING";
			}
			zombieState["vaultState"] = vaultState;
			zombieState["hasVaulted"] = polevaulter->mHasVaulted;
			zombieState["lastVaultDistanceOn1000"] = static_cast<int>(std::lround(
				polevaulter->GetLastVaultDistance() * 1000.0f));
			zombieState["vaultExtraDistanceAppliedOn1000"] = static_cast<int>(std::lround(
				polevaulter->GetVaultExtraDistanceApplied() * 1000.0f));
			zombieState["vaultProgressOn1000"] = static_cast<int>(std::lround(
				polevaulter->GetVaultProgress() * 1000.0f));
			zombieState["vaultBlockChecked"] = polevaulter->HasCheckedVaultBlock();
			zombieState["vaultHasTarget"] = polevaulter->HasVaultTarget();
		}
		if (auto* dolphin = dynamic_cast<DolphinRiderZombie*>(z)) {
			const char* phase = "APPROACHING";
			switch (dolphin->GetPhase()) {
			case DolphinRiderZombie::Phase::APPROACHING: phase = "APPROACHING"; break;
			case DolphinRiderZombie::Phase::ENTERING_POOL: phase = "ENTERING_POOL"; break;
			case DolphinRiderZombie::Phase::RIDING: phase = "RIDING"; break;
			case DolphinRiderZombie::Phase::JUMPING: phase = "JUMPING"; break;
			case DolphinRiderZombie::Phase::SWIMMING: phase = "SWIMMING"; break;
			case DolphinRiderZombie::Phase::WALKING_WITHOUT_DOLPHIN:
				phase = "WALKING_WITHOUT_DOLPHIN";
				break;
			}
			const Vector visualCompensation = dolphin->GetDolphinVisualCompensation();
			zombieState["dolphinPhase"] = phase;
			zombieState["hasDolphin"] = dolphin->HasDolphin();
			zombieState["dolphinEntrySplashPlayed"] = dolphin->HasPlayedEntrySplash();
			zombieState["dolphinEntryProgressOn1000"] = static_cast<int>(std::lround(
				dolphin->GetEntryProgress() * 1000.0f));
			zombieState["dolphinJumpBlockChecked"] = dolphin->HasCheckedJumpBlocker();
			zombieState["successfulDolphinJumps"] = dolphin->GetSuccessfulDolphinJumps();
			zombieState["dolphinJumpCapacity"] = dolphin->GetDolphinJumpCapacity();
			zombieState["dolphinJumpProgressOn1000"] = static_cast<int>(std::lround(
				dolphin->GetJumpProgress() * 1000.0f));
			zombieState["dolphinVisualCompensationXOn1000"] =
				static_cast<int>(std::lround(visualCompensation.x * 1000.0f));
			zombieState["dolphinVisualCompensationYOn1000"] =
				static_cast<int>(std::lround(visualCompensation.y * 1000.0f));
			// 同时检查时间轴原生显隐、已加载材质与实例门控，避免仅 SetTrackVisible 掩盖缺腿资源。
			const auto animator = z->GetAnimatorInternal();
			const auto reanim = animator ? animator->GetReanimation() : nullptr;
			const auto visibleTrack = [&](const char* name) {
				const auto* track = reanim ? reanim->GetTrack(name) : nullptr;
				if (!track || track->mFrames.empty() || !animator->GetTrackVisible(name)) return false;
				const int frame = std::clamp(static_cast<int>(z->GetCurrentFrame()),
					0, static_cast<int>(track->mFrames.size()) - 1);
				const auto& pose = track->mFrames[frame];
				return pose.f >= 0 && pose.a > 0.0f && pose.image != nullptr;
			};
			int landBodyTracks = 0;
			for (const char* name : { "Zombie_dolphinrider_innerleg_foot", "Zombie_dolphinrider_innerleg_lower",
				"Zombie_dolphinrider_innerleg_upper", "Zombie_dolphinrider_body2",
				"Zombie_dolphinrider_outerleg_foot1", "Zombie_dolphinrider_outerleg_foot2",
				"Zombie_dolphinrider_outerleg_lower", "Zombie_dolphinrider_outerleg_upper" }) {
				landBodyTracks += visibleTrack(name) ? 1 : 0;
			}
			zombieState["dolphinLandBodyTracksVisible"] = landBodyTracks;
			zombieState["dolphinWaterTracksVisible"] =
				static_cast<int>(visibleTrack("Zombie_dolphinrider_watershadow"))
				+ static_cast<int>(visibleTrack("Zombie_dolphinrider_whitewater"));
		}
		if (auto* pogo = dynamic_cast<PogoZombie*>(z)) {
			const Vector visual = pogo->GetVisualPosition();
			zombieState["pogoPhase"] = PogoPhaseName(pogo->GetPhase());
			zombieState["hasPogo"] = pogo->HasPogo();
			zombieState["pogoShadowVisible"] = z->GetShadow() && z->GetShadow()->IsVisible();
			zombieState["pogoBounceRemainingMs"] = static_cast<int>(std::lround(
				pogo->GetBounceRemaining() * 1000.0f));
			zombieState["pogoBounceProgressOn1000"] = static_cast<int>(std::lround(
				pogo->GetBounceProgress() * 1000.0f));
			zombieState["pogoAltitudeOn1000"] = static_cast<int>(std::lround(
				pogo->GetPogoAltitude() * 1000.0f));
			zombieState["pogoVisualLiftOn1000"] = static_cast<int>(std::lround(
				(pos.y - visual.y) * 1000.0f));
			zombieState["pogoJumpBlockChecked"] = pogo->HasCheckedJumpBlocker();
			zombieState["pogoForwardDistanceOn1000"] = static_cast<int>(std::lround(
				pogo->GetForwardDistanceTotal() * 1000.0f));
			zombieState["pogoForwardAppliedOn1000"] = static_cast<int>(std::lround(
				pogo->GetForwardDistanceApplied() * 1000.0f));
			zombieState["pogoGlassesVisible"] =
				anim && anim->GetTrackVisible("anim_head_glasses");
			zombieState["pogoStickVisible"] = anim
				&& (anim->GetTrackVisible("Zombie_pogo_stick")
					|| anim->GetTrackVisible("Zombie_pogo_stick2"));
		}
		if (auto* elitePogo = dynamic_cast<ElitePogoZombie*>(z)) {
			++elitePogoZombieCount;
			zombieState["elitePogoImpactBufferAvailable"] = elitePogo->HasImpactBuffer();
		}
		if (auto* bungee = dynamic_cast<BungeeZombie*>(z)) {
			const MonteCarloTargetStats& stats = bungee->GetMonteCarloStats();
			zombieState["bungeePhase"] = BungeePhaseName(bungee->GetPhase());
			zombieState["bungeeTargetMode"] =
				BungeeTargetModeName(bungee->GetTargetMode());
			zombieState["bungeeAltitudeInt"] = static_cast<int>(std::lround(
				bungee->GetAltitude()));
			zombieState["bungeePhaseTimerMs"] = static_cast<int>(std::lround(
				bungee->GetPhaseTimer() * 1000.0f));
			zombieState["bungeeTargetRow"] = bungee->GetTargetRow();
			zombieState["bungeeTargetColumn"] = bungee->GetTargetColumn();
			zombieState["bungeeTargetPlantID"] = bungee->GetTargetPlantID();
			zombieState["bungeeTargetInitialized"] = bungee->HasSelectedTarget();
			zombieState["bungeeTargetableGround"] =
				bungee->CanBeTargetedByProjectile(false);
			zombieState["bungeeMonteCarloRolloutCount"] = stats.rolloutCount;
			zombieState["bungeeMonteCarloCandidateCount"] = stats.candidateCount;
			zombieState["bungeeMonteCarloZombieCount"] = stats.sampledZombieCount;
			zombieState["bungeeMonteCarloPlantCount"] = stats.sampledPlantCount;
			zombieState["bungeeMonteCarloSupportCount"] = stats.supportPlantCount;
			zombieState["bungeeMonteCarloCardCount"] = stats.cardCount;
			zombieState["bungeeMonteCarloBestScoreOn100"] =
				static_cast<int>(std::lround(stats.bestScore * 100.0f));
		}
		if (auto* eliteJack = dynamic_cast<EliteJackInTheBoxZombie*>(z)) {
			++eliteJackZombieCount;
			zombieState["jackPhase"] = JackPhaseName(eliteJack->GetPhase());
			const Vector boxPosition = eliteJack->GetThrownBoxPosition();
			const Vector targetPosition = eliteJack->GetThrowTargetPosition();
			zombieState["eliteJackThrowCountdownMs"] =
				static_cast<int>(std::lround(
					eliteJack->GetThrowCountdown() * 1000.0f));
			zombieState["eliteJackBoxInFlight"] = eliteJack->IsBoxInFlight();
			zombieState["eliteJackBoxFlightProgressOn1000"] =
				static_cast<int>(std::lround(
					eliteJack->GetBoxFlightProgress() * 1000.0f));
			zombieState["eliteJackBoxXInt"] =
				static_cast<int>(std::lround(boxPosition.x));
			zombieState["eliteJackBoxYInt"] =
				static_cast<int>(std::lround(boxPosition.y));
			zombieState["eliteJackTargetRow"] =
				eliteJack->GetThrowTargetRow();
			zombieState["eliteJackTargetXInt"] =
				static_cast<int>(std::lround(targetPosition.x));
			zombieState["eliteJackTargetYInt"] =
				static_cast<int>(std::lround(targetPosition.y));
			zombieState["eliteJackThrowWasMindControlled"] =
				eliteJack->WasThrownByMindControlledZombie();
			zombieState["eliteJackTargetingMode"] =
				EliteJackTargetingModeName(
					eliteJack->GetLastPlantTargetingMode());
			zombieState["eliteJackMonteCarloRolloutCount"] =
				eliteJack->GetLastMonteCarloRolloutCount();
			zombieState["eliteJackMonteCarloCandidateCount"] =
				eliteJack->GetLastMonteCarloCandidateCount();
			zombieState["eliteJackMonteCarloZombieCount"] =
				eliteJack->GetLastMonteCarloZombieCount();
			zombieState["eliteJackMonteCarloCardCount"] =
				eliteJack->GetLastMonteCarloCardCount();
			zombieState["eliteJackMonteCarloCoordinationLossOn100"] =
				static_cast<int>(std::lround(
					eliteJack->GetLastMonteCarloCoordinationLoss() * 100.0f));
			zombieState["eliteJackBoxTrackVisible"] =
				anim && anim->GetTrackVisible("Zombie_jackbox_box");
			zombieState["jackHandleTrackVisible"] =
				anim && anim->GetTrackVisible("Zombie_jackbox_handle");
			zombieState["jackRunVelocityOn1000"] =
				static_cast<int>(std::lround(
					eliteJack->GetRunVelocity() * 1000.0f));
			out["eliteJack"] = zombieState;
		}
		else if (auto* jack = dynamic_cast<JackInTheBoxZombie*>(z)) {
			++jackZombieCount;
			zombieState["jackPhase"] = JackPhaseName(jack->GetPhase());
			zombieState["jackPopCountdownMs"] = static_cast<int>(std::lround(
				jack->GetPopCountdown() * 1000.0f));
			zombieState["jackRunVelocityOn1000"] = static_cast<int>(std::lround(
				jack->GetRunVelocity() * 1000.0f));
			zombieState["jackSurprisePlayed"] = jack->HasPlayedSurprise();
			zombieState["jackExplosionResolved"] = jack->HasResolvedExplosion();
			zombieState["jackHead1Visible"] =
				anim && anim->GetTrackVisible("anim_head1");
			zombieState["jackHead2Visible"] =
				anim && anim->GetTrackVisible("anim_head2");
			zombieState["jackLowerArmVisible"] =
				anim && anim->GetTrackVisible("zombie_jackbox_outerarm_lower");
			zombieState["jackBoxTrackVisible"] =
				anim && anim->GetTrackVisible("Zombie_jackbox_box");
			zombieState["jackHandleTrackVisible"] =
				anim && anim->GetTrackVisible("Zombie_jackbox_handle");
			out["jack"] = zombieState;
		}
		if (auto* balloon = dynamic_cast<BalloonZombie*>(z)) {
			const char* phase = "FLYING";
			switch (balloon->GetPhase()) {
			case BalloonZombie::Phase::FLYING: phase = "FLYING"; break;
			case BalloonZombie::Phase::POPPING: phase = "POPPING"; break;
			case BalloonZombie::Phase::WALKING: phase = "WALKING"; break;
			}
			zombieState["balloonPhase"] = phase;
			zombieState["balloonHealth"] = balloon->GetBalloonHealth();
			zombieState["balloonMaxHealth"] = balloon->GetBalloonMaxHealth();
			zombieState["balloonFlightVelocityOn1000"] =
				static_cast<int>(std::lround(balloon->GetFlightVelocity() * 1000.0f));
			zombieState["balloonBloverBlowing"] = balloon->IsBloverBlowing();
			zombieState["balloonBloverDirection"] =
				WindDirectionName(balloon->GetBloverBlowDirection());
			zombieState["balloonBloverRemainingInt"] =
				static_cast<int>(std::lround(balloon->GetBloverBlowRemaining()));
			zombieState["balloonPropellerFrameOn1000"] =
				static_cast<int>(std::lround(balloon->GetPropellerFrame() * 1000.0f));
			zombieState["balloonPropellerPlaying"] = balloon->IsPropellerPlaying();
			zombieState["balloonHatVisible"] =
				anim && anim->GetTrackVisible("hat");
		}
		if (auto* digger = dynamic_cast<DiggerZombie*>(z)) {
			const auto* shadow = z->GetShadow();
			zombieState["diggerPhase"] = DiggerPhaseName(digger->GetPhase());
			zombieState["diggerHasPickaxe"] = digger->HasPickaxe();
			zombieState["diggerSurpriseShown"] = digger->HasShownSurprise();
			zombieState["diggerMovingRight"] = digger->IsMovingRight();
			zombieState["diggerPickaxeWalkVelocityOn1000"] = static_cast<int>(
				std::lround(digger->GetPickaxeWalkVelocityValue() * 1000.0f));
			zombieState["diggerCanTriggerGameOver"] = digger->CanTriggerGameOver();
			zombieState["diggerTargetableGround"] =
				digger->CanBeTargetedByProjectile(false);
			zombieState["diggerPhaseRemainingMs"] = static_cast<int>(std::lround(
				digger->GetPhaseRemaining() * 1000.0f));
			zombieState["diggerAltitudeOn1000"] = static_cast<int>(std::lround(
				digger->GetAltitude() * 1000.0f));
			zombieState["diggerPickaxeVisible"] =
				anim && anim->GetTrackVisible("Zombie_digger_pickaxe");
			zombieState["diggerDirtVisible"] =
				anim && anim->GetTrackVisible("Zombie_digger_dirt");
			zombieState["diggerHardhatVisible"] =
				anim && anim->GetTrackVisible("Zombie_digger_hardhat");
			zombieState["diggerHeadEyeVisible"] =
				anim && anim->GetTrackVisible("Zombie_digger_head_eye");
			zombieState["diggerShadowVisible"] = shadow && shadow->IsVisible() && shadow->IsEnabled();
			zombieState["diggerGroundTrackVisible"] =
				anim && anim->GetTrackVisible("_ground");
			if (auto* eliteDigger = dynamic_cast<EliteDiggerZombie*>(digger)) {
				zombieState["eliteDiggerBlastResolved"] =
					eliteDigger->HasResolvedBlast();
			}
		}
		if (auto* adaptive = dynamic_cast<AdaptiveHelmetZombie*>(z)) {
			if (adaptive->HasAdapted()) ++adaptedHelmetZombieCount;
			const PlantDamageOrigin origin = adaptive->GetAdaptedOrigin();
			zombieState["adaptiveHasAdapted"] = adaptive->HasAdapted();
			zombieState["adaptiveOriginKind"] = static_cast<int>(origin.kind);
			zombieState["adaptiveOriginLineage"] = static_cast<int>(origin.lineage);
			zombieState["adaptiveHelmetVisible"] =
				adaptive->IsAdaptiveHelmetVisible();
			zombieState["adaptiveBadgeVisible"] =
				adaptive->IsAdaptedBadgeVisible();
			zombieState["adaptiveHelmetTextureLoaded"] =
				ResourceManager::GetInstance().GetTexture(
					ResourceKeys::Textures::IMAGE_ZOMBIE_ADAPTIVE_HELMET, false) != nullptr;
			zombieState["adaptiveBadgeTextureLoaded"] =
				ResourceManager::GetInstance().GetTexture(
					ResourceKeys::Textures::IMAGE_ZOMBIE_ADAPTIVE_BADGE, false) != nullptr;
		}
		if (auto* snowBurrow = dynamic_cast<SnowBurrowZombie*>(z)) {
			const auto* shadow = z->GetShadow();
			zombieState["snowBurrowPhase"] = snowBurrow->GetPhaseName();
			zombieState["snowBurrowPhaseRemainingMs"] = static_cast<int>(std::lround(
				snowBurrow->GetPhaseRemaining() * 1000.0f));
			zombieState["snowBurrowOriginXInt"] = static_cast<int>(std::lround(
				snowBurrow->GetBurrowOriginX()));
			zombieState["snowBurrowLimitXInt"] = static_cast<int>(std::lround(
				snowBurrow->GetBurrowLimitX()));
			zombieState["snowBurrowTargetXInt"] = static_cast<int>(std::lround(
				snowBurrow->GetBurrowTargetX()));
			zombieState["snowBurrowMaxDistanceInt"] = static_cast<int>(std::lround(
				snowBurrow->GetBurrowOriginX() - snowBurrow->GetBurrowLimitX()));
			zombieState["snowBurrowEmergenceColumn"] =
				snowBurrow->GetEmergenceColumn();
			zombieState["snowBurrowsCommitted"] = snowBurrow->GetBurrowsCommitted();
			zombieState["snowBurrowRetryRemainingMs"] = static_cast<int>(std::lround(
				snowBurrow->GetReburrowRetryRemaining() * 1000.0f));
			zombieState["snowBurrowNaturalImpactPending"] =
				snowBurrow->IsNaturalImpactPending();
			zombieState["snowBurrowTargetableGroundProjectile"] =
				snowBurrow->CanBeTargetedByProjectile(false);
			zombieState["snowBurrowGroundHazardEligible"] =
				snowBurrow->CanBeAffectedByGroundHazards();
			zombieState["snowBurrowInterruptibleRemainingMs"] = static_cast<int>(
				std::lround(snowBurrow->GetInterruptibleSpecialActionRemaining() * 1000.0f));
			zombieState["snowBurrowShadowVisible"] = shadow && shadow->IsVisible() && shadow->IsEnabled();
			zombieState["snowBurrowShovelVisible"] = anim
				&& anim->GetTrackVisible("Zombie_digger_pickaxe");
			zombieState["snowBurrowHatVisible"] = anim
				&& anim->GetTrackVisible("Zombie_digger_hardhat");
		}
		if (auto* zamboni = dynamic_cast<ZamboniZombie*>(z)) {
			zombieState["zamboniDamageStage"] = zamboni->GetDamageStage();
			zombieState["zamboniPuncturedByCaltrop"] = zamboni->IsPuncturedByCaltrop();
			zombieState["zamboniCaltropDeathRemainingMs"] = static_cast<int>(std::lround(
				zamboni->GetCaltropDeathTimer() * 1000.0f));
			zombieState["zamboniDriveSpeedOn1000"] = static_cast<int>(std::lround(
				zamboni->GetDriveSpeed() * 1000.0f));
			zombieState["zamboniDriveCoordinateBaseXInt"] = static_cast<int>(std::lround(
				zamboni->GetDriveCoordinateBaseX()));
			const Vector shakeOffset = zamboni->GetDamageShakeOffset();
			zombieState["zamboniShakeXOn1000"] =
				static_cast<int>(std::lround(shakeOffset.x * 1000.0f));
			zombieState["zamboniShakeYOn1000"] =
				static_cast<int>(std::lround(shakeOffset.y * 1000.0f));
			const Vector visualPosition = zamboni->GetVisualPosition();
			if (const auto* collider = zamboni->GetColliderComponent()) {
				const SDL_FRect bounds = collider->GetBoundingBox();
				// 同一状态下导出相对视觉原点的整数投影，避免倍速与取证帧导致绝对坐标漂移。
				zombieState["zamboniColliderFromVisualXOn1000"] =
					static_cast<int>(std::lround((bounds.x - visualPosition.x) * 1000.0f));
				zombieState["zamboniColliderFromVisualYOn1000"] =
					static_cast<int>(std::lround((bounds.y - visualPosition.y) * 1000.0f));
				zombieState["zamboniColliderWidthInt"] =
					static_cast<int>(std::lround(bounds.w));
				zombieState["zamboniColliderHeightInt"] =
					static_cast<int>(std::lround(bounds.h));
			}
			const float trailMinX = z->mZombieType == ZombieType::ZOMBIE_GILDED_ZAMBONI
				? board->GetGoldenIceTrailMinX(z->mRow)
				: board->GetIceTrailMinX(z->mRow);
			zombieState["zamboniIceFromVisualXOn1000"] = static_cast<int>(std::lround(
				(trailMinX - visualPosition.x) * 1000.0f));
		}
		if (auto* catapult = dynamic_cast<CatapultZombie*>(z)) {
			zombieState["catapultPhase"] = CatapultPhaseName(catapult->GetPhase());
			zombieState["catapultBasketballs"] = catapult->GetBasketballCount();
			zombieState["catapultDamageStage"] = catapult->GetDamageStage();
			zombieState["catapultPuncturedByCaltrop"] = catapult->IsCaltropPunctured();
			zombieState["catapultPhaseRemainingMs"] = static_cast<int>(std::lround(
				catapult->GetPhaseTimer() * 1000.0f));
			zombieState["catapultDriveSpeedOn1000"] = static_cast<int>(std::lround(
				catapult->GetDriveSpeed() * 1000.0f));
			const Vector visualPosition = catapult->GetVisualPosition();
			const Vector butterAnchor = catapult->GetButterSplatAnchor();
			const Vector iceTrapBottomAnchor = catapult->GetIceTrapBottomAnchor();
			zombieState["catapultButterAnchorFromVisualXOn1000"] = static_cast<int>(
				std::lround((butterAnchor.x - visualPosition.x) * 1000.0f));
			zombieState["catapultButterAnchorFromVisualYOn1000"] = static_cast<int>(
				std::lround((butterAnchor.y - visualPosition.y) * 1000.0f));
			zombieState["catapultIceTrapBottomFromVisualXOn1000"] = static_cast<int>(
				std::lround((iceTrapBottomAnchor.x - visualPosition.x) * 1000.0f));
			zombieState["catapultIceTrapBottomFromVisualYOn1000"] = static_cast<int>(
				std::lround((iceTrapBottomAnchor.y - visualPosition.y) * 1000.0f));
			if (const auto* collider = catapult->GetColliderComponent()) {
				const SDL_FRect bounds = collider->GetBoundingBox();
				zombieState["catapultColliderFromVisualXOn1000"] = static_cast<int>(
					std::lround((bounds.x - visualPosition.x) * 1000.0f));
				zombieState["catapultColliderFromVisualYOn1000"] = static_cast<int>(
					std::lround((bounds.y - visualPosition.y) * 1000.0f));
				zombieState["catapultColliderWidthInt"] = static_cast<int>(std::lround(bounds.w));
				zombieState["catapultColliderHeightInt"] = static_cast<int>(std::lround(bounds.h));
			}
		}
		if (auto* gargantuar = dynamic_cast<GargantuarZombie*>(z)) {
			if (!releasedGargantuar && gargantuar->HasReleasedImp()) {
				releasedGargantuar = gargantuar;
			}
			zombieState["gargantuarPhase"] = GargantuarPhaseName(gargantuar->GetPhase());
			zombieState["gargantuarHasImp"] = gargantuar->HasImp();
			zombieState["gargantuarSmashApplied"] = gargantuar->HasAppliedSmash();
			zombieState["gargantuarThrowReleased"] = gargantuar->HasReleasedImp();
			zombieState["gargantuarTargetRow"] = gargantuar->GetActionTargetRow();
			zombieState["gargantuarTargetColumn"] = gargantuar->GetActionTargetColumn();
			zombieState["gargantuarTargetZombieID"] = gargantuar->GetActionTargetZombieID();
			zombieState["gargantuarThrowDistanceInt"] = static_cast<int>(std::lround(
				gargantuar->GetThrowDistance()));
			if (gargantuar->GetPhase() == GargantuarZombie::Phase::THROWING && !gargantuar->IsMovingRight()) {
				const float release = GargantuarZombie::GetForecastImpReleaseOffsetX(z->mZombieType);
				zombieState["impForecastLandingX"] = ImpThrowRules::LandingX(z->GetPosition().x, release,
					ImpThrowRules::FlightSeconds(gargantuar->GetThrowDistance()));
			}
			zombieState["gargantuarWeapon"] = GargantuarWeaponName(
				gargantuar->GetWeaponVariant());
			zombieState["gargantuarDamageStage"] = gargantuar->GetDamageStage();
			zombieState["gargantuarHeadTextureKey"] =
				gargantuar->GetCurrentHeadTextureKey();
			const auto* expectedHead = ResourceManager::GetInstance().GetTexture(gargantuar->GetCurrentHeadTextureKey(), false);
			zombieState["gargantuarHeadTextureApplied"] = expectedHead && anim
				&& anim->GetTrackImageOverride("anim_head1") == expectedHead;
			zombieState["gargantuarBodyTextureKey"] =
				gargantuar->GetCurrentBodyTextureKey();
			zombieState["gargantuarOuterArmTextureKey"] =
				gargantuar->GetCurrentOuterArmTextureKey();
			zombieState["gargantuarFootTextureKey"] =
				gargantuar->GetCurrentFootTextureKey();
			zombieState["gargantuarHeldImpVisible"] = anim
				&& anim->GetTrackVisible("Zombie_imp_head")
				&& anim->GetTrackVisible("Zombie_imp_body1")
				&& anim->GetTrackVisible("Zombie_gargantuar_whiterope");
		}
		if (auto* imp = dynamic_cast<ImpZombie*>(z)) {
			if (!thrownImp && imp->GetPhase() == ImpZombie::Phase::THROWN) {
				thrownImp = imp;
			}
			const auto* shadow = imp->GetShadow();
			zombieState["impPhase"] = ImpPhaseName(imp->GetPhase());
			zombieState["impAltitudeOn1000"] = static_cast<int>(std::lround(
				imp->GetThrowAltitude() * 1000.0f));
			zombieState["impVerticalVelocityOn1000"] = static_cast<int>(std::lround(
				imp->GetThrowVerticalVelocity() * 1000.0f));
			zombieState["impHorizontalVelocityOn1000"] = static_cast<int>(std::lround(
				imp->GetThrowHorizontalVelocity() * 1000.0f));
			zombieState["impThrowMovingRight"] = imp->IsThrowMovingRight();
			zombieState["impShadowVisible"] = shadow && shadow->IsVisible();
			const Vector impVisual = imp->GetVisualPosition();
			const Vector impHeadAnchor = imp->GetHeadParticleAnchor();
			const Vector impArmAnchor = imp->GetArmParticleAnchor();
			zombieState["impHeadAnchorFromVisualXOn1000"] = static_cast<int>(
				std::lround((impHeadAnchor.x - impVisual.x) * 1000.0f));
			zombieState["impHeadAnchorFromVisualYOn1000"] = static_cast<int>(
				std::lround((impHeadAnchor.y - impVisual.y) * 1000.0f));
			zombieState["impArmAnchorFromVisualXOn1000"] = static_cast<int>(
				std::lround((impArmAnchor.x - impVisual.x) * 1000.0f));
			zombieState["impArmAnchorFromVisualYOn1000"] = static_cast<int>(
				std::lround((impArmAnchor.y - impVisual.y) * 1000.0f));
		}
		zombieState["drumStacks"] = z->GetDrumInspirationStacks();
		zombieState["drumMove1000"] = static_cast<int>(std::lround(z->GetDrumMoveMultiplier()*1000));
		zombieState["drumBite1000"] = static_cast<int>(std::lround(z->GetDrumBiteMultiplier()*1000));
		zombieState["amberMove1000"] = static_cast<int>(std::lround(z->GetAmberMovementMultiplier()*1000));
		z->SaveDrumInspiration(zombieState);
		if (auto* drummer = dynamic_cast<CrystalDrummerZombie*>(z)) {
			zombieState["drumWindingUp"] = drummer->IsDrumWindingUp();
			zombieState["drumRemainingMs"] = static_cast<int>(std::lround(drummer->GetDrumRemaining()*1000));
			zombieState["drumBeatCount"] = drummer->GetDrumBeatCount();
			zombieState["drumRearArmVisible"] = anim && anim->GetTrackVisible("anim_innerarm2")
				&& anim->GetTrackVisible("anim_innerarm3");
			zombieState["drumFrontArmVisible"] = anim && anim->GetTrackVisible("crystal_drum_arm_lower")
				&& anim->GetTrackVisible("crystal_drum_arm_hand");
			zombieState["drumRearMalletVisible"] = anim && anim->GetTrackFollowerVisible("anim_innerarm2", "crystal_mallet");
			zombieState["drumFrontMalletVisible"] = anim && anim->GetTrackFollowerVisible("crystal_drum_arm_lower", "crystal_mallet");
		}
		if (auto* gilded = dynamic_cast<GildedZamboniZombie*>(z)) {
			zombieState["gildedBoostTextureLoaded"] = ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Particles::PARTICLE_WINDSTREAK, false) != nullptr;
			zombieState["gildedUndamagedMs"] = static_cast<int>(std::lround(
				gilded->GetUndamagedTime() * 1000.0f));
			zombieState["gildedAccelerationStage"] = gilded->GetAccelerationStage();
			zombieState["gildedAccelerationMultiplierPct"] = static_cast<int>(std::lround(
				gilded->GetAccelerationMultiplier() * 100.0f));
		}
		if (dynamic_cast<PoolNormalZombie*>(z)) {
			zombieState["poolWaterTexturesLoaded"] =
				ResourceManager::GetInstance().GetTexture("IMAGE_REANIM_ZOMBIE_WHITEWATER1", false)
				&& ResourceManager::GetInstance().GetTexture("IMAGE_REANIM_ZOMBIE_WHITEWATER2", false)
				&& ResourceManager::GetInstance().GetTexture("IMAGE_REANIM_ZOMBIE_WHITEWATER3", false);
			const Texture* waterTube = ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_ZOMBIE_DUCKYTUBE_INWATER, false);
			zombieState["poolEatingWaterTube"] = waterTube && anim
				&& anim->GetTrackImageOverride("Zombie_duckytube") == waterTube;
			zombieState["poolLegsVisible"] = anim && (
				anim->GetTrackVisible("Zombie_innerleg_upper")
				|| anim->GetTrackVisible("Zombie_innerleg_lower")
				|| anim->GetTrackVisible("Zombie_innerleg_foot")
				|| anim->GetTrackVisible("Zombie_outerleg_upper")
				|| anim->GetTrackVisible("Zombie_outerleg_lower")
				|| anim->GetTrackVisible("Zombie_outerleg_foot"));
		}
		zombieState["waterlineExemptQuads"] = anim ? anim->GetLastRenderProbe().clipExemptQuadCount : 0;
		if (auto* marshal = dynamic_cast<RoofMarshalZombie*>(z)) {
			zombieState["roofMarshalCommandPhase"] = marshal->GetCommandPhaseName();
			zombieState["roofMarshalSummonTimerMs"] = static_cast<int>(std::lround(
				marshal->GetSummonTimer() * 1000.0f));
			zombieState["roofMarshalCommandPoseTimerMs"] = static_cast<int>(std::lround(
				marshal->GetCommandPoseTimer() * 1000.0f));
			zombieState["roofMarshalCommandCount"] = marshal->GetCommandCount();
			zombieState["roofMarshalLastSummonCount"] = marshal->GetLastSummonCount();
			zombieState["roofMarshalLastSummonRowMask"] = marshal->GetLastSummonRowMask();
			zombieState["roofMarshalLastSummonBossRow"] = marshal->GetLastSummonBossRow();
			zombieState["roofMarshalLastSummonDistinctRowCount"] =
				marshal->GetLastSummonDistinctRowCount();
			zombieState["roofMarshalHighThreatPoolUnlocked"] =
				marshal->IsHighThreatPoolUnlocked();
			zombieState["roofMarshalHighThreatRollPercent"] =
				marshal->GetCurrentHighThreatRollPercent();
			zombieState["roofMarshalCurrentSummonCount"] =
				marshal->GetCurrentSummonCount();
			zombieState["roofMarshalCurrentSummonIntervalMs"] = static_cast<int>(
				std::lround(marshal->GetCurrentSummonInterval() * 1000.0f));
			zombieState["roofMarshalLaneSwitchTimerMs"] = static_cast<int>(std::lround(
				marshal->GetLaneSwitchTimer() * 1000.0f));
			zombieState["roofMarshalLaneTransitionRemainingMs"] = static_cast<int>(
				std::lround(marshal->GetLaneTransitionRemaining() * 1000.0f));
			zombieState["roofMarshalLaneVisualOffsetYOn1000"] = static_cast<int>(
				std::lround(marshal->GetLaneVisualOffsetY() * 1000.0f));
			zombieState["roofMarshalLaneSwitchCount"] = marshal->GetLaneSwitchCount();
			zombieState["roofMarshalAssaultCommandCount"] = marshal->GetAssaultCommandCount();
			zombieState["roofMarshalLastAssaultRow"] = marshal->GetLastAssaultRow();
			zombieState["roofMarshalLastAssaultAffectedCount"] =
				marshal->GetLastAssaultAffectedCount();
			zombieState["roofMarshalAtLastAssaultRow"] =
				marshal->GetLastAssaultRow() >= 0
				&& marshal->mRow == marshal->GetLastAssaultRow();
			zombieState["roofMarshalButterImmunityTimerMs"] = static_cast<int>(
				std::lround(marshal->GetButterImmunityTimer() * 1000.0f));
			zombieState["roofMarshalWalkingPhase"] = marshal->IsWalkingPhase();
			zombieState["roofMarshalLastSummonAvoidedCurrentRow"] =
				marshal->GetLastSummonBossRow() < 0
				|| (marshal->GetLastSummonRowMask()
					& (1 << marshal->GetLastSummonBossRow())) == 0;
			zombieState["roofMarshalLastSummonedTypes"] = nlohmann::json::array();
			bool allAllowed = true;
			int highThreatCount = 0;
			const auto& summonedTypes = marshal->GetLastSummonedTypes();
			for (int i = 0; i < marshal->GetLastSummonCount(); ++i) {
				const ZombieType type = summonedTypes[static_cast<std::size_t>(i)];
				zombieState["roofMarshalLastSummonedTypes"].push_back(ZombieTypeName(type));
				allAllowed = allAllowed && RoofMarshalZombie::IsAllowedSummonType(type);
				if (RoofMarshalZombie::IsHighThreatSummonType(type)) ++highThreatCount;
			}
			zombieState["roofMarshalLastSummonAllAllowed"] = allAllowed;
			zombieState["roofMarshalLastSummonHighThreatCount"] = highThreatCount;
			out["roofMarshal"] = zombieState;
		}
		if (auto* bobsled = dynamic_cast<BobsledTeamZombie*>(z)) {
			++bobsledTeamZombieCount;
			bobsledMinX = std::min(bobsledMinX, pos.x);
			bobsledMaxX = std::max(bobsledMaxX, pos.x);
			if (z->mRow >= 0 && z->mRow < board->mRows) {
				bobsledRowMask |= 1 << z->mRow;
			}
			const char* phase = "RIDING";
			switch (bobsled->GetBobsledPhase()) {
			case BobsledTeamZombie::Phase::RIDING:
				++bobsledRidingCount;
				phase = "RIDING";
				break;
			case BobsledTeamZombie::Phase::LANDING:
				++bobsledLandingCount;
				phase = "LANDING";
				break;
			case BobsledTeamZombie::Phase::WALKING:
				++bobsledWalkingCount;
				phase = "WALKING";
				break;
			}
			zombieState["bobsledRole"] = bobsled->GetBobsledRole()
				== BobsledTeamZombie::Role::LEADER ? "LEADER" : "FOLLOWER";
			zombieState["bobsledPhase"] = phase;
			zombieState["bobsledSlot"] = bobsled->GetBobsledSlot();
			zombieState["bobsledLeaderID"] = bobsled->GetBobsledLeaderID();
			zombieState["bobsledLiveMemberCount"] = bobsled->GetLiveTeamMemberCount();
			zombieState["bobsledScatterContained"] = bobsled->WasScatterContained();
			zombieState["bobsledLandingMs"] = static_cast<int>(std::lround(
				bobsled->GetLandingTimeRemaining() * 1000.0f));
			zombieState["bobsledMemberIDs"] = bobsled->GetBobsledMemberIDs();
			zombieState["bobsledDetachedArmVisible"] = anim
				&& (anim->GetTrackVisible("Zombie_outerarm_lower")
					|| anim->GetTrackVisible("Zombie_outerarm_hand")
					|| anim->GetTrackVisible("Zombie_outerarm_lowereating")
					|| anim->GetTrackVisible("Zombie_outerarm_handeating"));
			zombieState["bobsledShadowOffsetYInt"] = z->GetShadow()
				? static_cast<int>(std::lround(z->GetShadow()->GetOffset().y)) : 0;
			if (const ColliderComponent* collider = z->GetColliderComponent()) {
				const SDL_FRect bounds = collider->GetBoundingBox();
				zombieState["bobsledColliderWidthInt"] =
					static_cast<int>(std::lround(bounds.w));
				zombieState["bobsledColliderHeightInt"] =
					static_cast<int>(std::lround(bounds.h));
			}
			out["bobsledTeam"].push_back(zombieState);
		}
		if (auto* engineer = dynamic_cast<IceWallEngineerZombie*>(z)) {
			const char* phase = "MOVING";
			switch (engineer->GetConstructionPhase()) {
			case IceWallEngineerZombie::ConstructionPhase::MOVING:
				break;
			case IceWallEngineerZombie::ConstructionPhase::BUILDING:
				phase = "BUILDING";
				break;
			case IceWallEngineerZombie::ConstructionPhase::COMPLETED:
				phase = "COMPLETED";
				break;
			}
			zombieState["constructionPhase"] = phase;
			zombieState["constructionRemainingMs"] = static_cast<int>(std::lround(
				engineer->GetConstructionRemaining() * 1000.0f));
			zombieState["buildWallCenterXInt"] = static_cast<int>(std::lround(
				engineer->GetBuildWallCenterX()));
			zombieState["constructionUsed"] = engineer->HasUsedConstruction();
			zombieState["interruptibleSpecialRemainingMs"] = static_cast<int>(std::lround(
				engineer->GetInterruptibleSpecialActionRemaining() * 1000.0f));
			if (const ColliderComponent* collider = engineer->GetColliderComponent();
				collider && board->GetFrozenColumnCount() > 0) {
				const SDL_FRect bounds = collider->GetBoundingBox();
				const float battlefieldRightX = CELL_INITALIZE_POS_X
					+ static_cast<float>(board->mColumns) * CELL_COLLIDER_SIZE_X;
				const float frontierX = board->GetCellCenterPosition(
					engineer->mRow, board->GetFirstFrozenColumn()).x
					- CELL_COLLIDER_SIZE_X * 0.5f;
				zombieState["fullyEnteredBattlefield"] =
					bounds.x + bounds.w <= battlefieldRightX;
				zombieState["frontEdgeToFrostFrontierInt"] =
					static_cast<int>(std::lround(bounds.x - frontierX));
			}
		}
		if (auto* drill = dynamic_cast<IceCrackDrillZombie*>(z)) {
			const char* phase = "MOVING";
			switch (drill->GetDrillPhase()) {
			case IceCrackDrillZombie::DrillPhase::MOVING:
				break;
			case IceCrackDrillZombie::DrillPhase::CHARGING:
				phase = "CHARGING";
				break;
			case IceCrackDrillZombie::DrillPhase::SPENT:
				phase = "SPENT";
				break;
			}
			zombieState["drillPhase"] = phase;
			zombieState["drillChargeRemainingMs"] = static_cast<int>(std::lround(
				drill->GetChargeRemaining() * 1000.0f));
			zombieState["drillUsed"] = drill->HasUsedDrill();
			zombieState["drillRigAnimatorReady"] = drill->HasDrillRigAnimator();
			zombieState["drillRigVisible"] = drill->IsDrillRigVisible();
			zombieState["interruptibleSpecialRemainingMs"] = static_cast<int>(std::lround(
				drill->GetInterruptibleSpecialActionRemaining() * 1000.0f));
		}
		zombieState["mineFogProtection1000"] = static_cast<int>(std::lround(board->GetMineFogProtection(z)*1000));
		zombieState["prismMarkRemainingMs"] = static_cast<int>(std::lround(z->GetPrismMarkRemaining()*1000));
		if (auto* thief = dynamic_cast<SunThiefZombie*>(z)) {
			const char* phases[] = {"READY","WINDUP","COOLDOWN","RETREAT","DISABLED"};
			const auto record = board->GetSunTheftRecord(z->mZombieID);
			zombieState["theftPhase"] = phases[static_cast<int>(thief->GetTheftPhase())];
			zombieState["theftRemainingMs"] = static_cast<int>(std::lround(thief->GetTheftRemaining()*1000));
			zombieState["theftStolen"] = record.stolen;
			zombieState["theftCarried"] = record.carried;
			zombieState["theftDisabled"] = record.disabled;
			zombieState["theftEquipmentVisible"] = anim && anim->GetTrackFollowerVisible("Zombie_body","sun_tank")
				&& anim->GetTrackFollowerVisible("Zombie_body","sun_apron")
				&& anim->GetTrackFollowerVisible("anim_innerarm2","sun_nozzle")
				&& anim->GetTrackFollowerVisible("anim_innerarm2","sun_hose");
		}
		if (auto* miner = dynamic_cast<CrystalHornMinerZombie*>(z)) {
			const char* names[] = {"READY","WINDUP","CHARGING","COOLDOWN"};
			zombieState["chargePhase"] = names[static_cast<int>(miner->GetChargePhase())];
			zombieState["chargeRemainingMs"] = static_cast<int>(std::lround(miner->GetChargeRemaining()*1000));
			zombieState["chargeTravelled1000"] = static_cast<int>(std::lround(miner->GetChargeTravelled()*1000));
			zombieState["crystalHelmetVisible"] = anim && anim->GetTrackFollowerVisible("anim_head1","crystal_horn");
			zombieState["crystalHelmetGlowing"] = anim
				&& anim->GetTrackFollowerGlowEffectEnabled("anim_head1", "crystal_horn");
		}
		if (auto* excavator = dynamic_cast<ExcavatorZombie*>(z)) {
			const char* names[] = {"READY","APPROACHING","DRILLING","RETRY","SPENT","DISABLED"};
			zombieState["excavatorPhase"] = names[static_cast<int>(excavator->GetExcavatorPhase())];
			zombieState["excavatorWall"] = excavator->GetWall();
			zombieState["excavatorCandidates"] = excavator->mLastDecision.candidates;
			zombieState["excavatorGain"] = static_cast<int>(std::lround(excavator->mLastDecision.gain));
			zombieState["excavatorBaseline"] = static_cast<int>(std::lround(excavator->mLastDecision.baseline));
			zombieState["excavatorDecisionMicros"] = excavator->mDecisionMicros;
			zombieState["excavatorStand"] = excavator->GetStand();
			zombieState["excavatorToolVisible"] = anim && anim->GetTrackFollowerVisible("anim_innerarm2","excavator_drill");
			zombieState["excavatorHatVisible"] = anim && anim->GetTrackFollowerVisible("anim_head1","excavator_hat");
			zombieState["excavatorWorkMs"] = static_cast<int>(std::lround(excavator->GetWorkRemaining()*1000));
			zombieState["excavatorRetryMs"] = static_cast<int>(std::lround(excavator->GetRetryRemaining()*1000));
		}
		if (auto* jammer = dynamic_cast<WeatherJammerZombie*>(z)) {
			const char* phase = "READY";
			switch (jammer->GetJammerPhase()) {
			case WeatherJammerZombie::JammerPhase::READY:
				break;
			case WeatherJammerZombie::JammerPhase::CHANNELING:
				phase = "CHANNELING";
				break;
			case WeatherJammerZombie::JammerPhase::REBOOTING:
				phase = "REBOOTING";
				break;
			case WeatherJammerZombie::JammerPhase::SPENT:
				phase = "SPENT";
				break;
			}
			zombieState["jammerPhase"] = phase;
			zombieState["jammerChannelRemainingMs"] = static_cast<int>(std::lround(
				jammer->GetChannelRemaining() * 1000.0f));
			zombieState["jammerRebootRemainingMs"] = static_cast<int>(std::lround(
				jammer->GetRebootRemaining() * 1000.0f));
			zombieState["jammerCommittedDisruptionMask"] =
				jammer->GetCommittedDisruptionMask();
			zombieState["jammerPackAnimatorReady"] = jammer->HasPackAnimator();
			zombieState["jammerTerminalAnimatorReady"] = jammer->HasTerminalAnimator();
			zombieState["interruptibleSpecialRemainingMs"] = static_cast<int>(std::lround(
				jammer->GetInterruptibleSpecialActionRemaining() * 1000.0f));
		}
		if (auto* executioner = dynamic_cast<IceStatueExecutionerZombie*>(z)) {
			const char* phase = "READY";
			switch (executioner->GetExecutionPhase()) {
			case IceStatueExecutionerZombie::ExecutionPhase::READY:
				break;
			case IceStatueExecutionerZombie::ExecutionPhase::EXECUTING:
				phase = "EXECUTING";
				break;
			case IceStatueExecutionerZombie::ExecutionPhase::SPENT:
				phase = "SPENT";
				break;
			}
			zombieState["executionPhase"] = phase;
			zombieState["executionTargetPlantID"] =
				executioner->GetExecutionTargetPlantID();
			zombieState["executionProgress"] = executioner->GetExecutionProgress();
			zombieState["executionRequiredStrikes"] =
				executioner->GetCurrentRequiredStrikeCount();
			zombieState["executionUsed"] = executioner->HasUsedExecution();
			const char* targetingMode = "NONE";
			switch (executioner->GetTargetingMode()) {
			case IceStatueExecutionerZombie::TargetingMode::NONE:
				break;
			case IceStatueExecutionerZombie::TargetingMode::MONTE_CARLO:
				targetingMode = "MONTE_CARLO";
				break;
			case IceStatueExecutionerZombie::TargetingMode::STRATEGIC_FALLBACK:
				targetingMode = "STRATEGIC_FALLBACK";
				break;
			}
			zombieState["executionTargetingMode"] = targetingMode;
			zombieState["executionMonteCarloRollouts"] =
				executioner->GetTargetingRolloutCount();
			zombieState["executionMonteCarloCandidates"] =
				executioner->GetTargetingCandidateCount();
			zombieState["executionMonteCarloZombies"] =
				executioner->GetTargetingZombieCount();
			zombieState["executionMonteCarloBestScoreOn100"] = static_cast<int>(
				std::lround(executioner->GetTargetingBestScore() * 100.0f));
			zombieState["executionHelmetStage"] = static_cast<int>(
				executioner->GetHelmetStage());
			zombieState["executionHelmetFollowerVisible"] =
				executioner->HasHelmetFollower();
			zombieState["executionHelmetFollowerInheritsOverlay"] =
				executioner->DoesHelmetFollowerInheritOverlayEffect();
			zombieState["executionHelmetFollowerGlowing"] =
				executioner->IsHelmetFollowerGlowing();
			const float remaining = executioner->GetInterruptibleSpecialActionRemaining();
			zombieState["interruptibleSpecialRemainingMs"] = remaining < 0.0f
				? -1 : (remaining >= 100000.0f ? std::numeric_limits<int>::max()
					: static_cast<int>(std::lround(remaining * 1000.0f)));
		}
		// 专项脚本中的异品种靶子可按语义类型稳定取证；同品种多只时仍使用 zombies 全量数组。
		out["zombiesByType"][ZombieTypeName(z->mZombieType)] = zombieState;
		out["zombies"].push_back(std::move(zombieState));
	}
	if (releasedGargantuar && thrownImp
		&& releasedGargantuar->mRow == thrownImp->mRow) {
		const Vector heldAnchor = releasedGargantuar->GetHeldImpBodyRenderAnchor();
		const Vector thrownAnchor = thrownImp->GetThrowBodyRenderAnchor();
		out["gargantuarImpReleaseBodyAnchorDxOn1000"] = static_cast<int>(std::lround(
			(thrownAnchor.x - heldAnchor.x) * 1000.0f));
		out["gargantuarImpReleaseBodyAnchorDyOn1000"] = static_cast<int>(std::lround(
			(thrownAnchor.y - heldAnchor.y) * 1000.0f));
	}
	out["zombieCount"] = static_cast<int>(out["zombies"].size());
	out["bobsledTeamZombieCount"] = bobsledTeamZombieCount;
	out["bobsledRidingCount"] = bobsledRidingCount;
	out["bobsledLandingCount"] = bobsledLandingCount;
	out["bobsledWalkingCount"] = bobsledWalkingCount;
	out["bobsledRowMask"] = bobsledRowMask;
	out["bobsledXSpanOn1000"] = bobsledTeamZombieCount > 0
		? static_cast<int>(std::lround((bobsledMaxX - bobsledMinX) * 1000.0f)) : 0;
	out["groundRifts"] = nlohmann::json::array();
	for (GroundRift* rift : board->GetGroundRifts()) {
		if (!rift || !rift->IsActive()) continue;
		out["groundRifts"].push_back({
			{ "row", rift->GetRow() },
			{ "frontXInt", static_cast<int>(std::lround(rift->GetFrontX())) },
			{ "nextColumn", rift->GetNextColumn() },
			{ "downstreamDamageMultiplierPct", static_cast<int>(std::lround(
				rift->GetDownstreamDamageMultiplier() * 100.0f)) },
		});
	}
	out["groundRiftCount"] = static_cast<int>(out["groundRifts"].size());
	int bobsledDistinctRowCount = 0;
	for (int mask = bobsledRowMask; mask != 0; mask >>= 1) {
		bobsledDistinctRowCount += mask & 1;
	}
	out["bobsledDistinctRowCount"] = bobsledDistinctRowCount;
	out["healerZombieCount"] = healerZombieCount;
	out["healerWave3Count"] = healerWave3Count;
	int healerRowIndexVisibleCount = 0;
	for (int row = 0; row < board->mRows; ++row) {
		board->mEntityRegistry.ForEachZombieInRow(row, [&](Zombie* zombie) {
			if (zombie && zombie->mZombieType == ZombieType::ZOMBIE_HEALER) {
				++healerRowIndexVisibleCount;
			}
		});
	}
	out["healerRowIndexVisibleCount"] = healerRowIndexVisibleCount;
	out["healers"] = nlohmann::json::array();
	std::vector<int> healerIDs = board->mEntityRegistry.GetAllZombieIDs();
	std::sort(healerIDs.begin(), healerIDs.end());
	for (const int id : healerIDs) {
		auto* healer = dynamic_cast<HealerZombie*>(
			board->mEntityRegistry.GetZombie(id));
		if (!healer || !healer->IsActive()) continue;
		out["healers"].push_back({
			{ "id", id },
			{ "row", healer->mRow },
			{ "spawnWave", healer->mSpawnWave },
			{ "state", HealerTreatmentStateName(healer->GetTreatmentState()) },
			{ "focusedTargetID", healer->GetFocusedTargetID() },
			{ "strategicWaitMs", static_cast<int>(std::lround(
				healer->GetStrategicWaitElapsed() * 1000.0f)) },
			{ "decisionMode", HealerDecisionModeName(healer->GetLastDecisionMode()) },
			{ "decisionAction", HealerDecisionActionName(healer->GetLastDecisionAction()) },
			{ "disabled", healer->IsHealingPermanentlyDisabled() },
			{ "gearTextureKey", healer->GetTreatmentGearTextureKey() },
		});
	}
	out["jackZombieCount"] = jackZombieCount;
	out["eliteJackZombieCount"] = eliteJackZombieCount;
	out["zamboniCount"] = zamboniCount;
	out["zamboniRowMask"] = zamboniRowMask;
	int zamboniDistinctRowCount = 0;
	for (int row = 0; row < board->mRows; ++row) {
		if ((zamboniRowMask & (1 << row)) != 0) ++zamboniDistinctRowCount;
	}
	out["zamboniDistinctRowCount"] = zamboniDistinctRowCount;
	out["gildedZamboniCount"] = gildedZamboniCount;
	out["diggerZombieCount"] = diggerZombieCount;
	out["eliteDiggerZombieCount"] = eliteDiggerZombieCount;
	out["snowBurrowZombieCount"] = snowBurrowZombieCount;
	out["normalZombieCount"] = normalZombieCount;
	out["adaptiveHelmetZombieCount"] = adaptiveHelmetZombieCount;
	out["thermalSniperZombieCount"] = thermalSniperZombieCount;
	out["auroraPriestZombieCount"] = auroraPriestZombieCount;
	out["polarClockmakerZombieCount"] = polarClockmakerZombieCount;
	out["adaptedHelmetZombieCount"] = adaptedHelmetZombieCount;
	out["elitePogoZombieCount"] = elitePogoZombieCount;
	out["eliteLadderZombieCount"] = eliteLadderZombieCount;
	out["eliteCatapultZombieCount"] = eliteCatapultZombieCount;
	out["gargantuarZombieCount"] = gargantuarZombieCount;
	out["redEyeGargantuarZombieCount"] = redEyeGargantuarZombieCount;
	out["redEyeGargantuarWeight"] = GameDataManager::GetInstance().GetZombieWeight(
		ZombieType::ZOMBIE_REDEYE_GARGANTUAR);
	out["impZombieCount"] = impZombieCount;
	out["roofMarshalZombieCount"] = roofMarshalZombieCount;
	out["roofMarshalAssaultBoostedZombieCount"] = roofMarshalAssaultBoostedZombieCount;
	out["roofMarshalAssaultBoostedRowMask"] = roofMarshalAssaultBoostedRowMask;
	out["roofMarshalAssaultFlagAnimatorCount"] = roofMarshalAssaultFlagAnimatorCount;
	out["roofMarshalAssaultFlagVisibleCount"] = roofMarshalAssaultFlagVisibleCount;
	int roofMarshalAssaultBoostedDistinctRowCount = 0;
	for (int mask = roofMarshalAssaultBoostedRowMask; mask != 0; mask >>= 1) {
		roofMarshalAssaultBoostedDistinctRowCount += mask & 1;
	}
	out["roofMarshalAssaultBoostedDistinctRowCount"] =
		roofMarshalAssaultBoostedDistinctRowCount;
	out["roofMarshalAssaultMoveMultiplierPctMax"] = roofMarshalAssaultMoveMultiplierPctMax;
	out["roofMarshalAssaultBiteMultiplierPctMax"] = roofMarshalAssaultBiteMultiplierPctMax;
	out["roofMarshalSummonWhitelist"] = nlohmann::json::array();
	for (int i = 0; i < static_cast<int>(ZombieType::NUM_ZOMBIE_TYPES); ++i) {
		const auto type = static_cast<ZombieType>(i);
		if (RoofMarshalZombie::IsAllowedSummonType(type)) {
			out["roofMarshalSummonWhitelist"].push_back(ZombieTypeName(type));
		}
	}
	out["roofMarshalSummonWhitelistCount"] =
		static_cast<int>(out["roofMarshalSummonWhitelist"].size());
	out["roofMarshalAllowsNormal"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_NORMAL);
	out["roofMarshalAllowsGargantuar"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_GARGANTUAR);
	out["roofMarshalAllowsEliteDancer"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_ELITE_DANCER);
	out["roofMarshalAllowsElitePolevaulter"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_ELITE_POLEVAULTER);
	out["roofMarshalAllowsEliteJack"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_ELITE_JACK_IN_THE_BOX);
	out["roofMarshalAllowsEliteDigger"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_ELITE_DIGGER);
	out["roofMarshalAllowsElitePogo"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_ELITE_POGO);
	out["roofMarshalAllowsEliteLadder"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_ELITE_LADDER);
	out["roofMarshalAllowsEliteCatapult"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_ELITE_CATAPULT);
	out["roofMarshalAllowsRedEyeGargantuar"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_REDEYE_GARGANTUAR);
	out["roofMarshalAllowsPoolNormal"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_POOL_NORMAL);
	out["roofMarshalAllowsSelf"] = RoofMarshalZombie::IsAllowedSummonType(
		ZombieType::ZOMBIE_ROOF_MARSHAL);
	out["poolRowZombieCount"] = poolRowZombieCount;
	out["earlyWavePoolZombieCount"] = earlyWavePoolZombieCount;
	out["zombieBodyHealthTotal"] = zombieBodyHealthTotal;
	out["zombieShieldHealthTotal"] = zombieShieldHealthTotal;
	out["slowedZombieCount"] = slowedZombieCount;
	out["toxicZombieCount"] = toxicZombieCount;
	out["fireResistantZombieCount"] = fireResistantZombieCount;

	out["plants"] = nlohmann::json::array();
	out["topPlantsByCell"] = nlohmann::json::object();
	out["underPlantsByCell"] = nlohmann::json::object();
	out["normalPlantsByCell"] = nlohmann::json::object();
	out["pumpkinPlantsByCell"] = nlohmann::json::object();
	out["overlayPlantsByCell"] = nlohmann::json::object();
	out["flowerPotsByCell"] = nlohmann::json::object();
	out["scaredyShroomsByCell"] = nlohmann::json::object();
	out["meltSnowPultsByCell"] = nlohmann::json::object();
	out["frostMinesByCell"] = nlohmann::json::object();
	out["alarmBellFlowersByCell"] = nlohmann::json::object();
	out["furnaceCoreFlowersByCell"] = nlohmann::json::object();
	out["listeningGrassesByCell"] = nlohmann::json::object();
	int repeatingShootingHeadCount = 0;
	for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
		Plant* p = board->mEntityRegistry.GetPlant(id);
		if (!p) continue;
		const Vector plantPosition = p->GetPosition();
		const Vector plantVisualPosition = p->GetVisualPosition();
		const Vector plantVisualAnchor = p->GetVisualAnchorPosition();
		const Vector sleepIndicatorPosition = p->GetSleepIndicatorPosition();
		const Vector cellCenter = board->GetCellCenterPosition(p->mRow, p->mColumn);
		nlohmann::json plantState = {
			{ "id", id },
			{ "type", PlantTypeName(p->mPlantType) },
			{ "placementType", PlantTypeName(p->GetPlacementType()) },
			{ "imitated", p->IsImitated() },
			{ "row", p->mRow }, { "col", p->mColumn },
			{ "renderOrder", p->GetRenderOrder() },
			{ "renderLayer", static_cast<int>(p->GetLayer()) },
			{ "health", p->mPlantHealth }, { "maxHealth", p->mPlantMaxHealth },
            { "fertilityRateMilli", static_cast<int>(std::lround(board->GetPlantFertilityMultiplier(p) * 1000)) },
            { "watersideHazard", board->GetWatersidePlantHazard(p) },
            { "watersideElapsedMs", static_cast<int>(std::lround(p->GetWatersideHazardElapsed() * 1000)) },
            { "watersideRemainingMs", static_cast<int>(std::lround(p->GetWatersideHazardRemaining() * 1000)) },
            { "attackRateMilli", static_cast<int>(std::lround(p->GetAttackSpeedMultiplier() * 1000)) },
			{ "unyieldingRootsSpent", p->HasSpentUnyieldingRoots() },
			{ "unyieldingRootsTimerMs", static_cast<int>(std::lround(
				p->GetUnyieldingRootsTimeRemaining() * 1000.0f)) },
			{ "eaterCount", p->mEaterCount },
			{ "canBeEaten", p->CanBeEaten() },
			{ "canBeRelocated", p->CanBeRelocated() },
			{ "sleeping", p->GetSleepState() },
			{ "sleepIndicatorVisible", p->HasSleepIndicator() },
			{ "sleepIndicatorOffsetXOn1000", static_cast<int>(std::lround(
				(sleepIndicatorPosition.x - plantVisualAnchor.x) * 1000.0f)) },
			{ "sleepIndicatorOffsetYOn1000", static_cast<int>(std::lround(
				(sleepIndicatorPosition.y - plantVisualAnchor.y) * 1000.0f)) },
			{ "wakeUpTimeMs", static_cast<int>(std::lround(
				p->GetWakeUpTimeRemaining() * 1000.0f)) },
			{ "squished", p->IsSquished() },
			{ "squishTimeMs", static_cast<int>(p->GetSquishTimeRemaining() * 1000.0f + 0.5f) },
			{ "track", p->GetCurrentTrackName() },
			{ "animFrame", p->GetCurrentFrame() },
			{ "animPlaying", p->IsAnimationPlaying() },
			{ "animPlayState", PlayStateName(p->GetPlayingState()) },
			{ "animTargetTrack", p->GetTargetTrack() },
			{ "animTargetTrackBlendMs", static_cast<int>(std::lround(
				p->GetTargetTrackBlendTime() * 1000.0f)) },
			{ "alphaPct", static_cast<int>(p->GetAlpha() * 100.0f + 0.5f) },
			{ "renderScaleYPct",
				static_cast<int>(p->GetSquishRenderScaleY() * 100.0f + 0.5f) },
			{ "logicalX", plantPosition.x },
			{ "logicalY", plantPosition.y },
			{ "visualX", plantVisualPosition.x },
			{ "visualY", plantVisualPosition.y },
			{ "visualAnchorX", plantVisualAnchor.x },
			{ "visualAnchorY", plantVisualAnchor.y },
			{ "visualOffsetXOn1000", static_cast<int>(std::lround(
				(plantVisualAnchor.x - plantPosition.x) * 1000.0f)) },
			{ "visualOffsetYOn1000", static_cast<int>(std::lround(
				(plantVisualAnchor.y - plantPosition.y) * 1000.0f)) },
			{ "roofVisualPathErrorOn1000", static_cast<int>(std::lround((
				plantVisualAnchor.x - plantPosition.x
				+ 4.0f * (plantVisualAnchor.y - plantPosition.y)) * 1000.0f)) },
			{ "terrainXOffsetOn1000", static_cast<int>(std::lround(
				(plantPosition.x - cellCenter.x) * 1000.0f)) },
			{ "terrainYOffsetOn1000", static_cast<int>(std::lround(
				(plantPosition.y - cellCenter.y) * 1000.0f)) },
			{ "hasShadow", p->GetShadow() != nullptr },
			{ "sunProductionMultiplierPct", static_cast<int>(std::lround(
				board->GetPlanternSunProductionMultiplier(p) * 100.0f)) },
			{ "roofRunoffPaused", board->IsPlantPausedByRoofRunoff(p) },
			{ "shutdown", p->IsShutdown() },
			{ "shutdownTimerMs", static_cast<int>(std::lround(
				p->GetShutdownTimeRemaining() * 1000.0f)) },
			{ "iceSealed", p->IsIceSealed() },
			{ "iceSealOwnerZombieID", p->GetIceSealOwnerZombieID() },
			{ "colliderEnabled", p->GetColliderComponent()
				&& p->GetColliderComponent()->mEnabled },
			{ "bungeeState", PlantBungeeStateName(p->GetBungeeState()) },
			{ "bungeeOwnerZombieID", p->GetBungeeOwnerZombieID() },
			{ "canBeTargetedByBungee", p->CanBeTargetedByBungee() },
			{ "footprintCellCount", static_cast<int>(
				GetPlantFootprint(p->GetPlacementType()).count) },
			{ "airborneDefenseState",
				AirborneDefenseStateName(p->GetAirborneDefenseState()) },
			{ "airborneDefenseActivationMs", static_cast<int>(std::lround(
				p->GetAirborneDefenseActivationTime() * 1000.0f)) },
			{ "roofSupport", p->IsRoofSupportPlant() },
			{ "nightRoofChargeZombieDamageMultiplierOn1000",
				static_cast<int>(std::lround(
					p->GetNightRoofChargeZombieDamageMultiplier() * 1000.0f)) },
			{ "winterGroundAnchorReady", p->IsWinterGroundAnchorReady() },
			{ "winterGroundAnchorSpent", p->HasSpentWinterGroundAnchor() },
		};
		if (const auto* cherry = dynamic_cast<const CherryBomb*>(p))
			plantState["instantBlastRemainingMs"] = static_cast<int>(std::lround(cherry->GetExplosionTimeRemaining()*1000));
		if (const auto* jalapeno = dynamic_cast<const Jalapeno*>(p))
			plantState["instantBlastRemainingMs"] = static_cast<int>(std::lround(jalapeno->GetExplosionTimeRemaining()*1000));
        plantState["floodSlowMs"]=static_cast<int>(std::round(p->GetFloodSlowRemaining()*1000));
        plantState["attackMultiplierMilli"]=static_cast<int>(std::round(p->GetAttackSpeedMultiplier()*1000));
        if(auto* bamboo=dynamic_cast<RainBamboo*>(p)) {
            plantState["bambooChargeMilli"]=static_cast<int>(std::round(bamboo->GetCharge()*1000));
            plantState["bambooShots"]=bamboo->GetShotCount();
            plantState["bambooResourcesReady"]=ResourceManager::GetInstance().HasReanimation("RainBamboo")
                && ResourceManager::GetInstance().GetTexture("IMAGE_RAINBAMBOO",false)
                && ResourceManager::GetInstance().GetTexture("IMAGE_RAIN_BAMBOO_DART",false);
        }
        plantState["sludgeRemainingMs"] = static_cast<int>(std::lround(p->GetSludgeRemaining()*1000));
        plantState["sludgeMultiplierOn1000"] = static_cast<int>(std::lround(p->GetSludgeActionMultiplier()*1000));
        if (const auto* thorn = dynamic_cast<const ThornLily*>(p)) {
            plantState["thornStrikes"] = thorn->GetStrikeCount();
            plantState["thornRemainingMs"] = static_cast<int>(std::lround(thorn->GetAttackRemaining()*1000));
        }
        if (const auto* lotusPult = dynamic_cast<const LotusPult*>(p))
            plantState["lotusWaterForm"] = lotusPult->IsWaterForm();
        if (const auto* lotus = dynamic_cast<const AnchorLotus*>(p)) {
            plantState["anchorCooldownMs"] = static_cast<int>(std::lround(lotus->GetRootCooldown()*1000));
            plantState["anchorTargetID"] = lotus->GetRootTargetID();
            plantState["anchorCount"] = lotus->GetRootCount();
            plantState["anchorResourcesReady"] = ResourceManager::GetInstance().HasReanimation("AnchorLotus")
                && ResourceManager::GetInstance().GetTexture("IMAGE_ANCHORLOTUS", false)
                && ResourceManager::GetInstance().GetTexture("IMAGE_ANCHORLOTUS_BODY", false)
                && ResourceManager::GetInstance().GetTexture("IMAGE_ANCHORLOTUS_ROOTS", false);
        }
        if(auto* cotton=dynamic_cast<MendingCotton*>(p)) {
            plantState["cottonHeals"]=cotton->GetHealCount();
            plantState["cottonTargetID"]=cotton->GetLastHealedID();
            plantState["cottonRemainingMs"]=static_cast<int>(std::lround(cotton->GetHealRemaining()*1000));
            plantState["cottonResourcesReady"]=ResourceManager::GetInstance().HasReanimation("MendingCotton")
                && ResourceManager::GetInstance().GetTexture("IMAGE_MENDINGCOTTON",false);
        }
		if (const auto animator = p->GetAnimatorInternal()) {
			const AnimatorRenderProbe& probe = animator->GetLastRenderProbe();
			plantState["renderProbeReady"] = probe.hasGeometry;
			if (probe.hasGeometry) {
				const float centerX = (probe.minX + probe.maxX) * 0.5f;
				const float centerY = (probe.minY + probe.maxY) * 0.5f;
				plantState["renderBoundsCenterFromLogicalXInt"] =
					static_cast<int>(std::lround(centerX - plantPosition.x));
				plantState["renderBoundsCenterFromLogicalYInt"] =
					static_cast<int>(std::lround(centerY - plantPosition.y));
				plantState["renderBoundsBottomFromLogicalYInt"] =
					static_cast<int>(std::lround(probe.maxY - plantPosition.y));
				plantState["renderBoundsWidthInt"] = static_cast<int>(
					std::lround(probe.maxX - probe.minX));
				plantState["renderBoundsHeightInt"] = static_cast<int>(
					std::lround(probe.maxY - probe.minY));
			}
		}
		if (p->IsRoofSupportPlant()) {
			Plant* normal = board->GetNormalPlantAt(p->mRow, p->mColumn);
			plantState["protectsNormalFromNightRoofCharge"] = normal
				&& p->ProtectsSupportedPlantFromNightRoofCharge(normal);
			plantState["protectsNormalFromNightRoofHijacker"] = normal
				&& p->ProtectsSupportedPlantFromNightRoofHijacker(normal);
		}
		if (const auto* shadow = p->GetShadow()) {
			plantState["shadowOffsetXInt"] = static_cast<int>(std::lround(
				shadow->GetOffset().x));
			plantState["shadowOffsetYInt"] = static_cast<int>(std::lround(
				shadow->GetOffset().y));
			const auto animator = p->GetAnimatorInternal();
			const AnimatorRenderProbe* renderProbe =
				animator ? &animator->GetLastRenderProbe() : nullptr;
			// 与同一绘制帧的 Animator 实际 base 对比，避免截图完成后的下一逻辑帧
			// 已推进水面正弦相位，令重新计算的当前锚点产生亚像素时序差。
			const Vector actualCenter = shadow->GetLastDrawCenter();
			const bool probeReady = shadow->IsLastDrawReady()
				&& renderProbe && renderProbe->hasGeometry;
			const Vector expectedCenter = probeReady
				? Vector(renderProbe->baseX, renderProbe->baseY)
					- p->GetStaticVisualOffset() + shadow->GetOffset()
				: Vector::zero();
			plantState["shadowRenderProbeReady"] = probeReady;
			plantState["shadowCenterXOn1000"] =
				static_cast<int>(std::lround(actualCenter.x * 1000.0f));
			plantState["shadowCenterYOn1000"] =
				static_cast<int>(std::lround(actualCenter.y * 1000.0f));
			plantState["shadowFollowsVisualAnchor"] = probeReady
				&& std::abs(actualCenter.x - expectedCenter.x) < 0.01f
				&& std::abs(actualCenter.y - expectedCenter.y) < 0.01f;
		}

		if (auto* shooter = dynamic_cast<Shooter*>(p)) {
			if (const auto* flower=dynamic_cast<const ThunderFlower*>(p)) {
				const auto timing=flower->GetAttackForecast();
				plantState["thunderForecast"]={{"cooldownRemaining",timing.cooldownRemaining},
					{"checkRemaining",timing.checkRemaining},{"pendingRemaining",timing.pendingRemaining},{"sampledRate",timing.sampledRate}};
			}
			if (p->mPlantType==PlantType::PLANT_THUNDERFLOWER) plantState["thunderResourcesReady"] =
				ResourceManager::GetInstance().HasReanimation("ThunderFlower")
				&& ResourceManager::GetInstance().GetTexture("IMAGE_THUNDERFLOWER",false)
				&& ResourceManager::GetInstance().GetTexture("IMAGE_THUNDER_SEED",false);
			if (const Animator* head = shooter->GetHeadAnimator()) {
				plantState["headTrack"] = head->GetCurrentTrackName();
				plantState["headAnimPlaying"] = head->IsPlaying();
				plantState["headAnimFrame"] = head->GetCurrentFrame();
				plantState["headAnimPlayState"] = PlayStateName(head->GetPlayingState());
				plantState["headAnimTargetTrack"] = head->GetTargetTrack();
				plantState["headAnimTargetTrackBlendMs"] =
					static_cast<int>(std::lround(
						head->GetTargetTrackBlendTime() * 1000.0f));
				plantState["headRenderScaleYPct"] =
					static_cast<int>(head->GetRenderScaleY() * 100.0f + 0.5f);
				if (head->IsPlaying() && head->GetPlayingState() == PlayState::PLAY_REPEAT
					&& head->GetCurrentTrackName() == "anim_shooting") {
					++repeatingShootingHeadCount;
				}
			}
		}
		if (auto* lilyPad = dynamic_cast<LilyPad*>(p)) {
			plantState["biteProtected"] = lilyPad->IsBiteProtected();
		}
		if (auto* flowerPot = dynamic_cast<FlowerPot*>(p)) {
			plantState["biteProtected"] = flowerPot->IsBiteProtected();
			plantState["covered"] = flowerPot->IsCovered();
			const std::string cellKey =
				std::to_string(p->mRow) + "_" + std::to_string(p->mColumn);
			out["flowerPotsByCell"][cellKey] = plantState;
		}
		if (auto* wallNut = dynamic_cast<WallNut*>(p)) {
			plantState["nutDamageStage"] = wallNut->GetDamageStage();
		}
		if (auto* garlic = dynamic_cast<Garlic*>(p)) {
			plantState["garlicDamageStage"] = garlic->GetDamageStage();
		}
		if (auto* pumpkin = dynamic_cast<PumpkinShell*>(p)) {
			plantState["pumpkinDamageStage"] = pumpkin->GetDamageStage();
			plantState["pumpkinBackAnimatorReady"] = pumpkin->HasBackAnimator();
		}
		if (auto* magnet = dynamic_cast<MagnetShroom*>(p)) {
			plantState["magnetPhase"] = magnet->GetPhaseName();
			plantState["magnetRechargeMs"] = static_cast<int>(std::lround(
				magnet->GetRechargeTimeRemaining() * 1000.0f));
			plantState["magnetItemActive"] = magnet->HasCapturedItem();
			plantState["magnetItemTextureKey"] =
				magnet->GetCapturedItemTextureKey();
			plantState["magnetItemDistanceInt"] = static_cast<int>(std::lround(
				magnet->GetCapturedItemDistance()));
			const Vector destinationFromLogical =
				magnet->GetCapturedItemDestinationFromLogical();
			plantState["magnetItemDestinationFromLogicalXInt"] =
				static_cast<int>(std::lround(destinationFromLogical.x));
			plantState["magnetItemDestinationFromLogicalYInt"] =
				static_cast<int>(std::lround(destinationFromLogical.y));
		}
		if (auto* squash = dynamic_cast<Squash*>(p)) {
			plantState["squashState"] = squash->GetSquashStateName();
			plantState["squashTargetZombieID"] = squash->GetTargetZombieID();
			plantState["squashDamageApplied"] = squash->HasAppliedDamage();
			// 起跳释放格位后，不能再从 normalPlantsByCell 找到倭瓜。按起跳格统计，允许原地补种。
			if (!squash->OccupiesGridSlot()) {
				auto& launches = out["launchedSquashes"][std::to_string(p->mRow) + "_" + std::to_string(p->mColumn)];
				const std::string phase = squash->GetSquashStateName();
				if (launches.is_null()) launches = nlohmann::json::object();
				launches[phase] = launches.value(phase, 0) + 1;
				if (squash->HasAppliedDamage()) launches["hits"] = launches.value("hits", 0) + 1;
			}
		}
		if (auto* tangleKelp = dynamic_cast<TangleKelp*>(p)) {
			plantState["tangleKelpState"] = tangleKelp->GetTangleKelpStateName();
			plantState["tangleKelpTargetZombieID"] = tangleKelp->GetTargetZombieID();
			plantState["tangleKelpGrabRemainingMs"] =
				tangleKelp->GetGrabTimeRemainingMs();
		}
		if (auto* caltrop = dynamic_cast<Caltrop*>(p)) {
			plantState["caltropAttackCooldownMs"] = static_cast<int>(std::lround(
				caltrop->GetAttackCooldown() * 1000.0f));
			plantState["canBeEaten"] = caltrop->CanBeEaten();
		}
		if (auto* cactus = dynamic_cast<Cactus*>(p)) {
			plantState["cactusPhase"] = cactus->GetPhaseName();
			plantState["cactusHasGroundTarget"] = cactus->HasCachedGroundTarget();
			plantState["cactusHasFlyingTarget"] = cactus->HasCachedFlyingTarget();
		}
		if (auto* blover = dynamic_cast<Blover*>(p)) {
			plantState["blowDirection"] =
				WindDirectionName(blover->GetBlowDirection());
			plantState["blowTriggered"] = blover->HasTriggeredBlow();
			const auto animator = blover->GetAnimatorInternal();
			plantState["flipX"] = animator && animator->GetFlipX();
		}
		if (auto* splitPea = dynamic_cast<SplitPea*>(p)) {
			if (const Animator* rearHead = splitPea->GetRearHeadAnimator()) {
				plantState["rearHeadTrack"] = rearHead->GetCurrentTrackName();
				plantState["rearHeadFrame"] = rearHead->GetCurrentFrame();
				plantState["rearHeadAnimPlaying"] = rearHead->IsPlaying();
				plantState["rearHeadAnimPlayState"] =
					PlayStateName(rearHead->GetPlayingState());
				plantState["rearHeadAnimTargetTrack"] = rearHead->GetTargetTrack();
				plantState["rearHeadAnimTargetTrackBlendMs"] =
					static_cast<int>(std::lround(
						rearHead->GetTargetTrackBlendTime() * 1000.0f));
			}
			plantState["rearSecondShotPending"] =
				splitPea->HasPendingRearSecondShot();
			plantState["rearSecondShotInBurst"] =
				splitPea->IsRearSecondShot();
		}
		if (auto* starFruit = dynamic_cast<StarFruit*>(p)) {
			plantState["starfruitShootTimerMs"] = static_cast<int>(std::lround(
				starFruit->GetShootTimer() * 1000.0f));
			plantState["starfruitShootIntervalMs"] = static_cast<int>(std::lround(
				starFruit->GetShootInterval() * 1000.0f));
		}
		if (auto* cabbagePult = dynamic_cast<CabbagePult*>(p)) {
			plantState["cabbageShootTimerMs"] = static_cast<int>(std::lround(
				cabbagePult->GetShootTimer() * 1000.0f));
			plantState["cabbageShootIntervalMs"] = static_cast<int>(std::lround(
				cabbagePult->GetShootInterval() * 1000.0f));
		}
		if (auto* kernelPult = dynamic_cast<KernelPult*>(p)) {
			plantState["kernelShootTimerMs"] = static_cast<int>(std::lround(
				kernelPult->GetShootTimer() * 1000.0f));
			plantState["kernelShootIntervalMs"] = static_cast<int>(std::lround(
				kernelPult->GetShootInterval() * 1000.0f));
			plantState["butterShotPending"] = kernelPult->IsButterShotPending();
			const std::shared_ptr<Animator> animator = kernelPult->GetAnimatorInternal();
			plantState["heldKernelVisible"] = animator
				&& animator->GetTrackVisible("Cornpult_kernal");
			plantState["heldButterVisible"] = animator
				&& animator->GetTrackVisible("Cornpult_butter");
		}
		if (auto* melonPult = dynamic_cast<MelonPult*>(p)) {
			plantState["melonShootTimerMs"] = static_cast<int>(std::lround(
				melonPult->GetShootTimer() * 1000.0f));
			plantState["melonShootIntervalMs"] = static_cast<int>(std::lround(
				melonPult->GetShootInterval() * 1000.0f));
		}
		if (auto* meltSnowPult = dynamic_cast<MeltSnowPult*>(p)) {
			plantState["meltSnowShootTimerMs"] = static_cast<int>(std::lround(
				meltSnowPult->GetShootTimer() * 1000.0f));
			plantState["meltSnowShootIntervalMs"] = static_cast<int>(std::lround(
				meltSnowPult->GetShootInterval() * 1000.0f));
			plantState["saltAmmo"] = meltSnowPult->GetSaltAmmo();
			plantState["saltShotPending"] = meltSnowPult->IsSaltShotPending();
			plantState["observedColdWaveForecast"] =
				meltSnowPult->HasObservedColdWaveForecast();
			const std::string cellKey =
				std::to_string(p->mRow) + "_" + std::to_string(p->mColumn);
			out["meltSnowPultsByCell"][cellKey] = plantState;
		}
		if (auto* frostMine = dynamic_cast<FrostMine*>(p)) {
			plantState["frostMinePhase"] = frostMine->GetPhaseName();
			plantState["frostMineCalibrated"] = frostMine->IsCalibrated();
			plantState["frostMineArmed"] = frostMine->IsArmed();
			const std::string cellKey =
				std::to_string(p->mRow) + "_" + std::to_string(p->mColumn);
			out["frostMinesByCell"][cellKey] = plantState;
		}
		if (auto* alarmBell = dynamic_cast<AlarmBellFlower*>(p)) {
			plantState["alarmBellPulseTriggered"] = alarmBell->HasTriggeredPulse();
			plantState["alarmBellPulseSucceeded"] = alarmBell->DidInterruptAction();
			plantState["alarmBellAfterglowRemainingMs"] = static_cast<int>(std::lround(
				alarmBell->GetAfterglowRemaining() * 1000.0f));
			const std::shared_ptr<Animator> animator = alarmBell->GetAnimatorInternal();
			plantState["alarmBellCharmVisible"] = animator
				&& animator->GetTrackFollowerVisible("Blover_stem1", "alarm_bell_charm");
			const std::string cellKey =
				std::to_string(p->mRow) + "_" + std::to_string(p->mColumn);
			out["alarmBellFlowersByCell"][cellKey] = plantState;
		}
		if (auto* furnace = dynamic_cast<FurnaceCoreFlower*>(p)) {
			plantState["furnaceStoredCores"] = furnace->GetStoredCoreCount();
			plantState["furnaceChargeProgressMs"] = static_cast<int>(std::lround(
				furnace->GetChargeProgress() * 1000.0f));
			plantState["furnaceCharging"] = furnace->IsCharging();
			const std::shared_ptr<Animator> animator = furnace->GetAnimatorInternal();
			plantState["furnaceLeftCoreVisible"] = animator
				&& animator->GetTrackFollowerVisible(
					"anim_idle", "furnace_core_left");
			plantState["furnaceRightCoreVisible"] = animator
				&& animator->GetTrackFollowerVisible(
					"anim_idle", "furnace_core_right");
			const std::string cellKey =
				std::to_string(p->mRow) + "_" + std::to_string(p->mColumn);
			out["furnaceCoreFlowersByCell"][cellKey] = plantState;
		}
		plantState["areaAttackBonusPct"] = static_cast<int>(std::lround(board->GetAreaPlantAttackSpeedBonus(p) * 100));
		if (auto* nut = dynamic_cast<IceStorageNut*>(p)) {
			plantState["nutInvulnerableMs"] = static_cast<int>(std::lround(nut->GetInvulnerableRemaining() * 1000));
			plantState["nutProtectionCooldownMs"] = static_cast<int>(std::lround(nut->GetProtectionState().cooldown * 1000));
			plantState["nutRecentDamage"] = static_cast<int>(std::lround(nut->GetProtectionState().RecentDamage()));
			plantState["supportsLadderPlacement"] = nut->SupportsLadderPlacement();
			plantState["nutCooldownMs"] = static_cast<int>(std::lround(nut->GetCooldownRemaining() * 1000));
			plantState["nutAutomatic"] = nut->IsAutomatic();
			plantState["nutReady"] = nut->IsReadyToActivate();
			plantState["nutAffordable"] = nut->CanAffordActivation();
			plantState["nutResourcesReady"] = ResourceManager::GetInstance().HasReanimation("IceStorageNut")
				&& ResourceManager::GetInstance().GetTexture("IMAGE_ICESTORAGENUT", false)
				&& ResourceManager::GetInstance().GetTexture("IMAGE_ICESTORAGENUT_BODY", false)
				&& ResourceManager::GetInstance().GetTexture("IMAGE_ICESTORAGENUT_CRACKED1", false)
				&& ResourceManager::GetInstance().GetTexture("IMAGE_ICESTORAGENUT_CRACKED2", false);
			for (int zombieID : board->mEntityRegistry.GetAllZombieIDs()) {
				const auto* vehicle = board->mEntityRegistry.GetZombie(zombieID);
				if (vehicle && vehicle->mRow == p->mRow && dynamic_cast<const ZamboniZombie*>(vehicle)) {
					plantState["vehicleGapOn1000"] = static_cast<int>(std::lround((vehicle->GetPosition().x - p->GetPosition().x) * 1000));
					break;
				}
			}
			out["iceStorageNutsByCell"][std::to_string(p->mRow) + "_" + std::to_string(p->mColumn)] = plantState;
		}
		if (auto* pineapple = dynamic_cast<ColdPineapple*>(p)) {
			plantState["pineappleStatusText"] = pineapple->GetAbilityStatusText();
			plantState["pineappleActiveMs"] = static_cast<int>(std::lround(pineapple->GetActiveRemaining() * 1000));
			plantState["pineappleCooldownMs"] = static_cast<int>(std::lround(pineapple->GetCooldownRemaining() * 1000));
			plantState["pineappleAutomatic"] = pineapple->IsAutomatic();
			plantState["pineappleReady"] = pineapple->IsReadyToActivate();
			plantState["pineappleAffordable"] = pineapple->CanAffordActivation();
			plantState["pineappleResourcesReady"] = ResourceManager::GetInstance().HasReanimation("ColdPineapple")
				&& ResourceManager::GetInstance().GetTexture("IMAGE_COLDPINEAPPLE", false)
				&& ResourceManager::GetInstance().GetTexture("IMAGE_REANIM_COLDPINEAPPLE_HEAD", false);
			out["coldPineapplesByCell"][std::to_string(p->mRow) + "_" + std::to_string(p->mColumn)] = plantState;
		}
		if (auto* mint = dynamic_cast<IceMint*>(p)) {
			plantState["productionRemainingMs"] = static_cast<int>(std::lround(mint->GetProductionRemaining() * 1000.0f));
			plantState["productionBatches"] = mint->GetProductionBatches();
			out["iceMintsByCell"][std::to_string(p->mRow) + "_" + std::to_string(p->mColumn)] = plantState;
		}
		if (auto* listeningGrass = dynamic_cast<ListeningGrass*>(p)) {
			plantState["listenCooldownRemainingMs"] = static_cast<int>(std::lround(
				listeningGrass->GetListenCooldownRemaining() * 1000.0f));
			plantState["listenReady"] = listeningGrass->GetListenCooldownRemaining() <= 0.0f;
			const std::string cellKey =
				std::to_string(p->mRow) + "_" + std::to_string(p->mColumn);
			out["listeningGrassesByCell"][cellKey] = plantState;
		}
		if (auto* northStar = dynamic_cast<NorthStarFlower*>(p)) {
			plantState["northStarChargeMs"] = static_cast<int>(std::lround(
				northStar->GetChargeSeconds() * 1000.0f));
			plantState["northStarActiveRemainingMs"] = static_cast<int>(std::lround(
				northStar->GetActiveRemaining() * 1000.0f));
			plantState["northStarReady"] = northStar->IsPolarNavigationReady();
		}
		if (auto* iceMirror = dynamic_cast<IceMirrorGrass*>(p)) {
			plantState["iceMirrorCount"] = iceMirror->GetMirrorCount();
			plantState["iceMirrorFormationProgressMs"] = static_cast<int>(std::lround(
				iceMirror->GetFormationProgress() * 1000.0f));
		}
		if (auto* imitater = dynamic_cast<Imitater*>(p)) {
			plantState["imitaterTarget"] = PlantTypeName(
				imitater->GetImitaterTarget());
			plantState["imitaterMorphCountdownMs"] = static_cast<int>(std::lround(
				imitater->GetMorphCountdown() * 1000.0f));
			plantState["imitaterMorphing"] = imitater->IsMorphing();
			plantState["imitaterParticleEmitted"] =
				imitater->HasEmittedMorphParticle();
		}
        if (const auto* floating = dynamic_cast<const FloatSunflower*>(p)) {
            plantState["floatWaterForm"] = floating->IsWaterForm();
            plantState["floatLeavesVisible"] = floating->GetAnimatorInternal()->GetTrackFollowerVisible("stalk_bottom", "float_leaves");
        }
		if (auto* sunFlower = dynamic_cast<SunFlower*>(p)) {
			plantState["produceTimerMs"] = static_cast<int>(std::lround(
				sunFlower->GetProduceTimer() * 1000.0f));
			plantState["produceIntervalMs"] = static_cast<int>(std::lround(
				sunFlower->GetProduceInterval() * 1000.0f));
			plantState["produceSunCount"] = sunFlower->GetProduceSunCount();
			plantState["productionGlowing"] = sunFlower->IsGlowingForProduction();
		}
		if (auto* gloomShroom = dynamic_cast<GloomShroom*>(p)) {
			plantState["gloomShootTimerMs"] = static_cast<int>(std::lround(
				gloomShroom->GetShootTimer() * 1000.0f));
			plantState["gloomAttacking"] = gloomShroom->IsAttacking();
			plantState["gloomAttackElapsedMs"] = static_cast<int>(std::lround(
				gloomShroom->GetAttackElapsed() * 1000.0f));
			plantState["gloomNextCloudIndex"] = gloomShroom->GetNextCloudIndex();
			plantState["gloomNextDamageIndex"] = gloomShroom->GetNextDamageIndex();
		}
		if (auto* threePeater = dynamic_cast<ThreePeater*>(p)) {
			if (const Animator* head1 = threePeater->GetHeadAnimator()) {
				plantState["head1Track"] = head1->GetCurrentTrackName();
				plantState["head1Frame"] = head1->GetCurrentFrame();
			}
			if (const Animator* head2 = threePeater->GetHeadAnimator2()) {
				plantState["head2Track"] = head2->GetCurrentTrackName();
				plantState["head2Frame"] = head2->GetCurrentFrame();
			}
			if (const Animator* head3 = threePeater->GetHeadAnimator3()) {
				plantState["head3Track"] = head3->GetCurrentTrackName();
				plantState["head3Frame"] = head3->GetCurrentFrame();
			}
		}
		if (auto* eliteScaredy = dynamic_cast<EliteScaredyShroom*>(p)) {
			plantState["growthShots"] = eliteScaredy->GetGrowthShotCount();
			plantState["attackSpeedStage"] = eliteScaredy->GetAttackSpeedStage();
			plantState["puffDamage"] = eliteScaredy->GetCurrentPuffDamage();
			plantState["shootIntervalMs"] = eliteScaredy->GetShootIntervalMilliseconds();
			plantState["growthRatePct"] = eliteScaredy->GetGrowthRatePercent();
			plantState["growthProgressTenths"] = eliteScaredy->GetGrowthProgressTenths();
		}
		if (auto* scaredy = dynamic_cast<ScaredyShroom*>(p)) {
			plantState["fearState"] = scaredy->GetFearStateName();
			const std::string cellKey =
				std::to_string(p->mRow) + "_" + std::to_string(p->mColumn);
			out["scaredyShroomsByCell"][cellKey] = plantState;
		}
		if (auto* plantern = dynamic_cast<Plantern*>(p)) {
			plantState["planternFuelTenths"] = static_cast<int>(std::lround(
				plantern->GetFuel() * 10.0f));
			plantState["planternGear"] = PlanternGearName(plantern->GetGear());
			plantState["planternGearValue"] = static_cast<int>(plantern->GetGear());
			plantState["planternLightUsable"] = plantern->HasUsableLight();
		}
		if (auto* coffeeBean = dynamic_cast<CoffeeBean*>(p)) {
			plantState["coffeeBeanPhase"] = coffeeBean->GetPhaseName();
			plantState["coffeeBeanWaitMs"] = coffeeBean->GetWaitTimeRemainingMs();
		}
		if (auto* cannon = dynamic_cast<CobCannon*>(p)) {
			const std::shared_ptr<Animator> animator = cannon->GetAnimatorInternal();
			const SDL_Color cobTrackColor = animator
				? animator->GetTrackColor("CobCannon_cob")
				: SDL_Color{ 255, 255, 255, 255 };
			plantState["cobPhase"] = CobCannonPhaseName(cannon->GetPhase());
			plantState["cobArmingTimeMs"] = static_cast<int>(std::lround(
				cannon->GetArmingTimeRemaining() * 1000.0f));
			plantState["cobShotLaunched"] = cannon->HasLaunchedCurrentShot();
			plantState["cobTargetRow"] = cannon->GetPendingTargetRow();
			plantState["cobTargetXInt"] = static_cast<int>(std::lround(
				cannon->GetPendingTarget().x));
			plantState["cobTargetYInt"] = static_cast<int>(std::lround(
				cannon->GetPendingTarget().y));
			plantState["cobTrackColorR"] = static_cast<int>(cobTrackColor.r);
			plantState["cobTrackColorG"] = static_cast<int>(cobTrackColor.g);
			plantState["cobTrackColorB"] = static_cast<int>(cobTrackColor.b);
			plantState["cobTrackColorA"] = static_cast<int>(cobTrackColor.a);
			plantState["cobTrackColorEqualRGB"] = cobTrackColor.r == cobTrackColor.g
				&& cobTrackColor.g == cobTrackColor.b;
		}
		if (auto* prism = dynamic_cast<PrismFlower*>(p)) {
			plantState["prismCooldownMs"] = static_cast<int>(std::lround(prism->GetMarkCooldown()*1000));
			plantState["prismLastMarkCount"] = prism->GetLastMarkCount();
		}
		if (auto* boundary = dynamic_cast<BoundaryFlower*>(p)) {
			plantState["boundaryShardCount"] = boundary->GetShardCount();
			plantState["boundaryShardChargeMs"] = static_cast<int>(std::lround(
				boundary->GetShardCharge() * 1000.0f));
			plantState["boundaryTextureLoaded"] = ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_BOUNDARYFLOWER_MONUMENT, false) != nullptr;
		}
		if (auto* dawn = dynamic_cast<DawnLotus*>(p)) {
			plantState["dawnEnergyOn1000"] = static_cast<int>(std::lround(
				dawn->GetEnergy() * 1000.0f));
			plantState["dawnFullyCharged"] = dawn->IsFullyCharged();
			plantState["dawnCanActivate"] = dawn->IsReadyToActivate();
			plantState["dawnTextureLoaded"] = ResourceManager::GetInstance().GetTexture(
				ResourceKeys::Textures::IMAGE_REANIM_DAWNLOTUS_CROWN, false) != nullptr;
		}
		// 同一实体可占多个格；逐 footprint 查询公共 Board getter，能同时验证所有别名
		// 都返回同一 Plant*，又保持 plants 实体数组只导出一次。
		const PlantFootprint footprint = GetPlantFootprint(p->GetPlacementType());
		for (std::size_t footprintIndex = 0;
			footprintIndex < footprint.count; ++footprintIndex) {
			const int occupiedRow = p->mRow
				+ footprint.cells[footprintIndex].rowOffset;
			const int occupiedColumn = p->mColumn
				+ footprint.cells[footprintIndex].columnOffset;
			const std::string cellKey = std::to_string(occupiedRow)
				+ "_" + std::to_string(occupiedColumn);
			if (board->GetTopPlantAt(occupiedRow, occupiedColumn) == p) {
				out["topPlantsByCell"][cellKey] = plantState;
			}
			if (board->GetOverlayPlantAt(occupiedRow, occupiedColumn) == p) {
				out["overlayPlantsByCell"][cellKey] = plantState;
			}
			if (board->GetUnderPlantAt(occupiedRow, occupiedColumn) == p) {
				out["underPlantsByCell"][cellKey] = plantState;
			}
			if (board->GetFoundationPlantAt(occupiedRow, occupiedColumn) == p) {
				out["foundationPlantsByCell"][cellKey] = plantState;
			}
			if (board->GetNormalPlantAt(occupiedRow, occupiedColumn) == p) {
				out["normalPlantsByCell"][cellKey] = plantState;
			}
			if (board->GetPumpkinAt(occupiedRow, occupiedColumn) == p) {
				out["pumpkinPlantsByCell"][cellKey] = plantState;
			}
		}
		out["plants"].push_back(std::move(plantState));
	}
	out["plantCount"] = static_cast<int>(out["plants"].size());

	// 粒子坐标取证从本项目 DrawTextureRegion 的最终粒子矩形聚合，C# 800x600
	// 只保留行为语义；稳定断言优先使用相对发射原点或最近实体碰撞框的整数投影。
	out["particleEffects"] = nlohmann::json::array();
	out["particleEffectsByName"] = nlohmann::json::object();
	out["particleEffectNameCounts"] = nlohmann::json::object();
	for (const char* effect : {"GildedZamboniBoost", "GildedZamboniOverdrive", "GildedZamboniBoostKick"})
		out["particleEffectNameCounts"][effect] = 0;
	out["particleEffectNameCounts"]["PeaBulletHit"] = 0;
	out["particleEffectNameCounts"]["ToxicPeaBulletHit"] = 0;
	out["particleEffectNameCounts"]["CabbageSplat"] = 0;
	out["particleEffectNameCounts"]["MeltSnowPultHit"] = 0;
	out["particleEffectNameCounts"]["SaltCrystalHit"] = 0;
	out["particleEffectNameCounts"]["MelonSplash"] = 0;
	out["particleEffectNameCounts"]["WinterMelonSplash"] = 0;
	out["particleEffectNameCounts"]["ButterSplat"] = 0;
	out["particleEffectNameCounts"]["UmbrellaReflect"] = 0;
	out["particleEffectNameCounts"]["ZombieArmOff"] = 0;
	out["particleEffectNameCounts"]["ZombieHeadOff"] = 0;
	out["particleEffectNameCounts"]["RoofMarshalHeadOff"] = 0;
	out["particleEffectNameCounts"]["ZombieDolphinRiderHeadOff"] = 0;
	out["particleEffectNameCounts"]["EliteDolphinRiderHeadOff"] = 0;
	out["particleEffectNameCounts"]["JackExplode"] = 0;
	out["particleEffectNameCounts"]["CherryBomb"] = 0;
	out["particleEffectNameCounts"]["CobCannonPopcorn"] = 0;
	out["particleEffectNameCounts"]["CobCannonBlastMark"] = 0;
	out["particleEffectNameCounts"]["ZombieJackboxArmOff"] = 0;
	out["particleEffectNameCounts"]["ZombieEliteJackboxArmOff"] = 0;
	out["particleEffectNameCounts"]["WallnutEatSmall"] = 0;
	out["particleEffectNameCounts"]["WallnutEatLarge"] = 0;
	out["particleEffectNameCounts"]["TallNutBlock"] = 0;
	out["particleEffectNameCounts"]["DiggerTunnel"] = 0;
	out["particleEffectNameCounts"]["DiggerRise"] = 0;
	out["particleEffectNameCounts"]["SnowBurrowTrail"] = 0;
	out["particleEffectNameCounts"]["SnowBurrowRise"] = 0;
	out["particleEffectNameCounts"]["SnowBurrowImpact"] = 0;
	out["particleEffectNameCounts"]["SnowBurrowWindup"] = 0;
	out["particleEffectNameCounts"]["ListeningGrassPulse"] = 0;
	out["particleEffectNameCounts"]["ListeningGrassHoleSeal"] = 0;
	out["particleEffectNameCounts"]["ZombieSnowBurrowArmOff"] = 0;
	out["particleEffectNameCounts"]["ZombieSnowBurrowHeadOff"] = 0;
	out["particleEffectNameCounts"]["ZombieDiggerArmOff"] = 0;
	out["particleEffectNameCounts"]["ZombieDiggerHeadOff"] = 0;
	out["particleEffectNameCounts"]["ZombieHeadLight"] = 0;
	out["particleEffectNameCounts"]["EliteDiggerBlast"] = 0;
	out["particleEffectNameCounts"]["ZombieEliteDiggerArmOff"] = 0;
	out["particleEffectNameCounts"]["ZombieEliteDiggerHeadLight"] = 0;
	out["particleEffectNameCounts"]["ZombiePinkFootballOff"] = 0;
	out["particleEffectNameCounts"]["ZombieFootballOff"] = 0;
	out["particleEffectNameCounts"]["ZombieIceExecutionerHelmetOff"] = 0;
	out["particleEffectNameCounts"]["ZombieElitePogo"] = 0;
	out["particleEffectNameCounts"]["ZombieEliteLadder"] = 0;
	out["particleEffectNameCounts"]["ZombieLadder"] = 0;
	out["particleEffectNameCounts"]["EliteLadderInfiniteBuff"] = 0;
	out["particleEffectNameCounts"]["EliteLadderHasteBuff"] = 0;
	out["particleEffectNameCounts"]["EliteLadderBodyBuff"] = 0;
	out["particleEffectNameCounts"]["EliteLadderShieldBuff"] = 0;
	out["particleEffectNameCounts"]["PlantingPool"] = 0;
	out["particleEffectNameCounts"]["RainGroundSplash"] = 0;
	out["particleEffectNameCounts"]["CatapultExplosion"] = 0;
	out["particleEffectNameCounts"]["EliteCatapultExplosion"] = 0;
	out["particleEffectNameCounts"]["GloomCloud"] = 0;
	out["particleEffectNameCounts"]["HealerAreaHeal"] = 0;
	out["particleEffectNameCounts"]["HealerFocusedHeal"] = 0;
	out["particleEffectNameCounts"]["GoldMagnetEMP"] = 0;
	out["particleEffectNameCounts"]["ImitaterMorph"] = 0;
	out["particleEffectNameCounts"]["SnowLight"] = 0;
	out["particleEffectNameCounts"]["RainLight"] = 0;
	out["particleEffectNameCounts"]["RainMedium"] = 0;
	out["particleEffectNameCounts"]["RainHeavy"] = 0;
	out["particleEffectNameCounts"]["SnowMedium"] = 0;
	out["particleEffectNameCounts"]["SnowHeavy"] = 0;
	out["particleEffectNameCounts"]["ZombieBobsledPlantImpact"] = 0;
	out["particleEffectNameCounts"]["IceWallBuild"] = 0;
	out["particleEffectNameCounts"]["IceWallHit"] = 0;
	out["particleEffectNameCounts"]["IceWallBreak"] = 0;
	out["particleEffectNameCounts"]["IceWallEngineerHardhatOff"] = 0;
	out["particleEffectNameCounts"]["IceCrackDrillCharge"] = 0;
	out["particleEffectNameCounts"]["IceCrackDrillRift"] = 0;
	out["particleEffectNameCounts"]["IceCrackDrillRigOff"] = 0;
	out["particleEffectNameCounts"]["FrostMineBurst"] = 0;
	out["particleEffectNameCounts"]["PotatoMine"] = 0;
	out["particleEffectNameCounts"]["AlarmBellRowPulse"] = 0;
	out["particleEffectNameCounts"]["SnowHolePuff"] = 0;
	out["particleEffectNameCounts"]["PolarWindUp"] = 0;
	out["particleEffectNameCounts"]["PolarWindDown"] = 0;
	out["particleEffectNameCounts"]["DawnLotusStrike"] = 0;
    for (const char* name : {"SludgeArmorRepair", "SludgeMuzzle", "SludgeHit", "ThornLilyStrike"}) out["particleEffectNameCounts"][name] = 0;
    out["particleEffectNameCounts"]["LotusSeedHit"] = 0;
    out["particleEffectNameCounts"]["LotusFragmentHit"] = 0;
	if (auto* particles = GetParticleSystem()) {
		for (const auto& effect : particles->GetEffectsForTesting()) {
			if (!effect) continue;
			const Vector origin = effect->GetPosition();
			const ParticleRenderProbe probe = effect->GetLastRenderProbe();
			nlohmann::json state = {
				{ "name", effect->GetName() },
				{ "originXInt", static_cast<int>(std::lround(origin.x)) },
				{ "originYInt", static_cast<int>(std::lround(origin.y)) },
				{ "renderOrder", effect->GetRenderOrder() },
				{ "emitting", effect->IsEmitting() },
				{ "activeParticleCount", effect->GetActiveParticleCount() },
				{ "renderProbeReady", probe.hasGeometry },
				{ "renderQuadCount", probe.quadCount },
			};
			if (effect->GetPartTerrain().board == board) {
				state["partRow"] = effect->GetPartTerrain().row;
				state["partLandContacts"] = probe.partLandContacts;
				state["partWaterContacts"] = probe.partWaterContacts;
				if (probe.hasGeometry) {
					const float x = (probe.minX + probe.maxX) * .5f;
					const int row = effect->GetPartTerrain().row;
					const float surfaceY = board->GetZombiePartSurfaceY(row, x, board->IsPoolWorldPosition(row, x));
					state["partQuadBottomToSurfaceInt"] = static_cast<int>(std::lround(probe.maxY - surfaceY));
					state["partSurfaceFromRowCenterInt"] = static_cast<int>(std::lround(surfaceY - board->GetRowCenterYAtX(row, x)));
				}
			}
			if (board->IsRoofBackground()) {
				int nearestRow = 0;
				float nearestOffset = std::numeric_limits<float>::max();
				for (int row = 0; row < board->mRows; ++row) {
					const float offset = origin.y - board->GetRowCenterYAtX(row, origin.x);
					if (std::abs(offset) < std::abs(nearestOffset)) {
						nearestOffset = offset;
						nearestRow = row;
					}
				}
				state["roofTerrainRow"] = nearestRow;
				state["roofTerrainLocalYOffsetOn1000"] = static_cast<int>(
					std::lround(nearestOffset * 1000.0f));
				state["roofTerrainInsideRow"] = std::abs(nearestOffset)
					<= board->GetCellHeight() * 0.5f;
			}
			state["clipRightXInt"] = effect->GetClipRightX() >= 0.0f
				? nlohmann::json(static_cast<int>(std::lround(effect->GetClipRightX())))
				: nlohmann::json(nullptr);

			if (probe.hasGeometry) {
				const SDL_FRect bounds = {
					probe.minX,
					probe.minY,
					probe.maxX - probe.minX,
					probe.maxY - probe.minY,
				};
				const float centerX = bounds.x + bounds.w * 0.5f;
				const float centerY = bounds.y + bounds.h * 0.5f;
				state["worldBounds"] = {
					{ "leftInt", static_cast<int>(std::lround(bounds.x)) },
					{ "topInt", static_cast<int>(std::lround(bounds.y)) },
					{ "rightInt", static_cast<int>(std::lround(bounds.x + bounds.w)) },
					{ "bottomInt", static_cast<int>(std::lround(bounds.y + bounds.h)) },
					{ "widthInt", static_cast<int>(std::lround(bounds.w)) },
					{ "heightInt", static_cast<int>(std::lround(bounds.h)) },
					{ "centerXInt", static_cast<int>(std::lround(centerX)) },
					{ "centerYInt", static_cast<int>(std::lround(centerY)) },
				};
				state["firstColorRGB"] = {static_cast<int>(std::lround(probe.firstColor.r)),
					static_cast<int>(std::lround(probe.firstColor.g)), static_cast<int>(std::lround(probe.firstColor.b))};
				state["originToRenderCenterDxInt"] =
					static_cast<int>(std::lround(centerX - origin.x));
				state["originToRenderCenterDyInt"] =
					static_cast<int>(std::lround(centerY - origin.y));

				float nearestZombieDistanceSq = std::numeric_limits<float>::max();
				nlohmann::json nearestZombie = nullptr;
				for (int id : board->mEntityRegistry.GetAllZombieIDs()) {
					Zombie* zombie = board->mEntityRegistry.GetZombie(id);
					if (!zombie || !zombie->IsActive() || zombie->IsDying()) continue;
					const ColliderComponent* collider = zombie->GetColliderComponent();
					if (!collider) continue;
					const SDL_FRect candidateBounds = collider->GetBoundingBox();
					const float candidateX = candidateBounds.x + candidateBounds.w * 0.5f;
					const float candidateY = candidateBounds.y + candidateBounds.h * 0.5f;
					const float dx = centerX - candidateX;
					const float dy = centerY - candidateY;
					const float distanceSq = dx * dx + dy * dy;
					if (distanceSq >= nearestZombieDistanceSq) continue;
					nearestZombieDistanceSq = distanceSq;
					nearestZombie = {
						{ "id", id },
						{ "row", zombie->mRow },
						{ "type", ZombieTypeName(zombie->mZombieType) },
						{ "centerDxInt", static_cast<int>(std::lround(dx)) },
						{ "centerDyInt", static_cast<int>(std::lround(dy)) },
						{ "boundsIntersect", BoundsIntersect(bounds, candidateBounds) },
					};
				}
				state["nearestZombie"] = std::move(nearestZombie);

				float nearestPlantDistanceSq = std::numeric_limits<float>::max();
				nlohmann::json nearestPlant = nullptr;
				for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
					Plant* plant = board->mEntityRegistry.GetPlant(id);
					if (!plant || !plant->IsActive()) continue;
					const ColliderComponent* collider = plant->GetColliderComponent();
					if (!collider) continue;
					const SDL_FRect candidateBounds = collider->GetBoundingBox();
					const float candidateX = candidateBounds.x + candidateBounds.w * 0.5f;
					const float candidateY = candidateBounds.y + candidateBounds.h * 0.5f;
					const float dx = centerX - candidateX;
					const float dy = centerY - candidateY;
					const float distanceSq = dx * dx + dy * dy;
					if (distanceSq >= nearestPlantDistanceSq) continue;
					nearestPlantDistanceSq = distanceSq;
					nearestPlant = {
						{ "id", id },
						{ "row", plant->mRow },
						{ "col", plant->mColumn },
						{ "type", PlantTypeName(plant->mPlantType) },
						{ "centerDxInt", static_cast<int>(std::lround(dx)) },
						{ "centerDyInt", static_cast<int>(std::lround(dy)) },
						{ "boundsIntersect", BoundsIntersect(bounds, candidateBounds) },
					};
				}
				state["nearestPlant"] = std::move(nearestPlant);
			}
			else {
				state["worldBounds"] = nullptr;
				state["nearestZombie"] = nullptr;
				state["nearestPlant"] = nullptr;
			}

			const std::string name = effect->GetName();
			if (name == "RainGroundSplash" && board->SupportsWatersideFlood()) {
				state["floodDepthMilli"] = static_cast<int>(std::lround(
					board->GetWatersideFloodDepthAt(origin.x, origin.y) * 1000.0f));
			}
			out["particleEffects"].push_back(state);
			out["particleEffectsByName"][name].push_back(state);
			out["particleEffectNameCounts"][name] =
				out["particleEffectsByName"][name].size();
		}
	}
	out["particleEffectCount"] = static_cast<int>(out["particleEffects"].size());

	// AnimatedObject 语义取证使用 Animator 最近一次实际提交的最终世界四边形，而不是
	// C# 800x600 的绝对坐标或对象逻辑点。默认实例化与 -NoInstance 都写同一份探针。
	out["animatedObjects"] = nlohmann::json::array();
	out["animatedObjectsByTag"] = nlohmann::json::object();
	out["animatedObjectTagCounts"] = nlohmann::json::object();
	out["animatedObjectTagCounts"]["DiggerOneShotVisual"] = 0;
	out["animatedObjectTagCounts"]["PoolSplash"] = 0;
	for (const auto& object : GameObjectManager::GetInstance().GetAllGameObjects()) {
		auto* animated = object && object->IsActive()
			? dynamic_cast<AnimatedObject*>(object.get()) : nullptr;
		if (!animated) continue;
		const auto animator = animated->GetAnimatorInternal();
		if (!animator) continue;

		const Vector logical = animated->GetAnimationPosition();
		const Vector visual = animated->GetVisualPosition();
		const AnimatorRenderProbe& probe = animator->GetLastRenderProbe();
		const std::string tag = animated->GetTag();
		const std::string animation = ResourceManager::GetInstance().AnimationTypeToString(
			animated->GetAnimationType());

		nlohmann::json state = {
			{ "name", animated->GetName() },
			{ "tag", tag },
			{ "objectType", ObjectTypeName(animated->GetObjectType()) },
			{ "animation", animation },
			{ "renderOrder", animated->GetRenderOrder() },
			{ "renderLayer", static_cast<int>(animated->GetLayer()) },
			{ "sortingKey", animated->GetSortingKey() },
			{ "logicalXInt", static_cast<int>(std::lround(logical.x)) },
			{ "logicalYInt", static_cast<int>(std::lround(logical.y)) },
			{ "visualXInt", static_cast<int>(std::lround(visual.x)) },
			{ "visualYInt", static_cast<int>(std::lround(visual.y)) },
			{ "track", animator->GetCurrentTrackName() },
			{ "playing", animator->IsPlaying() },
			{ "renderProbeReady", probe.hasGeometry },
			{ "renderPath", probe.usedInstancePath ? "INSTANCE" : "NO_INSTANCE" },
			{ "renderQuadCount", probe.quadCount },
			{ "renderBaseXInt", static_cast<int>(std::lround(probe.baseX)) },
			{ "renderBaseYInt", static_cast<int>(std::lround(probe.baseY)) },
			{ "objectScaleOn1000", static_cast<int>(std::lround(
				probe.objectScale * 1000.0f)) },
			{ "renderScaleXOn1000", static_cast<int>(std::lround(
				animator->GetRenderScaleX() * 1000.0f)) },
			{ "renderScaleYOn1000", static_cast<int>(std::lround(
				animator->GetRenderScaleY() * 1000.0f)) },
			{ "renderPivotXInt", static_cast<int>(std::lround(
				animator->GetRenderPivotX())) },
			{ "renderPivotYInt", static_cast<int>(std::lround(
				animator->GetRenderPivotY())) },
			{ "renderBaseMatchesVisualPosition",
				std::abs(probe.baseX - visual.x) < 0.5f
				&& std::abs(probe.baseY - visual.y) < 0.5f },
			{ "renderPivotMatchesVisualBase",
				std::abs(animator->GetRenderPivotX() - probe.baseX) < 0.5f
				&& std::abs(animator->GetRenderPivotY() - probe.baseY) < 0.5f },
		};
		if (auto* pogo = dynamic_cast<PogoZombie*>(animated)) {
			state["pogoPreviewBounceActive"] = pogo->IsPreviewBounceActive();
			state["pogoAltitudeOn1000"] = static_cast<int>(std::lround(
				pogo->GetPogoAltitude() * 1000.0f));
		}

		if (probe.hasGeometry) {
			const SDL_FRect bounds = {
				probe.minX,
				probe.minY,
				probe.maxX - probe.minX,
				probe.maxY - probe.minY,
			};
			const float centerX = bounds.x + bounds.w * 0.5f;
			const float centerY = bounds.y + bounds.h * 0.5f;
			state["worldBounds"] = {
				{ "leftInt", static_cast<int>(std::lround(bounds.x)) },
				{ "topInt", static_cast<int>(std::lround(bounds.y)) },
				{ "rightInt", static_cast<int>(std::lround(bounds.x + bounds.w)) },
				{ "bottomInt", static_cast<int>(std::lround(bounds.y + bounds.h)) },
				{ "widthInt", static_cast<int>(std::lround(bounds.w)) },
				{ "heightInt", static_cast<int>(std::lround(bounds.h)) },
				{ "centerXInt", static_cast<int>(std::lround(centerX)) },
				{ "centerYInt", static_cast<int>(std::lround(centerY)) },
			};
			state["visualToRenderCenterDxInt"] =
				static_cast<int>(std::lround(centerX - visual.x));
			state["visualToRenderCenterDyInt"] =
				static_cast<int>(std::lround(centerY - visual.y));

			float nearestZombieDistanceSq = std::numeric_limits<float>::max();
			nlohmann::json nearestZombie = nullptr;
			for (int id : board->mEntityRegistry.GetAllZombieIDs()) {
				Zombie* zombie = board->mEntityRegistry.GetZombie(id);
				if (!zombie || !zombie->IsActive() || zombie->IsDying()) continue;
				const ColliderComponent* collider = zombie->GetColliderComponent();
				if (!collider) continue;
				const SDL_FRect candidateBounds = collider->GetBoundingBox();
				const float candidateX = candidateBounds.x + candidateBounds.w * 0.5f;
				const float candidateY = candidateBounds.y + candidateBounds.h * 0.5f;
				const float dx = centerX - candidateX;
				const float dy = centerY - candidateY;
				const float distanceSq = dx * dx + dy * dy;
				if (distanceSq >= nearestZombieDistanceSq) continue;
				nearestZombieDistanceSq = distanceSq;
				nearestZombie = {
					{ "id", id },
					{ "row", zombie->mRow },
					{ "type", ZombieTypeName(zombie->mZombieType) },
					{ "centerDxInt", static_cast<int>(std::lround(dx)) },
					{ "centerDyInt", static_cast<int>(std::lround(dy)) },
					{ "boundsIntersect", BoundsIntersect(bounds, candidateBounds) },
				};
			}
			state["nearestZombie"] = std::move(nearestZombie);

			float nearestPlantDistanceSq = std::numeric_limits<float>::max();
			nlohmann::json nearestPlant = nullptr;
			for (int id : board->mEntityRegistry.GetAllPlantIDs()) {
				Plant* plant = board->mEntityRegistry.GetPlant(id);
				if (!plant || !plant->IsActive()) continue;
				const ColliderComponent* collider = plant->GetColliderComponent();
				if (!collider) continue;
				const SDL_FRect candidateBounds = collider->GetBoundingBox();
				const float candidateX = candidateBounds.x + candidateBounds.w * 0.5f;
				const float candidateY = candidateBounds.y + candidateBounds.h * 0.5f;
				const float dx = centerX - candidateX;
				const float dy = centerY - candidateY;
				const float distanceSq = dx * dx + dy * dy;
				if (distanceSq >= nearestPlantDistanceSq) continue;
				nearestPlantDistanceSq = distanceSq;
				nearestPlant = {
					{ "id", id },
					{ "row", plant->mRow },
					{ "col", plant->mColumn },
					{ "type", PlantTypeName(plant->mPlantType) },
					{ "centerDxInt", static_cast<int>(std::lround(dx)) },
					{ "centerDyInt", static_cast<int>(std::lround(dy)) },
					{ "boundsIntersect", BoundsIntersect(bounds, candidateBounds) },
				};
			}
			state["nearestPlant"] = std::move(nearestPlant);
		}
		else {
			state["worldBounds"] = nullptr;
			state["nearestZombie"] = nullptr;
			state["nearestPlant"] = nullptr;
		}

		out["animatedObjects"].push_back(state);
		out["animatedObjectsByTag"][tag].push_back(state);
		out["animatedObjectTagCounts"][tag] =
			out["animatedObjectsByTag"][tag].size();
	}
	out["animatedObjectCount"] = static_cast<int>(out["animatedObjects"].size());

	out["sunlitGround"] = {{"active", board->SupportsSunlitGround()},
		{"productionSeconds", SunlitGround::ProductionSeconds}, {"plots", nlohmann::json::array()},
		{"resourcesReady", ResourceManager::GetInstance().GetTexture(ResourceKeys::Textures::IMAGE_SELECTORSCREEN_FLOWER1, false)
			&& ResourceManager::GetInstance().GetTexture(ResourceKeys::Textures::IMAGE_SELECTORSCREEN_FLOWER2, false)
			&& ResourceManager::GetInstance().GetTexture(ResourceKeys::Textures::IMAGE_SELECTORSCREEN_FLOWER3, false)}};
	if (board->SupportsSunlitGround()) for (const auto& plot : board->GetSunlitPlots()) {
		if (plot.row < 0) continue;
		out["sunlitGround"]["plots"].push_back({{"row", plot.row}, {"col", plot.column},
			{"elapsedMillis", static_cast<int>(std::lround(plot.elapsed * 1000))},
			{"occupied", board->IsSunlitPlotOccupied(plot)}, {"trampled", board->IsSunlitPlotTrampled(plot)}});
	}
	out["sunlitGround"]["count"] = out["sunlitGround"]["plots"].size();
	out["garden"] = {{"active", board->IsWatersideGarden()},
        {"resourcesReady", !board->IsWatersideGarden() || ResourceManager::GetInstance().GetTexture("IMAGE_BACKGROUND_WATERSIDE_GARDEN", false) != nullptr}};
	out["cells"] = nlohmann::json::array();
	for (int row = 0; row < board->mRows; ++row) {
		nlohmann::json rowState = nlohmann::json::array();
		for (int col = 0; col < board->mColumns; ++col) {
			Cell* cell = board->GetCell(row, col);
			const Vector center = board->GetCellCenterPosition(row, col);
			Plant* under = cell ? board->mEntityRegistry.GetPlant(cell->GetUnderPlantID()) : nullptr;
			Plant* foundation = board->GetFoundationPlantAt(row, col);
			Plant* normal = cell ? board->mEntityRegistry.GetPlant(cell->GetNormalPlantID()) : nullptr;
			Plant* pumpkin = cell ? board->mEntityRegistry.GetPlant(cell->GetPumpkinPlantID()) : nullptr;
			Plant* overlay = cell ? board->mEntityRegistry.GetPlant(cell->GetOverlayPlantID()) : nullptr;
			Plant* top = board->GetTopPlantAt(row, col);
			rowState.push_back({
                { "water", board->IsPoolSquare(row, col) },
                { "flooded", board->IsFloodedSquare(row, col) },
                { "floodCoverageMilli", static_cast<int>(std::lround(board->GetWatersideFloodCoverage(row,col)*1000)) },
                { "requiresFlowerPot", board->RequiresFlowerPotAt(row, col) },
                { "fertile", board->IsFertileSquare(row, col) },
                { "lilyAnchored", board->IsWatersideLilyAnchored(under) },
				{ "foundation", foundation ? PlantTypeName(foundation->mPlantType) : "NONE" },
				{ "foundationID", foundation ? foundation->mPlantID : NULL_PLANT_ID },
				{ "foundationHealth", foundation ? foundation->mPlantHealth : 0 },
				{ "centerXInt", static_cast<int>(std::lround(center.x)) },
				{ "centerYInt", static_cast<int>(std::lround(center.y)) },
				{ "under", under ? PlantTypeName(under->mPlantType) : "NONE" },
				{ "underID", under ? under->mPlantID : NULL_PLANT_ID },
				{ "underHealth", under ? under->mPlantHealth : 0 },
				{ "normal", normal ? PlantTypeName(normal->mPlantType) : "NONE" },
				{ "normalID", normal ? normal->mPlantID : NULL_PLANT_ID },
				{ "normalHealth", normal ? normal->mPlantHealth : 0 },
				{ "pumpkin", pumpkin ? PlantTypeName(pumpkin->mPlantType) : "NONE" },
				{ "pumpkinID", pumpkin ? pumpkin->mPlantID : NULL_PLANT_ID },
				{ "pumpkinHealth", pumpkin ? pumpkin->mPlantHealth : 0 },
				{ "overlay", overlay ? PlantTypeName(overlay->mPlantType) : "NONE" },
				{ "overlayID", overlay ? overlay->mPlantID : NULL_PLANT_ID },
				{ "top", top ? PlantTypeName(top->mPlantType) : "NONE" },
				{ "topID", top ? top->mPlantID : NULL_PLANT_ID },
				{ "topHealth", top ? top->mPlantHealth : 0 },
			});
		}
		out["cells"].push_back(std::move(rowState));
	}
	out["bullets"] = nlohmann::json::array();
	bool hasBulletX = false;
	float minBulletX = 0.0f;
	float maxBulletX = 0.0f;
	int peaBulletCount = 0;
	int forwardPeaBulletCount = 0;
	int backwardPeaBulletCount = 0;
	int snowPeaBulletCount = 0;
	int fireballBulletCount = 0;
	int toxicFireballBulletCount = 0;
	int toxicPeaBulletCount = 0;
	int auroraPeaBulletCount = 0;
	int spikeBulletCount = 0;
	int starBulletCount = 0;
	int starLeftBulletCount = 0;
	int starUpBulletCount = 0;
	int starDownBulletCount = 0;
	int starUpRightBulletCount = 0;
	int starDownRightBulletCount = 0;
	int starSpinningBulletCount = 0;
	int cabbageBulletCount = 0;
	int meltSnowBulletCount = 0;
	int saltCrystalBulletCount = 0;
	int melonBulletCount = 0;
	int winterMelonBulletCount = 0;
	int kernelBulletCount = 0;
	int butterBulletCount = 0;
	int basketballBulletCount = 0;
	int lobbedBulletCount = 0;
	int flyingTargetSpikeCount = 0;
	int groundTargetSpikeCount = 0;
	int flyingTargetSpikePiercedZombieCount = 0;
	int groundTargetSpikePiercedZombieCount = 0;
	int torchwoodProtectedPeaCount = 0;
	std::vector<float> pressureXs;
    int pressureForwardCount=0;
	int thermalPulseBulletCount = 0;
	int animatedBulletCount = 0;
	for (int id : board->mEntityRegistry.GetAllBulletIDs()) {
		Bullet* bullet = board->mEntityRegistry.GetBullet(id);
		if (!bullet) continue;
		const Vector pos = bullet->GetPosition();
		if (!hasBulletX) {
			minBulletX = maxBulletX = pos.x;
			hasBulletX = true;
		}
		else {
			minBulletX = std::min(minBulletX, pos.x);
			maxBulletX = std::max(maxBulletX, pos.x);
		}
        if(bullet->IsActive() && bullet->mBulletType==BulletType::BULLET_PRESSURE) {
            pressureXs.push_back(pos.x); if(bullet->GetVelocityX()>0) ++pressureForwardCount;
        }
		if (bullet->GetHitTorchwoodColumn() >= 0) ++torchwoodProtectedPeaCount;
		if (bullet->mBulletType == BulletType::BULLET_PEA) {
			++peaBulletCount;
			if (bullet->GetVelocityX() > 0.0f) ++forwardPeaBulletCount;
			else if (bullet->GetVelocityX() < 0.0f) ++backwardPeaBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_SNOWPEA) ++snowPeaBulletCount;
		else if (bullet->mBulletType == BulletType::BULLET_FIREBALL) ++fireballBulletCount;
		else if (bullet->mBulletType == BulletType::BULLET_TOXICFIREBALL) {
			++toxicFireballBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_TOXICPEA) ++toxicPeaBulletCount;
		else if (bullet->mBulletType == BulletType::BULLET_AURORA_PEA) ++auroraPeaBulletCount;
		else if (bullet->mBulletType == BulletType::BULLET_STAR) {
			++starBulletCount;
			if (bullet->GetRotationSpeedDegrees() != 0.0f) {
				++starSpinningBulletCount;
			}
			const float vx = bullet->GetVelocityX();
			const float vy = bullet->GetVelocityY();
			if (vx < 0.0f && vy == 0.0f) ++starLeftBulletCount;
			else if (vx == 0.0f && vy < 0.0f) ++starUpBulletCount;
			else if (vx == 0.0f && vy > 0.0f) ++starDownBulletCount;
			else if (vx > 0.0f && vy < 0.0f) ++starUpRightBulletCount;
			else if (vx > 0.0f && vy > 0.0f) ++starDownRightBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_CABBAGE) {
			++cabbageBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_MELT_SNOW) {
			++meltSnowBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_SALT_CRYSTAL) {
			++saltCrystalBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_MELON) {
			++melonBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_WINTERMELON) {
			++winterMelonBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_KERNEL) {
			++kernelBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_BUTTER) {
			++butterBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_BASKETBALL) {
			++basketballBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_THERMAL_PULSE) {
			++thermalPulseBulletCount;
		}
		else if (bullet->mBulletType == BulletType::BULLET_SPIKE) {
			++spikeBulletCount;
			if (bullet->TargetsFlying()) {
				++flyingTargetSpikeCount;
				flyingTargetSpikePiercedZombieCount += bullet->GetPiercedZombieCount();
			}
			else {
				++groundTargetSpikeCount;
				groundTargetSpikePiercedZombieCount += bullet->GetPiercedZombieCount();
			}
		}
		if (bullet->HasAnimatedPresentation()) ++animatedBulletCount;
		if (bullet->IsLobbedMotion()) ++lobbedBulletCount;
		const ShadowComponent* bulletShadow = bullet->GetShadow();
		out["bullets"].push_back({
			{ "id", id },
			{ "type", static_cast<int>(bullet->mBulletType) },
			{ "typeName", BulletTypeName(bullet->mBulletType) },
			{ "row", bullet->mRow },
			{ "renderOrder", bullet->GetRenderOrder() },
			{ "renderLayer", static_cast<int>(bullet->GetLayer()) },
			{ "x", pos.x }, { "y", pos.y },
			{ "terrainShadowYInt", static_cast<int>(std::lround(
				bullet->GetTerrainShadowYForTesting())) },
			{ "terrainClearanceOn1000", static_cast<int>(std::lround(
				(bullet->GetTerrainShadowYForTesting() - pos.y) * 1000.0f)) },
			{ "windAffected", bullet->IsTyphoonWindAffected() },
			{ "baseVelocityX", static_cast<int>(std::lround(bullet->GetVelocityX())) },
			{ "baseVelocityY", static_cast<int>(std::lround(bullet->GetVelocityY())) },
			{ "starRoofReferenceYOn1000", static_cast<int>(std::lround(bullet->GetStarRoofReferenceY() * 1000.0f)) },
			{ "rotationDegrees", static_cast<int>(std::lround(
				bullet->GetRotationDegrees())) },
			{ "rotationSpeedDegrees", static_cast<int>(std::lround(
				bullet->GetRotationSpeedDegrees())) },
			{ "drawScaleOn1000", static_cast<int>(std::lround(
				bullet->GetDrawScale() * 1000.0f)) },
			{ "windVelocityX", static_cast<int>(std::lround(bullet->GetWindAdjustedVelocityX())) },
			{ "baseDamage", bullet->GetBulletDamage() },
			{ "windDamage", bullet->GetWindAdjustedDamage() },
			{ "winterCorrosionDamage", bullet->GetWinterCorrosionDamage() },
			{ "plantOriginKind", static_cast<int>(bullet->mPlantDamageOrigin.kind) },
			{ "plantOriginLineage", bullet->mPlantDamageOrigin.kind
				== PlantDamageOriginKind::PLANT_LINEAGE
				? PlantTypeName(bullet->mPlantDamageOrigin.lineage) : "NONE" },
			{ "threepeaterMotion", bullet->IsThreepeaterMotion() },
			{ "targetsFlying", bullet->TargetsFlying() },
			{ "hitTorchwoodColumn", bullet->GetHitTorchwoodColumn() },
			{ "hitAuroraTorchwoodColumn", bullet->GetHitAuroraTorchwoodColumn() },
			{ "auroraHitCount", bullet->GetAuroraHitCount() },
			{ "auroraHitZombieIDs", bullet->GetAuroraHitZombieIDs() },
			{ "auroraPlayedHitSound", bullet->HasPlayedAuroraHitSound() },
			{ "piercedZombieCount", bullet->GetPiercedZombieCount() },
			{ "piercedZombieIDs", bullet->GetPiercedZombieIDs() },
			{ "workshopHeavyShot", bullet->IsWorkshopHeavyShot() },
			{ "workshopFlamedShot", bullet->IsWorkshopFlamedShot() },
			{ "workshopHitZombieIDs", bullet->GetWorkshopHitZombieIDs() },
            {"bambooHitIDs",bullet->GetBambooHitIDs()},
            {"lotus",bullet->SaveLotusState()},
            {"floodCharmed",bullet->GetFloodCharmed()},
			{ "spikeDamageRemainders", bullet->GetSpikeDamageRemainders() },
			{ "animatedPresentation", bullet->HasAnimatedPresentation() },
			{ "toxicFireball", bullet->IsToxicFireball() },
			{ "fromPool", bullet->IsFromPool() },
			{ "poolType", BulletTypeName(bullet->GetPoolType()) },
			{ "colliderEnabled", bullet->GetColliderComponent()
				&& bullet->GetColliderComponent()->mEnabled },
			{ "shadowEnabled", bulletShadow && bulletShadow->IsEnabled() },
			{ "shadowVisible", bulletShadow && bulletShadow->IsVisible() },
			{ "shadowLastDrawReady", bulletShadow && bulletShadow->IsLastDrawReady() },
			{ "shadowScaleXOn1000", bulletShadow ? static_cast<int>(std::lround(
				bulletShadow->GetScale().x * 1000.0f)) : 0 },
			{ "shadowScaleYOn1000", bulletShadow ? static_cast<int>(std::lround(
				bulletShadow->GetScale().y * 1000.0f)) : 0 },
			{ "shadowOffsetXOn1000", bulletShadow ? static_cast<int>(std::lround(
				bulletShadow->GetOffset().x * 1000.0f)) : 0 },
			{ "shadowOffsetYOn1000", bulletShadow ? static_cast<int>(std::lround(
				bulletShadow->GetOffset().y * 1000.0f)) : 0 },
			{ "lobbedMotion", bullet->IsLobbedMotion() },
			{ "polarWindMiss", bullet->IsPolarWindMiss() },
			{ "polarGuided", bullet->IsPolarGuided() },
			{ "thermalEndpointXInt", static_cast<int>(std::lround(
				bullet->GetThermalEndpointX())) },
			{ "thermalEndpointYInt", static_cast<int>(std::lround(
				bullet->GetThermalEndpointY())) },
			{ "thermalOriginalPlantID", bullet->GetThermalOriginalPlantID() },
			{ "targetsIceWall", bullet->TargetsIceWall() },
			{ "lobElapsedMs", static_cast<int>(std::lround(
				bullet->GetLobElapsed() * 1000.0f)) },
			{ "lobDurationMs", static_cast<int>(std::lround(
				bullet->GetLobDuration() * 1000.0f)) },
			{ "lobProgressOn1000", static_cast<int>(std::lround(
				bullet->GetLobProgress() * 1000.0f)) },
			{ "lobArcHeightOn1000", static_cast<int>(std::lround(
				bullet->GetLobArcHeight() * 1000.0f)) },
			{ "lobTargetXInt", static_cast<int>(std::lround(
				bullet->GetLobTarget().x)) },
			{ "lobTargetYInt", static_cast<int>(std::lround(
				bullet->GetLobTarget().y)) },
			{ "cobCannonMotion", bullet->IsCobCannonMotion() },
			{ "cobElapsedMs", static_cast<int>(std::lround(
				bullet->GetCobElapsed() * 1000.0f)) },
			{ "cobDurationMs", static_cast<int>(std::lround(
				bullet->GetCobDuration() * 1000.0f)) },
			{ "cobTargetRow", bullet->GetCobTargetRow() },
			{ "cobTargetXInt", static_cast<int>(std::lround(
				bullet->GetCobTarget().x)) },
			{ "cobTargetYInt", static_cast<int>(std::lround(
				bullet->GetCobTarget().y)) },
			{ "cobShadowScaleOn1000", static_cast<int>(std::lround(
				bullet->GetCobCannonShadowScaleForTesting() * 1000.0f)) },
		});
	}
	out["bulletCount"] = static_cast<int>(out["bullets"].size());
	out["peaBulletCount"] = peaBulletCount;
	out["forwardPeaBulletCount"] = forwardPeaBulletCount;
	out["backwardPeaBulletCount"] = backwardPeaBulletCount;
	out["snowPeaBulletCount"] = snowPeaBulletCount;
	out["fireballBulletCount"] = fireballBulletCount;
	out["toxicFireballBulletCount"] = toxicFireballBulletCount;
	out["toxicPeaBulletCount"] = toxicPeaBulletCount;
	out["auroraPeaBulletCount"] = auroraPeaBulletCount;
	out["spikeBulletCount"] = spikeBulletCount;
	out["starBulletCount"] = starBulletCount;
	out["starLeftBulletCount"] = starLeftBulletCount;
	out["starUpBulletCount"] = starUpBulletCount;
	out["starDownBulletCount"] = starDownBulletCount;
	out["starUpRightBulletCount"] = starUpRightBulletCount;
	out["starDownRightBulletCount"] = starDownRightBulletCount;
	out["starSpinningBulletCount"] = starSpinningBulletCount;
	out["cabbageBulletCount"] = cabbageBulletCount;
	out["meltSnowBulletCount"] = meltSnowBulletCount;
	out["saltCrystalBulletCount"] = saltCrystalBulletCount;
	out["melonBulletCount"] = melonBulletCount;
	out["winterMelonBulletCount"] = winterMelonBulletCount;
	out["kernelBulletCount"] = kernelBulletCount;
	out["butterBulletCount"] = butterBulletCount;
	out["basketballBulletCount"] = basketballBulletCount;
    std::sort(pressureXs.begin(),pressureXs.end());
    float pressureGap=0;
    if(pressureXs.size()>1) {
        pressureGap=pressureXs[1]-pressureXs[0];
        for(size_t i=2;i<pressureXs.size();++i) pressureGap=std::min(pressureGap,pressureXs[i]-pressureXs[i-1]);
    }
    out["pressureBulletCount"]=pressureXs.size(); out["pressureForwardCount"]=pressureForwardCount;
    out["pressureMinimumGapMilli"]=static_cast<int>(std::lround(pressureGap*1000));
	out["thermalPulseBulletCount"] = thermalPulseBulletCount;
	out["lobbedBulletCount"] = lobbedBulletCount;
	out["flyingTargetSpikeCount"] = flyingTargetSpikeCount;
	out["groundTargetSpikeCount"] = groundTargetSpikeCount;
	out["flyingTargetSpikePiercedZombieCount"] = flyingTargetSpikePiercedZombieCount;
	out["groundTargetSpikePiercedZombieCount"] = groundTargetSpikePiercedZombieCount;
	out["torchwoodProtectedPeaCount"] = torchwoodProtectedPeaCount;
	out["animatedBulletCount"] = animatedBulletCount;
	// 绝对 X 会随测试取证时点变化；整数化相对跨度用于稳定断言同帧同速弹丸。
	out["bulletXSpreadMilli"] = hasBulletX
		? static_cast<int>(std::lround((maxBulletX - minBulletX) * 1000.0f)) : 0;
	if (BulletPool* bulletPool = GameObjectManager::GetInstance().GetBulletPool()) {
		out["bulletPoolStorageCount"] = bulletPool->GetStorageCount();
		out["bulletPoolActiveCount"] = bulletPool->GetActiveCount();
		out["bulletPoolInactiveCount"] = bulletPool->GetInactiveCount();
		out["bulletPoolPeakCount"] = bulletPool->GetPeakCount();
		out["bulletPoolHitCount"] = bulletPool->GetHitCount();
		out["bulletPoolMissCount"] = bulletPool->GetMissCount();
		out["bulletPoolHitRateOn1000"] = static_cast<int>(std::lround(
			bulletPool->GetHitRate() * 1000.0f));
		out["bulletPoolActiveSlotsValid"] =
			bulletPool->HasConsistentActiveSlotsForTesting();
	}
	out["repeatingShootingHeadCount"] = repeatingShootingHeadCount;

	{
		SurvivalPerkManager& pm = board->GetPerkManager();
		nlohmann::json stacks;
		stacks["PLANT_DAMAGE_UP"]      = pm.GetStacks(PerkType::PLANT_DAMAGE_UP);
		stacks["ZOMBIE_HEALTH_UP"]     = pm.GetStacks(PerkType::ZOMBIE_HEALTH_UP);
		stacks["ZOMBIE_DAMAGE_RESIST"] = pm.GetStacks(PerkType::ZOMBIE_DAMAGE_RESIST);
		stacks["ZOMBIE_DAMAGE_UP"]     = pm.GetStacks(PerkType::ZOMBIE_DAMAGE_UP);
		stacks["ZOMBIE_INVULN_HITS"]   = pm.GetStacks(PerkType::ZOMBIE_INVULN_HITS);
		stacks["PLANT_REGEN"]          = pm.GetStacks(PerkType::PLANT_REGEN);
		stacks["PLANT_ATTACK_SPEED"]   = pm.GetStacks(PerkType::PLANT_ATTACK_SPEED);
		stacks["PLANT_DAMAGE_REDUCTION"] = pm.GetStacks(PerkType::PLANT_DAMAGE_REDUCTION);
		stacks["PLANT_SUN_BONUS"]        = pm.GetStacks(PerkType::PLANT_SUN_BONUS);
		stacks["PLANT_CARD_RECHARGE"]    = pm.GetStacks(PerkType::PLANT_CARD_RECHARGE);
		stacks["PLANT_MIST_REFINING"]    = pm.GetStacks(PerkType::PLANT_MIST_REFINING);
		stacks["PLANT_CORROSIVE_TOXIN"]  = pm.GetStacks(PerkType::PLANT_CORROSIVE_TOXIN);
		stacks["PLANT_UNYIELDING_ROOTS"] = pm.GetStacks(PerkType::PLANT_UNYIELDING_ROOTS);
		stacks["PLANT_DAMAGE_ECHO"]      = pm.GetStacks(PerkType::PLANT_DAMAGE_ECHO);
		stacks["ZOMBIE_FOG_BREAKOUT"]    = pm.GetStacks(PerkType::ZOMBIE_FOG_BREAKOUT);
		stacks["ZOMBIE_DEATH_RELAY"]     = pm.GetStacks(PerkType::ZOMBIE_DEATH_RELAY);
		stacks["ZOMBIE_DEVOUR_REPAIR"]   = pm.GetStacks(PerkType::ZOMBIE_DEVOUR_REPAIR);
		stacks["ZOMBIE_ARMOR_BREAK_RUSH"] = pm.GetStacks(PerkType::ZOMBIE_ARMOR_BREAK_RUSH);
		nlohmann::json perks;
		perks["stacks"]              = stacks;
		perks["zombieHealthMult"]    = pm.GetZombieHealthMultiplier();
		perks["zombieHealthOn100"]   = static_cast<int>(100.0 * pm.GetZombieHealthMultiplier() + 0.5);
		perks["plantDamageOn100"]    = pm.ScalePlantDamage(100);
		perks["damageToZombieOn100"] = pm.ScaleDamageToZombie(100);
		perks["damageToPlantOn100"]  = pm.ScaleDamageToPlant(100);
		perks["sunIncomeOn100"]      = pm.ScaleSunIncome(100);
		perks["zombieDamageMult"]    = pm.GetZombieDamageMultiplier();
		perks["zombieDamageOn100"]   = pm.ScaleZombieDamage(100);
		perks["zombieInvulnHits"]    = pm.GetZombieInvulnHits();
		perks["plantRegenPerPulse"]  = pm.GetPlantRegenPerPulse();
		perks["plantRegenCapOn300"]  = pm.GetPlantRegenHpCap(300);
		double asMult = pm.GetPlantAttackSpeedMultiplier();
		perks["plantAttackSpeedMult"] = asMult;                                  // 原始倍率
		perks["shootIntervalOn1500"]  = static_cast<int>(1500.0 / asMult + 0.5); // 整数化：1.5s 间隔被缩到多少 ms
		double rechargeMult = pm.GetPlantCardRechargeMultiplier();
		perks["plantCardRechargeMult"] = rechargeMult;
		perks["cardRechargeOn1000"] = static_cast<int>(1000.0 / rechargeMult + 0.5);
		perks["mistFuelMultiplierPct"] = static_cast<int>(std::lround(
			pm.GetMistFuelMultiplier() * 100.0));
		perks["plantDamageEchoHitCounter"] = board->GetPlantDamageEchoHitCounter();
		PerkOfferContext eligibilityContext;
		eligibilityContext.supportsPlanternMechanics = board->SupportsPlanternMechanics();
		const auto eligiblePlants = pm.AvailablePerks(
			PerkCategory::PLANT_BUFF, eligibilityContext, PerkRarity::COMMON);
		const auto eligibleZombies = pm.AvailablePerks(
			PerkCategory::ZOMBIE_CURSE, eligibilityContext, PerkRarity::COMMON);
		perks["mistRefiningEligible"] = std::find(eligiblePlants.begin(), eligiblePlants.end(),
			PerkType::PLANT_MIST_REFINING) != eligiblePlants.end();
		perks["fogBreakoutEligible"] = std::find(eligibleZombies.begin(), eligibleZombies.end(),
			PerkType::ZOMBIE_FOG_BREAKOUT) != eligibleZombies.end();
		out["perks"] = perks;
	}

	{
		nlohmann::json psel;
		psel["active"] = gs->IsPerkSelectActive();
		psel["offerCount"] = static_cast<int>(gs->GetCurrentPerkOffer().size());
		psel["currentPick"] = gs->GetPerkCurrentPick();
		psel["completedSteps"] = gs->GetPerkStepsCompleted();
		psel["completedPicks"] = gs->GetPerkPicksCompleted();
		psel["maxPicks"] = GameScene::SURVIVAL_PERK_PICKS_PER_ROUND;
		psel["refreshesRemaining"] = gs->GetPerkRefreshesRemaining();
		psel["maxRefreshes"] = GameScene::SURVIVAL_PERK_REFRESHES_PER_ROUND;
		nlohmann::json offers = nlohmann::json::array();
		int rarePlantOfferCount = 0;
		int conditionalOfferCount = 0;
		for (const PerkPairing& pr : gs->GetCurrentPerkOffer()) {
			const PerkInfo& plantInfo = SurvivalPerkManager::GetInfo(pr.plant);
			const PerkInfo& zombieInfo = SurvivalPerkManager::GetInfo(pr.zombie);
			if (plantInfo.rarity == PerkRarity::RARE) ++rarePlantOfferCount;
			if (plantInfo.condition != PerkCondition::NONE
				|| zombieInfo.condition != PerkCondition::NONE) ++conditionalOfferCount;
			offers.push_back({
				{ "plant", plantInfo.key },
				{ "zombie", zombieInfo.key },
				{ "plantRare", plantInfo.rarity == PerkRarity::RARE },
				{ "plantCondition", plantInfo.condition == PerkCondition::PLANTERN_MECHANICS
					? "PLANTERN_MECHANICS" : "NONE" },
				{ "zombieCondition", zombieInfo.condition == PerkCondition::PLANTERN_MECHANICS
					? "PLANTERN_MECHANICS" : "NONE" },
			});
		}
		psel["offers"] = offers;
		psel["rarePlantOfferCount"] = rarePlantOfferCount;
		psel["conditionalOfferCount"] = conditionalOfferCount;
		out["perkSelect"] = psel;
	}

	return true;
}
