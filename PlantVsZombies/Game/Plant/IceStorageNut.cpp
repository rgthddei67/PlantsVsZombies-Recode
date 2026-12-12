#include "IceStorageNut.h"
#include "Game/Workshop/Workshop.h"
#include "Game/Board/Board.h"
#include "ResourceManager.h"
#include "Graphics.h"
#include "DeltaTime.h"
#include <cmath>

using namespace IceStorageNutRules;

void IceStorageNut::SetupPlant()
{
	WallNut::SetupPlant();
	mPlantHealth = mPlantMaxHealth = kHealth;
	InvalidateDamageTexture();
	UpdateTexture(false);
}

const std::string& IceStorageNut::GetBodyTextureKey() const
{
	static const std::string key = "IMAGE_ICESTORAGENUT_BODY";
	return key;
}

const std::string& IceStorageNut::GetCrackedTextureKey(int stage) const
{
	static const std::string first = "IMAGE_ICESTORAGENUT_CRACKED1", second = "IMAGE_ICESTORAGENUT_CRACKED2";
	return stage >= 2 ? second : first;
}

/** 加速修复能力冷却，保护窗口仍按普通游戏秒推进。 */
void IceStorageNut::Update()
{
	if (!mIsPreview && mBoard && mBoard->GetState() == BoardState::GAME && !DeltaTime::IsPaused()
        && (!mBoard->IsWorkshop() || mBoard->GetWorkshop().State() == Workshop::Phase::Assault)) {
		const float delta = DeltaTime::GetDeltaTime();
		mCooldownRemaining = std::max(0.0f, mCooldownRemaining - delta * GetIndependentActionSpeedMultiplier());
		mProtection.Advance(delta);
	}
	WallNut::Update();
	UpdateProtectionAppearance();
}

void IceStorageNut::TakeDamage(int damage, DamageSource source)
{
	const int before = mPlantHealth;
	WallNut::TakeDamage(damage, source);
	// 复用词条缩放和统一免伤链；被免掉的伤害、致死伤害都不能触发护体。
	if (!IsActive() || mPlantHealth <= 0) return;
	mProtection.RecordDamage(static_cast<float>(before - mPlantHealth));
	UpdateProtectionAppearance();
}

void IceStorageNut::UpdateProtectionAppearance()
{
	mAnimator->SetTrackColor("anim_face", IsDamageImmune()
		? SDL_Color{150, 225, 255, 255} : SDL_Color{255, 255, 255, 255});
}

void IceStorageNut::PlantUpdate()
{
	WallNut::PlantUpdate();
	// 自动挡只购买完整的一千生命；手动挡仍可为紧急保命主动补少量血。
	if (mAutomatic && mPlantMaxHealth - mPlantHealth >= kRepairHealth) TryActivate();
}

bool IceStorageNut::IsReadyToActivate() const
{
	// 工坊袭击暂停时仍可手动维修。自动修复和冷却由战斗更新驱动，暂停时不推进。
	return mBoard && mBoard->GetState() == BoardState::GAME && !mBoard->mTrophySpawned
		&& (mBoard->IsWorkshop() ? mBoard->GetWorkshop().State() == Workshop::Phase::Assault : !DeltaTime::IsPaused())
		&& !mIsPreview && IsActive() && !IsSquished()
		&& !IsBungeeTargeted() && !IsActionPaused() && mPlantHealth > 0
		&& mPlantHealth < mPlantMaxHealth && mCooldownRemaining <= 0.0f;
}

bool IceStorageNut::CanAffordActivation() const
{
	return mBoard && (mBoard->IsWorkshop() ? mBoard->GetWorkshop().CanRepair(mRow, kRepairSun) : mBoard->IsColdStorage()
		? mBoard->mColdStorage.playerIce >= mBoard->GetPlantAbilityIceCost(kRepairIce) : mBoard->GetSun() >= kRepairSun);
}

bool IceStorageNut::TryActivate()
{
	if (!IsReadyToActivate()) return false;
    const bool paid = mBoard->IsWorkshop() ? mBoard->GetWorkshop().SpendRepair(mRow, kRepairSun)
        : mBoard->TrySpendPlantAbilityResource(kRepairIce, kRepairSun);
    if (!paid) return false;
	mPlantHealth = std::min(mPlantMaxHealth, mPlantHealth + kRepairHealth);
	mCooldownRemaining = kRepairCooldown;
	UpdateTexture(false);
	SetGlowingTimer(0.25f);
	AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_BLEEP, 0.35f);
	return true;
}

