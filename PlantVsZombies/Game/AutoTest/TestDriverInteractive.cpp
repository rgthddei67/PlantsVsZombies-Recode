#include "TestDriver.h"
#include "Game/Plant/PlanternRules.h"
#include "../../GameApp.h"
#include "../../DeltaTime.h"
#include "../SceneManager.h"
#include "../GameScene.h"
#include "../WorkshopScene.h"
#include "../CardSlotManager.h"
#include "../Sun.h"
#include "../Shovel.h"
#include "Game/Plant/ColdPineapple.h"
#include "Game/Plant/IceStorageNut.h"
#include <filesystem>
#include <stdexcept>

namespace {
	constexpr int kInboxPollMilliseconds = 100; // 空闲信箱每 100 毫秒检查一次，避免逐帧磁盘访问
	constexpr int kMaxRequestCommands = 64; // 每批操作上限，防止交互请求长时间占用主线程
	constexpr int kHumanObservationMilliseconds = 1000; // 真人记录每秒采样一次，不改场景步长或玩家输入
	constexpr int kMaxAdvanceSteps = 3600; // 一次最多推进 60 秒的固定步；游戏倍速仍按当前选择生效
	constexpr std::uintmax_t kMaxRequestBytes = 65536; // 单个指令文件最大 64 KiB

	/** 仅复制要求的观测字段；完整诊断数据仍由 BuildStateJson 维护。 */
	nlohmann::json Pick(const nlohmann::json& source, std::initializer_list<const char*> keys) {
		nlohmann::json result = nlohmann::json::object();
		for (const char* key : keys) if (source.contains(key)) result[key] = source[key];
		return result;
	}
}

void TestDriver::OnSceneUpdated() {
	if (mActive && mInteractiveReady && mHumanObservation) {
		++mSimulationSteps;
		const auto now = std::chrono::steady_clock::now();
		auto* current = SceneManager::GetInstance().GetCurrentScene();
		auto* scene = dynamic_cast<GameScene*>(current);
		auto* board = scene ? scene->GetBoard() : nullptr;
		auto* workshop = dynamic_cast<WorkshopScene*>(current);
		auto* world = workshop && workshop->GetBoard() ? &workshop->GetBoard()->GetWorkshop() : nullptr;
		const std::array workshopState = world ? std::array{static_cast<int>(world->State()), world->CompletedWaves(), world->Health()}
			: std::array{-1, -1, -1};
		const int serial = board ? board->mColdStorage.searchSerial : -1;
		const int phase = board ? static_cast<int>(board->GetState()) : -1;
		const bool trophy = board && board->mTrophySpawned;
		const bool changed = serial != mHumanLastDecision || phase != mHumanLastBoardState || trophy != mHumanLastTrophy
			|| workshopState != mHumanLastWorkshop;
		if (mHumanRecordingFailed || (!changed && now < mNextHumanObservation)) return;
		mHumanLastDecision = serial; mHumanLastBoardState = phase; mHumanLastTrophy = trophy;
		mHumanLastWorkshop = workshopState;
		mNextHumanObservation = now + std::chrono::milliseconds(kHumanObservationMilliseconds);
		// 决策和胜负边沿立即留证；过渡页只记场景名，不让记录中断主人的游戏。
		nlohmann::json state = {{"scene",current ? current->name : "none"}};
		if (board || world) state = BuildInteractiveState();
		const nlohmann::json record = {{"session",mSession},{"simulationSteps",mSimulationSteps},
			{"gameTimeSeconds",DeltaTime::GetTotalTime()},{"state",state}};
		std::ofstream output(std::filesystem::path(mLiveDir)/"observations.jsonl",std::ios::app);
		output << record.dump() << '\n'; output.flush();
		if (!output) {
			// 记录故障只停止采样，不中断真实对局；状态与日志明确显示证据缺失。
			mHumanRecordingFailed = true; Log("human observation write failed"); WriteStatus("waiting");
		}
		return;
	}
	if (mInteractiveReady && mAdvanceSteps > 0) {
		--mAdvanceSteps;
		++mSimulationSteps;
	}
}

void TestDriver::BeginInteractive() {
	mSession = std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
	mLiveDir = std::filesystem::absolute(std::filesystem::path(mOutDir) / ("live-" + mSession)).string();
	std::error_code error;
	std::filesystem::create_directories(mLiveDir, error);
	if (error) { Fail("interactive: cannot create mailbox: " + error.message()); return; }
	mInteractiveReady = true;
	mInteractiveBusy = false;
	Log("interactive ready: " + mLiveDir);
	PublishInteractiveReply();
}

