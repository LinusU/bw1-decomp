// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/Creature.h>
#include <Black/CreatureFileName.h>
#include <Black/CreatureImpressiveSpells.h>
#include <Black/CreatureLeashSettings.h>

// BW1W120 009cf730
CreatureFileName CreatureFileName::Table[CREATURE_TYPE_LAST] = {
	{"bape", "Ape"}, //
	{"bcow", "Cow"}, //
	{"btiger", "Tiger"}, //
	{"bleopard", "Leopard"}, //
	{"bwolf", "Wolf"}, //
	{"blion", "Lion"}, //
	{"bhorse", "Horse"}, //
	{"btort", "Tortoise"}, //
	{"bzebra", "Zebra"}, //
	{"bbear", "Bear"}, //
	{"bpolarbear", "PolarBear"}, //
	{"bsheep", "Sheep"}, //
	{"bchimp", "Chimp"}, //
	{"bgreek", "Ogre"}, //
	{"bmandrill", "Mandrill"}, //
	{"brhino", "Rhino"}, //
	{"bgorilla", "Gorilla"}, //
};

// BW1W120 008cbf68 BW1M119 016180a0
const char Creature::CreatureBeliefTypeName[CREATURE_BELIEF_TYPE_LAST][64] = {
	"Town", //
	"Forest", //
	"Citadel", //
	"Abode", //
	"CitadelPart", //
	"Tree", //
	"Villager", //
	"Animal", //
	"Creature", //
	"MagicLiving", //
	"Spell", //
	"Field", //
	"Rock", //
	"LumpOfPoo", //
	"Food", //
	"Feature", //
	"Pot", //
	"SpellIcon", //
	"SpellSeed", //
	"MobileObject", //
	"Context", //
	"SmallObject", //
	"Flock", //
	"Totem", //
};

// BW1W120 00c64150 BW1M119 01a7e574
bool32_t CreatureLeashSettings::LeashOverridesScript;

// BW1W120 00c64154 BW1M119 null
uint32_t CreatureImpressiveSpells::DoneWhen[NUM_CREATURE_IMPRESSIVE_SPELLS];
