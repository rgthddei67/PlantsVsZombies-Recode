#include "WorkshopScene.h"
#include "Workshop/WorkshopText.h"
#include "../GameApp.h"
#include <algorithm>
#include <cmath>
#include <format>

namespace {
const glm::vec4 kTaskPaper{240, 230, 191, 255}; // 委托板底色
const glm::vec4 kTaskInk{62, 54, 36, 255}; // 任务正文颜色
const glm::vec4 kTaskGreen{59, 102, 47, 255}; // 达标及标题颜色
void TaskText(const std::string& text, float x, float y, int size = 16, glm::vec4 color = kTaskInk) {
    GameAPP::GetInstance().DrawText(text, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}
std::string TimeLabel(float seconds) {
    const int value = static_cast<int>(std::ceil(seconds));
    return std::format("{:02}:{:02}", value / 60, value % 60);
}
std::string TaskName(const Workshop::Commission& c) {
    std::string name = Workshop::CommissionDifficultyName(c.difficulty);
    if (c.startupDelivery) return "戴夫急需 · 配送补贴";
    if (!c.IsBattle()) return name + " · " + Workshop::CommissionGoalName(c.goal);
    const auto& rules = Workshop::DescribeChallenge(c.challenge);
    return name + rules.stageName + " · " + rules.name;
}
std::string TaskReward(const Workshop::Commission& c) {
    return std::format("{}阳光", c.sunReward) + (c.reactorKits ? std::format("＋{}核电包", c.reactorKits) : "")
        + (c.blueprint == Workshop::Blueprint::Count ? "" : std::string("＋") + Workshop::BlueprintName(c.blueprint) + "蓝图");
}
// 左侧已接条目只保留冻结的挑战，目标波由右栏的正式任务持有。
std::string BattleSummary(const Workshop::World& world, const Workshop::Commission& commission) {
    const auto& rules = Workshop::DescribeChallenge(commission.challenge);
    const auto schedule = world.CommissionSchedule(commission);
    if (rules.TeamSize() && schedule)
        return std::format("第{}波 · {}只 · 委托精英{}只", commission.targetWave, schedule->spawnCount, rules.TeamSize());
    auto text = schedule ? std::format("第{}波 · {}→{}只", commission.targetWave, schedule->baseCount, schedule->spawnCount)
        : commission.targetWave > 0 ? std::format("第{}波 · 旧档无排期记录", commission.targetWave)
        : std::string("已接取");
    if (rules.movement > 1) text += std::format(" · 移速×{:g}", rules.movement);
    return text;
}
// 保留至多两位小数；实际抽取始终使用完整权重。
std::string DisplayPercent(double value) {
    auto text = std::format("{:.2f}", value);
    text.erase(text.find_last_not_of('0') + 1);
    if (text.back() == '.') text.pop_back();
    return text;
}
}

void WorkshopScene::CloseCommissions() {
    if (mCommissionsDialog) mCommissionsDialog->Close();
    mCommissionsDialog.reset(); mCommissionNotice.clear();
}

/** 面板只接管输入；刷新由守波结算驱动，任务时限由袭击 Tick 推进。 */
void WorkshopScene::OpenCommissions() {
    if (mLoadFailed || (mCommissionsDialog && mCommissionsDialog->IsActive())) return;
    CancelMapGesture(); ClearFrontPreview(); mTooltipLines.clear();
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(1020, 560);
    builder.Button("返回", Vector(934, 39), Vector(100, 32), 16, [this] { CloseCommissions(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    for (int i = 0; i < Workshop::CommissionOfferCount; ++i) {
        const float x = 65 + i % 2 * 318.0f, y = 133 + i / 2 * 126.0f;
        builder.Button("接取", Vector(x + 198, y + 79), Vector(92, 30), 15,
            [this, i] { SubmitAction("commission_accept", i); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    }
    for (int i = 0; i < Workshop::CommissionActiveLimit; ++i) {
        const float y = 133 + i * 174.0f;
        builder.Button("领取奖励", Vector(728, y + 124), Vector(128, 30), 15,
            [this, i] { SubmitAction("commission_claim", i); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
        builder.Button("放弃", Vector(904, y + 124), Vector(106, 30), 15,
            [this, i] {
                const auto& active = World().Tasks().Active();
                if (i >= static_cast<int>(active.size())) return;
                const auto id = active[i].id;
                mDismissibleDialog = GameMessageBox::Builder(Vector(550, 300)).Title("放弃委托？").Message("进度将清除，本次不能重新接取。\n若挑战已经开波，本波强化仍持续到结束。")
                    .Button("取消", Vector(0, 0), Vector(130, 40), 17, [] {})
                    .Button("确认放弃", Vector(0, 0), Vector(170, 40), 17, [this, id] {
                        const auto& current = World().Tasks().Active();
                        for (size_t at = 0; at < current.size(); ++at) if (current[at].id == id) { SubmitAction("commission_abandon", static_cast<int>(at)); break; }
                    }).Show();
            }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    }
    for (int i = 0; i < Workshop::CommissionOfferCount; ++i) {
        const float x = 65 + i % 2 * 318.0f, y = 133 + i / 2 * 126.0f;
        builder.Button("详情", Vector(x + 116, y + 79), Vector(75, 30), 14,
            [this, i] { OpenCommissionDetails(i); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    }
    for (int i = 0; i < Workshop::CommissionActiveLimit; ++i)
        builder.Button("详情", Vector(970, 140 + i * 174.0f), Vector(55, 27), 13,
            [this, i] { OpenCommissionDetails(i, true); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("词条奖池", Vector(780, 39), Vector(132, 32), 15,
        [this] { OpenCommissionDetails(-1); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    mCommissionsDialog = builder.Show();
    for (int i = 0; i < 20; ++i) {
        mCommissionsDialog->GetButton(i)->SetTextColor(glm::vec4(255, 228, 142, 255));
        mCommissionsDialog->GetButton(i)->SetHoverTextColor(glm::vec4(255, 250, 201, 255));
    }
    mCommissionsDialog->SetCustomDraw([this](Graphics* g) { DrawCommissions(g); });
    RefreshCommissions();
}

void WorkshopScene::RefreshCommissions() {
    if (!mCommissionsDialog || !mCommissionsDialog->IsActive()) return;
    const auto& tasks = World().Tasks();
    const auto firstOfferId = tasks.Offers().front().id;
    if (firstOfferId != mDisplayedFirstOfferId) {
        // 松手只能作用于按下时的报价；换批也会替换详情按钮指向的委托。
        for (int i = 0; i < Workshop::CommissionOfferCount; ++i) {
            mCommissionsDialog->GetButton(1 + i)->ForceResetHoverState();
            mCommissionsDialog->GetButton(11 + i)->ForceResetHoverState();
        }
        mDisplayedFirstOfferId = firstOfferId;
    }
    for (int i = 0; i < Workshop::CommissionOfferCount; ++i) {
        const bool available = tasks.Offers()[i].status == Workshop::CommissionStatus::Offered;
        mCommissionsDialog->GetButton(1 + i)->SetText(available ? "接取" : "已接取");
        mCommissionsDialog->GetButton(1 + i)->SetEnabled(tasks.CanAccept(i) && World().State() != Workshop::Phase::Dead);
    }
    for (int i = 0; i < Workshop::CommissionActiveLimit; ++i) {
        const bool exists = i < static_cast<int>(tasks.Active().size());
        mCommissionsDialog->GetButton(7 + i * 2)->SetEnabled(exists && tasks.Active()[i].status == Workshop::CommissionStatus::Ready && World().State() != Workshop::Phase::Dead);
        mCommissionsDialog->GetButton(8 + i * 2)->SetEnabled(exists && World().State() != Workshop::Phase::Dead);
        mCommissionsDialog->GetButton(17 + i)->SetEnabled(exists);
    }
}

void WorkshopScene::DrawCommissions(Graphics* g) {
    const auto& tasks = World().Tasks();
    g->FillRect(40, 20, 1020, 560, glm::vec4(93, 68, 40, 255));
    g->FillRect(48, 28, 1004, 544, kTaskPaper);
    TaskText("戴夫委托", 65, 42, 25, kTaskGreen);
    TaskText(std::format("距刷新还需守住 {} 波 · 每 {} 波更新", tasks.RefreshWavesRemaining(World().CompletedWaves()), Workshop::CommissionRefreshWaves), 295, 48, 17, kTaskGreen);
    TaskText(Workshop::FormatText("commission.limits", std::floor(World().Energy())), 65, 83, 14);
    TaskText(std::format("已接取 {}/{}", tasks.ActiveCount(), Workshop::CommissionActiveLimit), 728, 110, 17, kTaskGreen);
    for (int i = 0; i < Workshop::CommissionOfferCount; ++i) {
        const auto c = tasks.Offers()[i].ForTargetWave(World().NextCommissionWave());
        const float x = 65 + i % 2 * 318.0f, y = 133 + i / 2 * 126.0f;
        g->FillRect(x, y, 304, 116, glm::vec4(225, 216, 175, 255));
        TaskText(TaskName(c), x + 10, y + 8, 18, kTaskGreen);
        TaskText(c.IsBattle() ? BattleSummary(World(), c)
            : std::format("目标 {} · 限时 {}", c.target, TimeLabel(c.remaining)), x + 10, y + 36, 13);
        TaskText(TaskReward(c), x + 10, y + 59, 12);
        if (c.IsBattle() && c.difficulty == 2 && c.status == Workshop::CommissionStatus::Offered) {
            const double legendary = tasks.TraitDropPercents(c.targetWave)[2];
            TaskText(legendary > 0 ? std::format("传奇 · {}%", DisplayPercent(legendary)) : "传奇已集齐", x + 10, y + 87, 12, glm::vec4(144, 80, 20, 255));
        }
        mCommissionsDialog->GetButton(1 + i)->Draw(g);
        mCommissionsDialog->GetButton(11 + i)->Draw(g);
    }
    for (int i = 0; i < Workshop::CommissionActiveLimit; ++i) {
        const float y = 133 + i * 174.0f;
        g->FillRect(715, y, 319, 164, glm::vec4(216, 222, 176, 255));
        if (i >= static_cast<int>(tasks.Active().size())) { TaskText("空闲名额 · 从左侧接取委托", 728, y + 35, 17, kTaskGreen); continue; }
        const auto& c = tasks.Active()[i];
        TaskText(TaskName(c), 728, y + 9, 17, kTaskGreen);
        TaskText(c.IsBattle() ? BattleSummary(World(), c) : std::format("进度 {} / {}", c.progress, c.target), 728, y + 38, 16);
        TaskText(c.status == Workshop::CommissionStatus::Ready ? "已完成 · 可领取奖励"
            : c.status == Workshop::CommissionStatus::Expired ? "已失败 · 本次奖励失效"
            : c.IsBattle() ? "只限目标波 · 开波后强化不撤销" : "剩余 " + TimeLabel(c.remaining), 728, y + 65, 13);
        TaskText(TaskReward(c), 728, y + 87, 12);
        if (c.trait != Workshop::Trait::Count) {
            const auto& trait = Workshop::DescribeTrait(c.trait);
            TaskText(std::string(Workshop::TraitRarityName(trait.rarity)) + "词条：" + trait.name, 728, y + 105, 12,
                trait.rarity == 2 ? glm::vec4(153, 83, 16, 255) : trait.rarity == 1 ? glm::vec4(115, 58, 133, 255) : kTaskGreen);
        }
        else if (c.IsBattle() && c.difficulty == 2 && c.status == Workshop::CommissionStatus::Ready)
            TaskText("本次未抽中词条", 728, y + 105, 12);
        else if (c.IsBattle() && c.difficulty == 2 && c.status == Workshop::CommissionStatus::Running) {
            const auto chances = tasks.TraitDropPercents(c.targetWave);
            TaskText(std::format("词条掉率 {}%", DisplayPercent(chances[0] + chances[1] + chances[2])), 728, y + 105, 12);
        }
        mCommissionsDialog->GetButton(7 + i * 2)->Draw(g);
        mCommissionsDialog->GetButton(8 + i * 2)->Draw(g);
        mCommissionsDialog->GetButton(17 + i)->Draw(g);
    }
    const int nextBatch = World().CompletedWaves() + tasks.RefreshWavesRemaining(World().CompletedWaves()) + 1;
    TaskText(Workshop::FormatText("commission.odds", tasks.HardOfferChance(), nextBatch,
        Workshop::BlueprintDropPercent(0, nextBatch), Workshop::BlueprintDropPercent(1, nextBatch), Workshop::BlueprintDropPercent(2, nextBatch)), 65, 520, 13);
    TaskText(mCommissionNotice.empty() ? Workshop::Text("commission.blueprint_hint") : mCommissionNotice, 65, 545, 13, kTaskGreen);
    mCommissionsDialog->GetButton(0)->Draw(g);
    mCommissionsDialog->GetButton(19)->Draw(g);
}

/** 详情在接取前展示整套挑战、实际奖励与完整稀有奖池，显示当前基地层数。 */
void WorkshopScene::OpenCommissionDetails(int index, bool active) {
    const auto& tasks = World().Tasks();
    if (active && (index < 0 || index >= static_cast<int>(tasks.Active().size()))) return;
    if (!active && index >= Workshop::CommissionOfferCount) return;
    const bool hasTask = index >= 0;
    auto commission = hasTask ? (active ? tasks.Active()[index] : tasks.Offers()[index].ForTargetWave(World().NextCommissionWave()))
                              : Workshop::Commission{};
    if (commission.status == Workshop::CommissionStatus::Taken) {
        const auto signedTask = std::ranges::find(tasks.Active(), commission.id, &Workshop::Commission::id);
        if (signedTask != tasks.Active().end()) commission = *signedTask;
    }
    auto dialog = GameMessageBox::Builder(Vector(550, 300)).Panel(1020, 560)
        .Button("返回", Vector(932, 36), Vector(100, 32), 16, [] {}, ResourceKeys::Textures::IMAGE_BUTTONSMALL).Show();
    mDismissibleDialog = dialog;
    dialog->GetButton(0)->SetTextColor(glm::vec4(255, 228, 142, 255));
    dialog->SetCustomDraw([this, hasTask, commission, weak = std::weak_ptr<GameMessageBox>(dialog)](Graphics* g) {
        g->FillRect(40, 20, 1020, 560, glm::vec4(93, 68, 40, 255));
        g->FillRect(48, 28, 1004, 544, kTaskPaper);
        TaskText(hasTask ? TaskName(commission) : "本基地工坊词条", 68, 43, 23, kTaskGreen);
        std::vector<std::string> lines;
        if (hasTask) {
            lines.push_back(TaskReward(commission));
            if (commission.blueprint != Workshop::Blueprint::Count) lines.emplace_back(Workshop::Text("commission.blueprint_free_use"));
            if (commission.IsBattle()) {
                const bool elite = Workshop::DescribeChallenge(commission.challenge).TeamSize() > 0;
                if (!elite || !commission.targetWave) lines.push_back(BattleSummary(World(), commission));
                if (const auto schedule = World().CommissionSchedule(commission)) {
                    const auto forecast = World().AssaultForecast(commission.targetWave, *schedule);
                    const auto split = forecast.find('\n');
                    lines.push_back(forecast.substr(0, split));
                    if (split != std::string::npos) lines.push_back(forecast.substr(split + 1));
                }
                const auto effects = Workshop::ChallengeEffects(commission.challenge, commission.targetWave);
                lines.insert(lines.end(), effects.begin(), effects.end());
                if (!elite) lines.emplace_back(Workshop::Text("commission.battle_duration"));
                if (commission.targetWave > World().CompletedWaves()) {
                    auto append = [&](const std::string& forecast) {
                        for (size_t start = 0; start < forecast.size();) {
                            const auto end = forecast.find('\n', start);
                            lines.push_back(forecast.substr(start, end - start));
                            if (end == std::string::npos) break;
                            start = end + 1;
                        }
                    };
                    if (elite) append(World().EliteForecast(commission.targetWave, commission.challenge));
                    append(World().FormationForecast(commission.targetWave, commission.challenge));
                }
                lines.emplace_back(Workshop::Text("commission.battle_forfeit"));
                lines.emplace_back(Workshop::Text("commission.battle_retry"));
            } else {
                lines.push_back(Workshop::FormatText("commission.economy_target", commission.target, TimeLabel(commission.timeLimit)));
                lines.emplace_back(Workshop::Text("commission.economy_clock"));
            }
            if (commission.trait != Workshop::Trait::Count) lines.push_back(std::string("已抽中：") + Workshop::DescribeTrait(commission.trait).name);

        } else {
            const auto b = World().Tasks().Bonuses();
            lines = {std::format("当前火力×{:.2f} · 植物生命×{:.2f}", b.damage, b.health),
                std::format("加工×{:.2f} · 电容×{:.2f} · 产阳×{:.2f}", b.production, b.power, b.sunshine),
                Workshop::Text("commission.common_limit"), Workshop::Text("commission.rare_limit"), Workshop::Text("commission.stacking"),
                Workshop::Text("commission.base_only")};
        }
        float y = 94;
        // 协攻还会逐路列出到场时刻，最长的委托也要给下边框留出余量。
        const float spacing = std::min(29.f, 450.f / std::max(1, static_cast<int>(lines.size()) - 1));
        for (const auto& line : lines) { TaskText(line, 68, y, 14); y += spacing; }
        if (commission.IsBattle() && commission.difficulty == 2 && commission.status == Workshop::CommissionStatus::Taken) {
            // 已领奖或放弃，任务板只留下占位；没有目标波可供还原历史掉率。
            TaskText(Workshop::Text("commission.closed_pool"), 560, 92, 17, kTaskGreen);
        } else {
            const int rewardWave = commission.IsBattle() && commission.difficulty == 2 ? commission.targetWave : World().NextCommissionWave();
            const auto chances = World().Tasks().TraitDropPercents(rewardWave);
            const double total = chances[0] + chances[1] + chances[2];
            TaskText(Workshop::FormatText("commission.pool", rewardWave, DisplayPercent(total)), 560, 92, 17, kTaskGreen);
            TaskText(Workshop::FormatText("commission.trait_odds", DisplayPercent(chances[0]), DisplayPercent(chances[1]),
                DisplayPercent(chances[2]), DisplayPercent(100 - total)), 560, 119, 14);
        }
        for (int i = 0; i < Workshop::TraitCount; ++i) {
            const auto trait = static_cast<Workshop::Trait>(i); const auto& d = Workshop::DescribeTrait(trait);
            const float top = 151 + i * 40.0f;
            const auto color = d.rarity == 2 ? glm::vec4(153, 83, 16, 255) : d.rarity == 1 ? glm::vec4(115, 58, 133, 255) : kTaskGreen;
            TaskText(std::format("{} · {}  {}/{}", Workshop::TraitRarityName(d.rarity), d.name, World().Tasks().Traits()[i], Workshop::TraitLimit(trait)), 560, top, 14, color);
            TaskText(Workshop::Text(d.descriptionKey), 560, top + 18, 12);
        }
        TaskText(Workshop::Text("commission.pool_full"), 560, 522, 12);
        TaskText(Workshop::Text("commission.pool_roll"), 560, 545, 11);
        if (auto box = weak.lock()) box->GetButton(0)->Draw(g);
    });
}