void TestDriver::PollInteractive() {
	const auto now = std::chrono::steady_clock::now();
	if (now < mNextInboxPoll) return;
	mNextInboxPoll = now + std::chrono::milliseconds(kInboxPollMilliseconds);
	const auto nextId = mRequestId + 1;
	const auto path = std::filesystem::path(mLiveDir) / ("request_" + std::to_string(nextId) + ".json");
	std::error_code error;
	if (!std::filesystem::is_regular_file(path, error)) return;
	// 文件刚发布时可能被系统短暂占用；未取得读取句柄前不消费序号，也不把它误判为空 JSON。
	std::ifstream input(path);
	if (!input.is_open()) return;

	// 只消费严格递增的序号；旧文件保留作记录，重试不会再次落种或推进时间。
	mRequestId = nextId;
	mInteractiveResults = nlohmann::json::array();
	mInteractiveFullState = false;
	mInteractiveBusy = true;
	mCommands.clear();
	mIndex = 0;
	mFramesLeft = -1;
	mInputPhase = -1;
	mCaptureTicket = 0;
	mTimeoutAccum = 0.0f;
	try {
		if (std::filesystem::file_size(path) > kMaxRequestBytes) throw std::runtime_error("request_too_large");
		nlohmann::json request;
		input >> request;
		if (request.at("session").get<std::string>() != mSession
			|| request.at("id").get<uint64_t>() != nextId) throw std::runtime_error("session_or_id_mismatch");
		const auto& commands = request.at("commands");
		if (!commands.is_array() || commands.empty() || commands.size() > kMaxRequestCommands)
			throw std::runtime_error("invalid_commands");
		mInteractiveFullState = request.value("fullState", false);
		// 在执行任何操作前检查命令形状，避免 malformed 后半批造成不明确的部分提交。
		for (const auto& command : commands) {
			if (!command.is_object() || !command.contains("op") || !command["op"].is_string())
				throw std::runtime_error("invalid_command");
			if (command["op"] == "screenshot") {
				const auto name = command.value("name", "shot.png");
				if (name.empty() || name.find_first_of("/\\:") != std::string::npos
					|| std::filesystem::path(name).extension() != ".png")
					throw std::runtime_error("invalid_screenshot_name");
			}
		}
		for (const auto& command : commands) mCommands.push_back(command);
		WriteStatus("running");
	}
	catch (const std::exception& e) {
		mInteractiveResults.push_back({ {"ok", false}, {"reason", e.what()} });
		CompleteInteractive();
	}
}

