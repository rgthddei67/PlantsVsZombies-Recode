#include "AdventureProgression.h"

#include <algorithm>

bool AdventureProgression::PlayerProgress::UnlockCard(PlantType type)
{
	if (type == NO_PLANT_REWARD || std::find(cards.begin(), cards.end(), type) != cards.end())
		return false;
	cards.push_back(type);
	return true;
}

PlantType AdventureProgression::PlayerProgress::CompleteLevel(int completedLevel)
{
	if (!IsAdventureLevel(completedLevel) || level != completedLevel)
		return NO_PLANT_REWARD;

	const PlantType reward = GetPlantReward(completedLevel);
	const bool unlocked = UnlockCard(reward);
	++level;
	return unlocked ? reward : NO_PLANT_REWARD;
}

void AdventureProgression::PlayerProgress::ConfirmFirstAreaEntry(bool skip)
{
	firstAreaEntryChoiceMade = true;
	if (!skip) return;

	UnlockCard(PlantType::PLANT_PEASHOOTER);
	for (int completed = 1; completed <= LEVELS_PER_AREA; ++completed)
		UnlockCard(GetPlantReward(completed));
	level = std::max(level, LEVELS_PER_AREA + 1);
}
