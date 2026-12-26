#ifndef UPGRADES_H
#define UPGRADES_H
#include <algorithm>
#include <vector>

// ------------------------------------------------------------- difficulty
// Destroying enough rocks starts a new stage: the field widens and waves grow.
// The first stage takes 15 kills, and each one after takes 5 more than the last:
// 15, 35, 60, 90, 125, 165, 210... in total.
inline int stageForKills(int kills)
{
	int stage = 0;
	for (int need = 15; kills >= need; need += 5)
	{
		kills -= need;
		++stage;
	}
	return stage;
}
const float START_WIDTH = 57, WIDTH_PER_STAGE = 15;
const int WIDEST_STAGE = 4, BIGGEST_WAVE = 9;

inline float fieldWidth(int stage) { return START_WIDTH + WIDTH_PER_STAGE * std::min(stage, WIDEST_STAGE); }
inline int   waveSize(int stage) { return std::min(1 + stage, BIGGEST_WAVE); }
// Chance in 100 that a rock is a comet or a splitter. They join in one stage
// apart, then become more common.
inline int   cometChance(int stage) { return stage < 1 ? 0 : std::min(30, 12 + 3 * stage); }
inline int   splitterChance(int stage) { return stage < 2 ? 0 : std::min(28, 8 + 3 * stage); }
inline int   shardCount(int stage) { return stage < 5 ? 3 : stage < 9 ? 4 : 5; }

// Ticks between waves (60 a second). Bigger waves come a little less often.
// After stage 5 they start coming closer together as well.
inline int   waveTicks(int stage)
{
	return std::max(105, 120 + 20 * (std::min(waveSize(stage), 6) - 1) - 15 * std::max(0, stage - 5));
}
// Speed stays the same through stage 5, then creeps up, to at most double.
inline float rockSpeed(int stage) { return 0.05f * std::min(2.0f, 1 + 0.08f * std::max(0, stage - 5)); }
// Asteroids get tougher as the run goes on, to keep up with better guns.
inline float rockToughness(int stage) { return 1 + 0.15f * std::max(0, stage - 2); }
// Kills needed to go from this level to the next: 5, 7, 9...
inline int   killsForLevel(int level) { return 5 + 2 * (level - 1); }

// ------------------------------------------------------------- guns
enum Gun { RIFLE, SPREAD, MACHINE, LASER, HOMING, GUN_COUNT };
const int TOP_GUN_LEVEL = 3;
inline const char *gunName(int gun)
{
	static const char *names[] = { "RIFLE", "SPREAD", "MACHINE", "LASER", "HOMING" };
	return names[gun];
}

// The button that fires each gun. The machine gun takes over the rifle's button.
inline const char *gunButton(int gun)
{
	static const char *names[] = { "A", "Y", "A", "X", "RT" };
	return names[gun];
}
struct Tint { float r, g, b; };
inline Tint gunTint(int gun)
{
	static const Tint tints[] = { { 1.0f, 0.65f, 0.2f }, { 1.0f, 0.9f, 0.3f }, { 1.0f, 0.65f, 0.2f }, { 0.25f, 0.6f, 1.0f }, { 0.35f, 1.0f, 0.4f } };
	return tints[gun];
}
const Tint MINE_TINT = { 1.0f, 0.25f, 0.2f };

// ------------------------------------------------------------- what the ship carries
struct Loadout
{
	int guns[GUN_COUNT] = { 1, 0, 0, 0, 0 }; // level of each gun; 0 = not found yet
	int damage = 0, rate = 0, speed = 0, mines = 0; // times each was picked

	bool has(int gun) const { return guns[gun] > 0; }
	int mainGun() const { return has(MACHINE) ? MACHINE : RIFLE; }
	float damageScale() const { return 1 + 0.25f * damage; }
	float speedScale() const { return 1 + 0.2f * speed; }
	int mineLimit() const { return 3 + mines; }
	float blastRadius() const { return 11 + 2.0f * mines; }
	// Half the width of the laser's line.
	float laserReach() const
	{
		static const float reach[TOP_GUN_LEVEL + 1] = { 0, 0.6f, 1.5f, 2.8f };
		return reach[guns[LASER]];
	}
	// Ticks between shots. For the laser: between hits on the same rock.
	int fireDelay(int gun) const
	{
		static const int delays[GUN_COUNT][TOP_GUN_LEVEL] =
			{ { 8, 8, 8 }, { 12, 12, 12 }, { 5, 4, 3 }, { 8, 8, 8 }, { 12, 12, 12 } };
		return std::max(2, (int)(delays[gun][std::max(1, guns[gun]) - 1] / (1 + 0.2f * rate) + 0.5f));
	}
};
const int MINE_RECHARGE = 240; // ticks per mine
const float MINE_DAMAGE = 150;

// ------------------------------------------------------------- level-up choices
enum Upgrade { GET_SPREAD, GET_MACHINE, GET_LASER, GET_HOMING, MORE_DAMAGE, MORE_RATE, MORE_MINES, MORE_SPEED, FIX_SHIP, FIX_EARTH };
struct UpgradeText { const char *icon, *name, *line1, *line2; float r, g, b; };
inline const UpgradeText &upgradeText(int u)
{
	static const UpgradeText texts[] =
	{
		{ "Y",  "SPREAD",    "FIRES A FAN",    "OF BULLETS",     1.0f, 0.9f, 0.3f },
		{ "A",  "MACHINE",   "FIRES MUCH",     "FASTER",         1.0f, 0.65f, 0.2f },
		{ "X",  "LASER",     "A LINE THROUGH", "EVERY ROCK",     0.25f, 0.6f, 1.0f },
		{ "RT", "HOMING",    "MISSILES CHASE", "THE ROCKS",      0.35f, 1.0f, 0.4f },
		{ "D",  "POWER",     "SHOTS HURT",     "25% MORE",       0.8f, 0.5f, 1.0f },
		{ "R",  "RAPID",     "ALL GUNS FIRE",  "20% FASTER",     0.8f, 0.5f, 1.0f },
		{ "B",  "MINES",     "CARRY 1 MORE",   "BIGGER BLAST",   1.0f, 0.25f, 0.2f },
		{ "V",  "ENGINE",    "SHIP MOVES",     "20% FASTER",     0.3f, 0.9f, 1.0f },
		{ "+",  "REPAIR",    "FIX HALF OF",    "YOUR HEALTH",    0.3f, 0.9f, 1.0f },
		{ "E",  "EARTH AID", "EARTH GETS",     "25% BACK",       0.3f, 0.9f, 1.0f },
	};
	return texts[u];
}
#endif