bool TestDriver::ExecuteInteractive(const nlohmann::json& command) {
	const std::string op = command.at("op").get<std::string>();
	std::string reason;
	try {
		auto* scene = dynamic_cast<GameScene*>(SceneManager::GetInstance().GetCurrentScene());
		auto* manager = scene ? scene->GetCardSlotManager() : nullptr;
		if (mHumanObservation && op != "observe" && op != "quit") reason = "human_observation_read_only";
		else if (op == "advance") {
			if (mFramesLeft < 0) {
				if (!command.at("steps").is_number_integer()) throw std::runtime_error("steps_must_be_integer");
				const int steps = command.at("steps").get<int>();
				if (steps < 0 || steps > kMaxAdvanceSteps) reason = "invalid_steps";
				else if (DeltaTime::IsPaused()) reason = "player_paused";
				else {
					mFramesLeft = steps;
					mAdvanceSteps = steps;
				}
			}
			if (mAdvanceSteps > 0) return false;
		}
		else if (op == "observe") { /* 请求结束时统一导出冻结局面。 */ }
		else if (op == "quit") mInteractiveQuit = true;
		else if (!manager || !manager->CanAcceptGameplayInput()
			|| scene->GetUIManager().GetActiveMessageBoxCount() != 0) reason = "gameplay_input_blocked";
        else if (op == "player_station_control") {
            // 使用玩家输入资格及正式原子设备事务，不改冷却、保护期或钱包。
            if(!scene->GetBoard()->TryChangeStationControl(command.at("device").get<int>(),command.at("value").get<int>(),true))
                reason="station_control_unavailable";
        }
        else if (op == "player_set_plantern_gear") {
            const int gear=command.at("gear").get<int>();
            if(gear<0 || gear>3 || !scene->GetBoard()->GetActivePlantern()) reason="plantern_unavailable";
            else scene->GetBoard()->SetPlanternGear(static_cast<PlanternGear>(gear));
        }
		else if (op == "player_activate_dawn_lotus") {
			if (!scene->GetBoard()->ActivateDawnLotusAt(command.at("row").get<int>(),command.at("col").get<int>()))
				reason = "dawn_lotus_unavailable";
			else Log("player activated dawn lotus");
		}
		else if (op == "player_fire_cob_cannon") {
			// 与手动点炮/选落点共用输入门禁；陪练不能跳过装填或直接创建爆炸。
			Board* board=scene->GetBoard();
			if (!board->BeginCobCannonTargeting(command.at("row").get<int>(),command.at("col").get<int>()))
				reason="cob_cannon_unavailable";
			else if (!board->FireTargetedCobCannonAt(Vector(command.at("x").get<float>(),command.at("y").get<float>()))) {
				board->CancelCobCannonTargeting(board->GetTargetingCobCannonID());
				reason="cob_target_unavailable";
			} else Log("player fired cob cannon");
		}
		else if (op == "player_activate_cold_pineapple") {
			auto* plant = dynamic_cast<ColdPineapple*>(scene->GetBoard()->GetNormalPlantAt(
				command.at("row").get<int>(),command.at("col").get<int>()));
			// 与玩家手动技能共用资格、冷却及付款，陪练不能直接写入领域时长。
			if (!plant || !plant->TryActivateManualAbility()) reason = "cold_pineapple_unavailable";
			else Log("player activated cold pineapple");
		}
		else if (op == "player_activate_ice_storage_nut") {
			auto* plant = dynamic_cast<IceStorageNut*>(scene->GetBoard()->GetNormalPlantAt(
				command.at("row").get<int>(),command.at("col").get<int>()));
			// 陪练与手动修复共用资格、冷却和原子付款；不直接加血或切换自动模式。
			if (!plant || !plant->TryActivateManualAbility()) reason = "ice_storage_nut_unavailable";
			else Log("player repaired ice storage nut");
		}
		else if (op == "player_plant") {
			for (const char* key : {"slot", "row", "col"})
				if (!command.at(key).is_number_integer()) throw std::runtime_error("plant_coordinates_must_be_integers");
			reason = manager->TryPlantFromSlot(command.at("slot").get<int>(),
				command.at("row").get<int>(), command.at("col").get<int>());
		}
		else if (op == "player_shovel") {
			Board* board = scene->GetBoard();
			const int row = command.at("row").get<int>(), col = command.at("col").get<int>();
			if (!board->GetCell(row, col)) reason = "invalid_cell";
			else {
				manager->DeselectCard();
				board->ActivateShovel();
				auto shovel = board->mShovel.lock();
				if (!shovel || !shovel->TryShovelAtPosition(board->GetCellCenterPosition(row, col))) reason = "no_shovel_target";
			}
		}
		else if (op == "temporal_interference") {
			if (!scene->GetBoard()->TryActivateTemporalInterference()) reason = "temporal_interference_unavailable";
		}
		else if (op == "buy_ice") {
			if (!scene->GetBoard()->BuyColdStorageIce(command.value("large",false))) reason = "order_unavailable";
		}
		else if (op == "collect_sun") {
			auto* sun = dynamic_cast<Sun*>(scene->GetBoard()->mEntityRegistry.GetCoin(command.at("id").get<int>()));
			auto* clickable = sun ? sun->GetClickable() : nullptr;
			if (!sun || !sun->IsActive() || sun->IsCollected() || !clickable
				|| !clickable->IsClickable || !clickable->onClick) reason = "sun_unavailable";
			else clickable->onClick(); // 复用玩家收集动画，阳光飞回后才记账。
		}
		else reason = "unsupported_operation";
	}
	catch (const std::exception& e) { reason = std::string("invalid_arguments: ") + e.what(); }
	if (!reason.empty()) Log("interactive " + op + " rejected: " + reason);
	mInteractiveResults.push_back({ {"op", op}, {"ok", reason.empty()}, {"reason", reason} });
	return true;
}

