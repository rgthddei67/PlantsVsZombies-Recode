#include "WorkshopTraits.h"

namespace Workshop {
namespace {
constexpr std::array<TraitDefinition, TraitCount> kTraits{{
    {"火力强化", "trait.firepower.description", 0},
    {"根系强化", "trait.vitality.description", 0},
    {"精密加工", "trait.production.description", 0},
    {"扩容电网", "trait.power.description", 0},
    {"高效采光", "trait.sunshine.description", 0},
    {"火力超载", "trait.overload.description", 1},
    {"工业革命", "trait.industry.description", 1},
    {"戴夫的奇迹", "trait.miracle.description", 2},
    {"永昼引擎", "trait.eternal_day.description", 2}
}};
}
const TraitDefinition& DescribeTrait(Trait trait) { return kTraits.at(static_cast<int>(trait)); }
int TraitLimit(Trait trait) { return DescribeTrait(trait).rarity == 0 ? CommonTraitLimit : 1; }
const char* TraitRarityName(int rarity) {
    constexpr std::array<const char*, 3> names{"普通", "史诗", "传奇"};
    return names.at(rarity);
}
TraitBonuses AggregateTraits(const std::array<int, TraitCount>& stacks) {
    auto count = [&](Trait trait) { return stacks[static_cast<int>(trait)]; };
    TraitBonuses result;
    result.damage = (1 + count(Trait::Firepower) * CommonTraitBonus + count(Trait::Overload) * OverloadDamageBonus)
        * (count(Trait::Miracle) ? LegendaryMultiplier : 1);
    result.health = 1 + count(Trait::Vitality) * CommonTraitBonus;
    result.production = 1 + count(Trait::Production) * CommonTraitBonus + count(Trait::Industry) * IndustryProductionBonus;
    result.power = (1 + count(Trait::Power) * CommonTraitBonus + count(Trait::Industry) * IndustryPowerBonus)
        * (count(Trait::EternalDay) ? LegendaryMultiplier : 1);
    result.sunshine = (1 + count(Trait::Sunshine) * CommonTraitBonus) * (count(Trait::EternalDay) ? LegendaryMultiplier : 1);
    return result;
}
}