std::string IceStorageNut::GetManualAbilityDescription() const
{
	return mBoard && mBoard->IsColdStorage()
		? "每次" + std::to_string(mBoard->GetPlantAbilityIceCost(kRepairIce)) + "冰块 · 恢复1000生命"
		: "每次" + std::to_string(kRepairSun) + (mBoard && mBoard->IsWorkshop() ? "阳光＋本路1维修包 · 恢复1000生命" : "阳光 · 恢复1000生命");
}

bool IceStorageNut::TakeCrushImpact()
{
	if (!IsActive() || mIsPreview || IsSquished() || IsBungeeTargeted() || IsIceSealed()) return false;
	const int before = mPlantHealth;
	TakeDamage(kCrushDamage, DamageSource::ZOMBIE);
	if (!IsActive() || mPlantHealth <= 0 || mPlantHealth == before) return false;
	UpdateTexture();
	AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_BONK, 0.5f);
	return true;
}

void IceStorageNut::ResolveGargantuarSmash()
{
	TakeCrushImpact();
}

VehicleCrushResponse IceStorageNut::ResolveVehicleCrush()
{
	const bool struck = TakeCrushImpact();
	// 存活时继续挡车；只在实际承伤后推退，由车辆重新接近形成两次接触的间隔。
	return {OccupiesGridSlot(), struck ? kVehicleRetreatCells * CELL_COLLIDER_SIZE_X : 0.0f};
}

void IceStorageNut::Draw(Graphics* g)
{
	WallNut::Draw(g);
	if (!g || mIsPreview || !IsActive() || IsSquished()) return;
	const Vector p = GetPosition();
	const glm::vec4 cyan(150, 245, 255, 255);
	if (IsDamageImmune()) {
		g->DrawText("无敌", ResourceKeys::Fonts::FONT_FZCQ, 14, cyan, p.x - 14, p.y - 62);
	}
	const char* label = mAutomatic ? "自动修复" : "手动修复";
	g->DrawText(label, ResourceKeys::Fonts::FONT_FZCQ, 12, cyan, p.x - 25, p.y + 29);
	const float timer = mCooldownRemaining / kRepairCooldown;
	if (timer > 0) {
		g->FillRect(p.x - 25, p.y + 46, 50, 5, glm::vec4(25, 55, 65, 230));
		g->FillRect(p.x - 24, p.y + 47, 48 * timer, 3, cyan);
	}
}

void IceStorageNut::SaveExtraData(nlohmann::json& j) const
{
	WallNut::SaveExtraData(j);
	j["nutRepairCooldown"] = mCooldownRemaining;
	j["nutAutomatic"] = mAutomatic;
	j["nutProtection"] = {{"invulnerable", mProtection.invulnerable}, {"cooldown", mProtection.cooldown},
		{"hits", nlohmann::json::array()}};
	for (const auto& hit : mProtection.hits) {
		j["nutProtection"]["hits"].push_back({{"remaining", hit.remaining}, {"damage", hit.damage}});
	}
}

void IceStorageNut::LoadExtraData(const nlohmann::json& j)
{
	WallNut::LoadExtraData(j);
	const float cooldown = j.value("nutRepairCooldown", 0.0f);
	mCooldownRemaining = std::isfinite(cooldown) ? std::clamp(cooldown, 0.0f, kRepairCooldown) : 0.0f;
	mAutomatic = j.value("nutAutomatic", false);
	mProtection = {};
	if (j.contains("nutProtection") && j["nutProtection"].is_object()) {
		const auto& state = j["nutProtection"];
		const auto remaining = [&state](const char* key, float maximum) {
			const float value = state.value(key, 0.0f);
			return std::isfinite(value) ? std::clamp(value, 0.0f, maximum) : 0.0f;
		};
		mProtection.invulnerable = remaining("invulnerable", kInvulnerability);
		mProtection.cooldown = mProtection.invulnerable > 0.0f ? 0.0f : remaining("cooldown", kProtectionCooldown);
		if (mProtection.invulnerable <= 0.0f && mProtection.cooldown <= 0.0f
			&& state.contains("hits") && state["hits"].is_array()) {
			for (const auto& hit : state["hits"]) {
				if (!hit.is_object()) continue;
				const float time = hit.value("remaining", 0.0f), damage = hit.value("damage", 0.0f);
				if (std::isfinite(time) && std::isfinite(damage) && time >= 0.0f && time <= kDamageWindow && damage > 0.0f
					&& mProtection.RecentDamage() + damage < kDamageThreshold) mProtection.hits.push_back({time, damage});
			}
		}
	}
	UpdateProtectionAppearance();
}