nlohmann::json TestDriver::BuildInteractiveState(bool fullState) {
	nlohmann::json full;
	auto* workshop = dynamic_cast<WorkshopScene*>(SceneManager::GetInstance().GetCurrentScene());
	if (!fullState && workshop && workshop->GetBoard())
		full = {{"scene", workshop->name}, {"workshop", workshop->GetBoard()->GetWorkshop().InspectSummary()}};
	else if (!BuildStateJson("interactive", full)) return {};
	if (fullState) return full;
	auto compact = Pick(full, {"scene", "boardState", "level", "levelName", "rows", "columns", "sun",
		"wave", "maxWave", "paused", "pauseMenuOpen", "cards", "suns", "weather", "trophy",
		"coldStorage", "weatherStation", "fog", "plantern", "advancedPauseEnabled", "background",
		"eliteScaredyShroomsPlanted", "eliteScaredyShroomTotalPlantLimit",
		"plantCount", "zombieCount", "mowerCount", "mowers", "movingMowerCount", "skySunCountdownMs", "nextWaveCountdownMs", "cells", "testAudio",
		"cobLaunchSoundRequestCount"});
	for (const char* key : {"plants", "zombies"}) {
		compact[key] = nlohmann::json::array();
		if (full.contains(key)) for (const auto& entity : full[key]) {
			compact[key].push_back(Pick(entity, {"id", "type", "row", "col", "xInt", "yInt", "health",
				"hasHead", "isDying", "dancePhase", "danceRemainingMs", "danceFollowers",
				"maxHealth", "bodyHealth", "bodyMaxHealth", "countableExecutionHealth", "sleeping", "squished",
				"iceRemainingMs", "iceBatches", "nextIceYieldOn1000", "engineerFull", "engineerProtectionUses",
				"engineerReloadMs", "clockPhase", "clockRemainingMs",
				"catapultPhase", "catapultBasketballs", "catapultPhaseRemainingMs",
				"dawnEnergyOn1000", "dawnFullyCharged", "dawnCanActivate",
				"pineappleReady", "pineappleAffordable", "pineappleActiveMs", "pineappleCooldownMs",
				"nutReady", "nutAffordable", "nutCooldownMs", "nutAutomatic", "wakeUpTimeMs",
				"growthShots", "puffDamage", "shootIntervalMs", "fogObscured", "mistFuelReward",
				"cobPhase", "cobShotLaunched", "cobTargetRow", "cobTargetXInt", "cobTargetYInt", "cobBlastTargetable", "publicCobAim"}));
		}
	}
	// 已提交炮弹的公开落点让陪练避免连续把多门炮交在同一群即将死亡的目标上。
	compact["cobFlights"]=nlohmann::json::array();
	if (const auto bullets = full.find("bullets"); bullets != full.end()) {
		for (const auto& bullet : *bullets) if (bullet.value("cobCannonMotion", false))
			compact["cobFlights"].push_back(Pick(bullet, {"cobTargetRow", "cobTargetXInt", "cobTargetYInt"}));
	}
	// 工坊有独立的状态投影，试玩交给真人时也能读取难度、阶段和开波预告。
	if (const auto workshop = full.find("workshop"); workshop != full.end())
		compact["workshop"] = *workshop;
	// 冷却与资金由卡本身导出；legalCells 只说明当前地形/占位资格，不能代替交易时复核。
	auto* scene = dynamic_cast<GameScene*>(SceneManager::GetInstance().GetCurrentScene());
	if (scene && scene->GetCardSlotManager() && compact.contains("cards")) {
		const auto& cards = scene->GetCardSlotManager()->GetCards();
		for (size_t slot = 0; slot < cards.size() && slot < compact["cards"].size(); ++slot) {
			auto& cardState = compact["cards"][slot];
			cardState["slot"] = slot;
			cardState["legalCells"] = nlohmann::json::array();
			cardState["counterVacantCells"] = nlohmann::json::array();
			if (!cards[slot] || cards[slot]->GetGameplayPlantType() == PlantType::PLANT_CARRYVINE) continue;
			const auto type = cards[slot]->GetGameplayPlantType();
			const bool counter = type == PlantType::PLANT_JALAPENO || type == PlantType::PLANT_CHERRYBOMB
				|| type == PlantType::PLANT_DOOMSHROOM;
			for (int row = 0; row < scene->GetBoard()->mRows; ++row)
				for (int col = 0; col < scene->GetBoard()->mColumns; ++col) {
					if (scene->GetBoard()->CanPlantAt(cards[slot]->GetGameplayPlantType(), row, col))
						cardState["legalCells"].push_back({row, col});
					// 只公开本方铲一株后的地形资格，不含隐藏僵尸或 AI 预测结果。
					else if (counter && scene->GetBoard()->CanForecastCounterAt(type,row,col))
						cardState["counterVacantCells"].push_back({row,col});
				}
		}
	}
	return compact;
}

void TestDriver::PublishInteractiveReply() {
	const auto state = BuildInteractiveState(mInteractiveFullState);
	if (!mActive) return;
	const nlohmann::json response = {
		{"session", mSession}, {"id", mRequestId}, {"simulationSteps", mSimulationSteps},
		{"gameTimeSeconds", DeltaTime::GetTotalTime()},
		{"waiting", !mInteractiveQuit}, {"results", mInteractiveResults}, {"state", state}
	};
	const auto path = std::filesystem::path(mLiveDir) / ("response_" + std::to_string(mRequestId) + ".json");
	const auto temporary = path.string() + ".tmp";
	try {
		{ std::ofstream output(temporary); output << response.dump(); output.close();
			if (!output) throw std::runtime_error("response_write_failed"); }
		std::filesystem::rename(temporary, path); // 独立序号文件只发布一次，客户端不会读到半份 JSON。
		WriteStatus(mInteractiveQuit ? "stopping" : "waiting");
	}
	catch (const std::exception& e) { Fail(std::string("interactive: ") + e.what()); }
}

void TestDriver::CompleteInteractive() {
	mInteractiveBusy = false;
	PublishInteractiveReply();
	if (mActive && mInteractiveQuit) Finish();
}
