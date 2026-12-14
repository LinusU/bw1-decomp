// Native, non-matching implementations of the Spell functions that upstream has not decompiled yet.
#include <Black/Spell.h>

#include <Black/Game.h>
#include <Black/Global.h>
#include <Black/MagicFireBall.h>
#include <Black/MapShield.h>
#include <Black/Player.h>
#include <Black/PSysInterface.h>
#include <Black/Reaction.h>
#include <Black/SpellIcon.h>
#include <Black/SpellSeed.h>
#include <Black/SpellSeedGraphic.h>
#include <Black/SpellWithObjects.h>

#define SPELL_PROCESS_RESULT_FINISHED 5
#define SPELL_DEBUG_MESSAGE_CATEGORY  7
#define MINI_MAP_ACTIVITY_SIZE        64
#define MINI_MAP_ACTIVITY_DECAY_STEP  0x20
#define MINI_MAP_ACTIVITY_MAX_DECAY   0x100

// How strongly each mini map cell was recently the scene of spell casting.
// BW1W120 00d9c370 BW1M119 inlined
static uint8_t MiniMapActivity[MINI_MAP_ACTIVITY_SIZE][MINI_MAP_ACTIVITY_SIZE];
// BW1W120 00c22570 BW1M119 inlined
static uint32_t MiniMapActivityDecay = MINI_MAP_ACTIVITY_DECAY_STEP;

// BW1W120 007215c0 BW1M119 0108f120
void Spell::ProcessMiniMap()
{
	if (GGame::g_game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
	{
		for (int32_t x = 0; x < MINI_MAP_ACTIVITY_SIZE; x++)
		{
			for (int32_t z = 0; z < MINI_MAP_ACTIVITY_SIZE; z++)
			{
				uint8_t& activity = MiniMapActivity[z][x];
				if (activity > 0)
				{
					activity = activity > MiniMapActivityDecay ? activity - MiniMapActivityDecay : 0;
				}
			}
		}
		MiniMapActivityDecay = MINI_MAP_ACTIVITY_DECAY_STEP;
	}
	else if (MiniMapActivityDecay < MINI_MAP_ACTIVITY_MAX_DECAY)
	{
		MiniMapActivityDecay += MINI_MAP_ACTIVITY_DECAY_STEP;
	}
}

// BW1W120 00720390 BW1M119 0108f420
void Spell::ProcessMaintainRequests()
{
	for (Spell* spell = GGame::g_game->GameLists.spells.head; spell != NULL;)
	{
		Spell* following = spell->next;
		if (spell->IsAvailable() && spell->ProcessMaintainRequest() == SPELL_PROCESS_RESULT_FINISHED)
		{
			spell->ToBeDeleted(0);
		}
		spell = following;
	}
}

// BW1W120 00720300 BW1M119 0107fb80
void Spell::ProcessSpells()
{
	ProcessMiniMap();
	MapShield::ProcessShields();
	SpellSeedGraphic::ProcessSpellSeedGraphics();
	GPlayer::ProcessSpellIcons();
	ProcessMaintainRequests();
	for (Spell* spell = GGame::g_game->GameLists.spells.head; spell != NULL;)
	{
		Spell* following = spell->next;
		if (spell->IsAvailable() && (spell->ProcessSpellSeed() == SPELL_PROCESS_RESULT_FINISHED ||
		                             spell->Process() == SPELL_PROCESS_RESULT_FINISHED))
		{
			spell->ToBeDeleted(0);
		}
		spell = following;
	}
	GGlobal::Global.debug.SetMessage(SPELL_DEBUG_MESSAGE_CATEGORY, "Number Spells =%d\n",
	                                 GGame::g_game->GameLists.spells.count);
}

// BW1W120 007203f0 BW1M119 01020c10
void Spell::DrawSpells()
{
	GPlayer::DrawSpellIcons();
	SpellIcon::UpdateChargingData();
	MapShield::DrawShields();
	MagicFireBall::DrawCollisions();
	for (Spell* spell = GGame::g_game->GameLists.spells.head; spell != NULL; spell = spell->next)
	{
		spell->Draw();
	}
}

// BW1W120 0071fd90 BW1M119 01520dd0
void Spell::ToBeDeleted(int delete_now)
{
	GGame::g_game->GameLists.spells.Remove(this);
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
	if (SpellReaction.Get() != NULL)
	{
		Reaction::RemoveAllReactionsInitiatedByObject(this);
	}
	if (SpellSeedLink != NULL)
	{
		SpellSeedLink->ToBeDeleted(0);
	}
	ClearSpellSeedLink();
	CloseDown();
	DeleteSpellSeedGraphic();
	GameThingWithPos::ToBeDeleted(delete_now);
}

// BW1W120 00721300 BW1M119 0151e390
void SpellWithObjects::CloseDown()
{
	CoreCloseDown();
	if (GetSetObjectsDyingOnCloseDown())
	{
		for (LHLinkedNode<Object*>* node = Objects.GetStart(); node != NULL; node = node->next.Get())
		{
			if (!(node->payload->Flags & GAME_THING_FLAG_UNAVAILABLE))
			{
				node->payload->SetDying();
			}
		}
	}
}

#include <Black/HandStateGrain.h>
#include <Black/InterfaceStatus.h>
#include <Black/MagicInfo.h>
#include <Black/Interface.h>
#include <Black/PSysInterface.h>

// BW1W120 007201d0 BW1M119 01520760
GMagicInfo* Spell::GetMagicInfo() const
{
	return GMagicInfo::Infos[magic_type];
}

// BW1W120 null BW1M119 015205f0
void Spell::SetInterfaceCasting(GInterfaceStatus* status)
{
	InterfaceStatus = status;
	CastByLocalInterface = status->GetInterface() == GGame::g_game->MyInterface();
}

// BW1W120 007218e0 BW1M119 0151d760
GInterfaceStatus* Spell::GetInterfaceStatus()
{
	return static_cast<GInterfaceStatus*>(InterfaceStatus);
}

// BW1W120 007201e0 BW1M119 01520710
bool32_t Spell::NetUnsafeIsMyInterfaceCasting()
{
	return CastByLocalInterface;
}

// BW1W120 00720230 BW1M119 01520570
bool32_t Spell::IsHumanPlayerCasting()
{
	return HumanPlayerCasting;
}

// BW1W120 00720270 BW1M119 01520470
bool32_t Spell::IsScriptCasting()
{
	return creator == GGame::g_game->GetNeutralPlayer();
}

// BW1W120 007202c0 BW1M119 015203d0
float Spell::GetSpellMagnitude()
{
	return SpellMagnitude;
}

// BW1W120 007202e0 BW1M119 01520310
void Spell::SetSpellMagnitude(float magnitude)
{
	SpellMagnitude = magnitude;
	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetMagnitude(magnitude);
	}
}

// BW1W120 00720190 BW1M119 015207a0
void Spell::CloseParticleSystem()
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->CloseDown();
	}
}

// BW1W120 00720160 BW1M119 01520810
void Spell::CoreCloseDown()
{
	if (!ClosedDown && CastByLocalInterface)
	{
		HandStateGrain::EndTimedPour();
	}
	ClosedDown = true;
	CloseParticleSystem();
}

// BW1W120 00720130 BW1M119 01520900
PARTICLE_TYPE Spell::GetParticleType()
{
	return GetMagicInfo()->ParticleType;
}

#include <Black/Belief.h>
#include <Black/CreatureMimic.h>
#include <Black/DefensiveShield.h>
#include <Black/EffectValues.h>
#include <Black/GameStats.h>
#include <Black/GameInfo.h>
#include <Black/GameOSFile.h>
#include <Black/LandBalance.h>
#include <Black/Living.h>
#include <Black/MagicEffectInfo.h>
#include <Black/Rand.h>
#include <Black/ReactionInfo.h>
#include <Black/SpellEventInfo.h>
#include <Black/SpellSeedInfo.h>
#include <Black/Utils.h>
#include <Black/WorshipSite.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>

#define SPELL_MAP_UNITS_PER_METRE            6553.6f
#define SPELL_METRES_PER_MAP_UNIT            (10.0f / 65536.0f)
#define SPELL_SECONDS_PER_MILLISECOND        0.001f
#define SPELL_MILLISECONDS_PER_SECOND        1000
#define SPELL_DEFAULT_RADIUS                 40.0f
#define SPELL_NO_DURATION                    (-1.0f)
#define SPELL_PROCESS_RESULT_RUNNING         1
#define SPELL_CHANT_SAFETY_SECONDS           5.0f
#define SPELL_CHANT_POINT_MAINTAIN_AMOUNT    100.0f
#define SPELL_CHANT_POINT_CAST_AMOUNT        100.0f
#define SPELL_MIN_TRIBAL_POWER_DIVISOR       1.0f
#define SPELL_MINI_MAP_ACTIVITY_FULL         0xff
#define SPELL_MINI_MAP_CELLS_PER_ENTRY_SHIFT 3
#define SPELL_SAMPLE_LIGHTNING_FIRST         0x132e
#define SPELL_SAMPLE_LIGHTNING_COUNT         10
#define SPELL_MARKER_PARTICLE_SYSTEM         0x12c859
#define SPELL_MARKER_REACTION                0x2a1c9a

// BW1W120 00720fa0 BW1M119 0151eac0
void Spell::SetInitialChants(float life)
{
	Life = life;
	InitialLife = life;
}

// BW1W120 00720730 BW1M119 0151fb10
GMagicEffectInfo* Spell::GetMagicEffectInfo() const
{
	return &GMagicEffectInfo::Infos[magic_type];
}

// BW1W120 0071fcf0 BW1M119 01520fb0
void Spell::SetToZero()
{
	MovementDirection = LHPoint(1.0f, 0.0f, 0.0f);
	Life = 0.0f;
	InitialLife = 0.0f;
	ClosedDown = false;
	CastByLocalInterface = false;
	CreatureCasting = false;
	HumanPlayerCasting = false;
	SeedGraphic = NULL;
	ParticleSystem = NULL;
	SpellMagnitude = 1.0f;
	StrengthMult = 1.0f;
	Age = 0.0f;
	TimeRemaining = SPELL_NO_DURATION;
	IsFree = false;
	field_0x5d = false;
	SpellSeedLink = NULL;
	MaintainingChantAccumulator = 0.0f;
	CastingChantAccumulator = 0.0f;
	magic_type = MAGIC_TYPE_NONE;
	StartPos.Clear();
	SpellCastPos.Clear();
	InitialHandVelocity = LHPoint(0.0f, 0.0f, 0.0f);
}

// BW1W120 0071fa30 BW1M119 01521370
Spell::Spell()
{
	SpellReaction.Clear();
	creator = NULL;
	Player = NULL;
	InterfaceStatus = NULL;
	SpellSeedLink = NULL;
	next.Set(NULL);
	SetToZero();
}

// BW1W120 0071fb40 BW1M119 015210d0
Spell::Spell(MAGIC_TYPE type, GameThing* spell_creator)
{
	SpellReaction.Clear();
	creator = NULL;
	Player = NULL;
	InterfaceStatus = NULL;
	SpellSeedLink = NULL;
	next.Set(NULL);
	SetToZero();
	if (spell_creator == NULL)
	{
		return;
	}
	creator = spell_creator;
	Player = spell_creator->GetPlayer();
	if (Player == NULL)
	{
		Player = GGame::g_game->GetNeutralPlayer();
	}
	magic_type = type;
	GGame::g_game->GameLists.spells.AddToFirst(this);
	CreatureCasting = creator->IsCreature();
	SpellIcon* icon = dynamic_cast<SpellIcon*>(creator);
	GPlayer*   player = dynamic_cast<GPlayer*>(creator);
	if (icon != NULL && icon->GetPlayer()->type == PLAYER_TYPE_HUMAN)
	{
		HumanPlayerCasting = true;
	}
	else
	{
		HumanPlayerCasting = player != NULL && player->type == PLAYER_TYPE_HUMAN;
	}
	CastByLocalInterface = false;
}

// BW1W120 00720710 BW1M119 0151fb80
uint32_t Spell::Process()
{
	CoreProcess();
	return ParticleSystem != NULL ? SPELL_PROCESS_RESULT_RUNNING : SPELL_PROCESS_RESULT_FINISHED;
}

// BW1W120 00720660 BW1M119 0151fbf0
float Spell::CoreProcess()
{
	if (!ClosedDown)
	{
		TryReclaimAnyShortfall();
		if (ProcessInfo.Strength <= 0.0f)
		{
			CloseDown();
		}
	}
	if (ParticleSystem != NULL &&
	    ParticleSystem->Process(ProcessInfo, GGameInfo::Info.MillisecondsPerGameTurn) == SPELL_PROCESS_RESULT_FINISHED)
	{
		if (SpellReaction.Get() != NULL)
		{
			Reaction::RemoveAllReactionsInitiatedByObject(this);
		}
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
	return ProcessInfo.Strength;
}

// BW1W120 00720430 BW1M119 01520060
void Spell::Draw()
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->Draw(true);
	}
	DrawSpellSeed();
}

// BW1W120 00721360 BW1M119 0151e2e0
void Spell::DrawSpellSeed()
{
	if (SpellSeedLink != NULL)
	{
		SpellSeedLink->DrawFromSpell();
	}
}

// BW1W120 00721370 BW1M119 0151e240
uint32_t Spell::ProcessSpellSeed()
{
	if (SpellSeedLink != NULL && SpellSeedLink->IsAvailable())
	{
		SpellSeedLink->ProcessFromSpell();
		return SPELL_PROCESS_RESULT_RUNNING;
	}
	SpellSeedLink = NULL;
	return SPELL_PROCESS_RESULT_RUNNING;
}

// BW1W120 00721340 BW1M119 0151e340
void Spell::GetMovementDirection(LHPoint* direction)
{
	*direction = MovementDirection;
}

// BW1W120 007202b0 BW1M119 01520410
IMPRESSIVE_TYPE Spell::GetImpressiveType()
{
	return GetMagicInfo()->ImpressiveType;
}

// BW1W120 007218a0 BW1M119 0151d8f0
HELP_TEXT Spell::GetQueryFirstEnumText()
{
	return GetMagicEffectInfo()->HelpEnum;
}

// BW1W120 007218b0 BW1M119 0151d880
HELP_TEXT Spell::GetQueryLastEnumText()
{
	return GetMagicEffectInfo()->QueryLastHelpEnum;
}

// BW1W120 007218c0 BW1M119 0151d810
uint32_t Spell::GetFOVHelpMessageSet()
{
	return GetMagicEffectInfo()->FOVHelpMessageSet;
}

// BW1W120 007218d0 BW1M119 0151d7a0
uint32_t Spell::GetFOVHelpCondition()
{
	return GetMagicEffectInfo()->FOVHelpCondition;
}

// BW1W120 0071bc30 BW1M119 015179f0
uint32_t Spell::GetSampleForAttack()
{
	if (SpellSeedLink != NULL &&
	    GSpellSeedInfo::GetTypeFromInfo(SpellSeedLink->GetSpellSeedInfo()) == SPELL_SEED_TYPE_LIGHTNING_BOLT)
	{
		return SPELL_SAMPLE_LIGHTNING_FIRST + GRand::LocalRand(SPELL_SAMPLE_LIGHTNING_COUNT);
	}
	return 0;
}

// BW1W120 00721630 BW1M119 0151dc80
float Spell::GetImpressiveValue(Living* living, Reaction* reaction)
{
	float impressiveness = reaction->GetDefaultReactionMultiplier(living) * GetMagicEffectInfo()->SpellImpressiveValue *
	                       GLandBalance::GetValue(GLandBalance::LAND_BALANCE_IMPRESSIVE_SPELL);
	float distance = GUtils::GetDistanceInMetres(living->Pos, Pos);
	float belief = GBelief::DistanceChangeToBelief(distance, reaction->GetInfo()->MaxReactionDistance);
	return living->GetBoredomMultiplier(reaction) * GetScale() * impressiveness * belief;
}

// BW1W120 00720240 BW1M119 015204d0
WorshipSite* Spell::GetWorshipSite()
{
	SpellIcon* icon = creator != NULL ? creator->CastSpellIcon() : NULL;
	return icon != NULL ? icon->GetWorshipSite() : NULL;
}

// BW1W120 007218f0 BW1M119 0151d6e0
void Spell::SetHasAlreadyBeenLearnedFrom(bool learned)
{
	if (SpellSeedLink != NULL)
	{
		SpellSeedLink->field_0x71 = learned;
	}
}

// BW1W120 00721910 BW1M119 0151d660
bool Spell::GetHasAlreadyBeenLearnedFrom()
{
	return SpellSeedLink != NULL && SpellSeedLink->field_0x71;
}

// BW1W120 007217a0 BW1M119 0151d960
Spell* Spell::FindSpellWithinRadius(MAGIC_TYPE type, const MapCoords& pos, float radius)
{
	for (Spell* spell = GGame::g_game->GameLists.spells.head; spell != NULL; spell = spell->next)
	{
		if (spell->IsAvailable() == 1 && spell->magic_type == type &&
		    GUtils::GetDistanceInMetres(spell->Pos, pos) < radius)
		{
			return spell;
		}
	}
	return NULL;
}

// BW1W120 00721510 BW1M119 0151deb0
bool32_t Spell::IsCastFromHand() const
{
	return SpellSeedLink != NULL && SpellSeedLink->GetSpellSeedInfo()->ThrownSpell == 0;
}

// BW1W120 007214c0 BW1M119 0151df20
bool Spell::NeedsContinualPackets(GInterfaceStatus* status)
{
	return IsCastFromHand() && !ClosedDown && IsHumanPlayerCasting() && status->GetPlayer() == GetPlayer();
}

// BW1W120 00720460 BW1M119 0151ff90
bool32_t Spell::IsCastRuleOKAtPos()
{
	if (creator == NULL)
	{
		return false;
	}
	if (!IsHumanPlayerCasting())
	{
		return true;
	}
	GInterfaceStatus* status = GetInterfaceStatus();
	if (status == NULL)
	{
		return true;
	}
	return GetMagicInfo()->IsCastRuleOKAtPos(status->GetPos(), creator->GetPlayer());
}

// BW1W120 007216f0 BW1M119 0151db80
float Spell::GetTribalPower()
{
	return GetMagicEffectInfo()->GetTribalPower(GetPlayer());
}

// BW1W120 00720810 BW1M119 0151f980
float Spell::CalculateCostToMaintain()
{
	return GetMagicEffectInfo()->CostToMaintain;
}

// BW1W120 00720970 BW1M119 0151f660
bool Spell::IsCostDividedByTribalPower()
{
	return GetMagicEffectInfo()->CostDividedByTribalPower == 1;
}

// BW1W120 00720880 BW1M119 0151f7b0
float Spell::GetChantSafetyLevel()
{
	GMagicEffectInfo* info = GetMagicEffectInfo();
	if (GetMagicInfo()->IsMaintainedSpell())
	{
		return Life;
	}
	float turns_per_second = (float)(uint64_t)(SPELL_MILLISECONDS_PER_SECOND / GGameInfo::Info.MillisecondsPerGameTurn);
	float chants_for_a_while = CalculateCostToMaintain() * (turns_per_second * SPELL_CHANT_SAFETY_SECONDS);
	float level = chants_for_a_while < Life ? chants_for_a_while : Life;
	return level > info->CostPerEvent ? level : info->CostPerEvent;
}

// BW1W120 00720750 BW1M119 0151f9f0
float Spell::GetSpellStrength()
{
	if (creator == NULL)
	{
		return 0.0f;
	}
	float safety = GetChantSafetyLevel();
	float fraction;
	if (safety > 0.0f)
	{
		fraction = Life / safety;
		if (fraction > 1.0f)
		{
			fraction = 1.0f;
		}
		else if (fraction <= 0.0f)
		{
			fraction = 0.0f;
		}
	}
	else
	{
		fraction = Life > 0.0f ? 1.0f : 0.0f;
	}
	float strength = GetTribalPower() * fraction;
	if (SpellSeedLink != NULL)
	{
		strength *= SpellSeedLink->PSysPower;
	}
	return strength * StrengthMult;
}

// BW1W120 00720910 BW1M119 0151f6e0
float Spell::TryReclaimAnyShortfall()
{
	float shortfall = GetChantSafetyLevel() - Life;
	if (shortfall > 0.0f && GetMagicInfo()->DrawsChantsFromCaster)
	{
		float reclaimed = creator->MaintainSpell(this, shortfall);
		Life += reclaimed;
		return reclaimed;
	}
	return 0.0f;
}

// BW1W120 00720990 BW1M119 0151f500
float Spell::PayFor(float cost, bool pay_whole_shortfall)
{
	if (creator == NULL)
	{
		return 0.0f;
	}
	if (IsFree)
	{
		return 1.0f;
	}
	if (IsCostDividedByTribalPower())
	{
		float power = GetTribalPower();
		cost /= power > SPELL_MIN_TRIBAL_POWER_DIVISOR ? power : SPELL_MIN_TRIBAL_POWER_DIVISOR;
	}
	Life -= cost;
	float shortfall = GetChantSafetyLevel() - Life;
	if (shortfall > 0.0f && GetMagicInfo()->DrawsChantsFromCaster)
	{
		float wanted = pay_whole_shortfall || shortfall < cost ? shortfall : cost;
		Life += creator->MaintainSpell(this, wanted);
	}
	return GetSpellStrength();
}

// BW1W120 00720a90 BW1M119 0151f450
float Spell::PayForOneEvent()
{
	if (creator == NULL)
	{
		return 0.0f;
	}
	float cost = GetMagicEffectInfo()->CostPerEvent;
	PayFor(cost, false);
	CreateSpellPoint(cost, 0);
	return GetSpellStrength();
}

// BW1W120 00720830 BW1M119 0151f8c0
float Spell::PayForOneGameTurn()
{
	float cost = CalculateCostToMaintain();
	if (cost != 0.0f)
	{
		CreateSpellPoint(cost, 1);
		return PayFor(cost, false);
	}
	return 1.0f;
}

// BW1W120 007213d0 BW1M119 0151e0a0
void Spell::CreateSpellPoint(float amount, int maintaining)
{
	WorshipSite* site = GetWorshipSite();
	if (site == NULL)
	{
		return;
	}
	GameThingWithPos* source = dynamic_cast<GameThingWithPos*>(creator);
	if (source == NULL)
	{
		return;
	}
	if (maintaining)
	{
		MaintainingChantAccumulator += amount;
		if (MaintainingChantAccumulator > SPELL_CHANT_POINT_MAINTAIN_AMOUNT)
		{
			MaintainingChantAccumulator = 0.0f;
			site->CreateManaPathSprite(SpellCastPos, SPELL_CHANT_POINT_MAINTAIN_AMOUNT, source);
		}
	}
	else
	{
		CastingChantAccumulator += amount;
		if (CastingChantAccumulator > SPELL_CHANT_POINT_CAST_AMOUNT)
		{
			CastingChantAccumulator = 0.0f;
			site->CreateManaPathSprite(Pos, SPELL_CHANT_POINT_CAST_AMOUNT, source);
		}
	}
}

// BW1W120 00721570 BW1M119 0151de00
void Spell::MiniMapActivitySet(const MapCoords& pos, uint8_t value)
{
	if (pos.InBounds())
	{
		uint32_t x = pos.CellX >> SPELL_MINI_MAP_CELLS_PER_ENTRY_SHIFT;
		uint32_t z = pos.CellZ >> SPELL_MINI_MAP_CELLS_PER_ENTRY_SHIFT;
		if (x < MINI_MAP_ACTIVITY_SIZE && z < MINI_MAP_ACTIVITY_SIZE)
		{
			MiniMapActivity[x][z] = value;
		}
	}
}

// BW1W120 007204d0 BW1M119 0151fd20
bool32_t Spell::ProcessMaintainRequest()
{
	Age += (float)GGameInfo::Info.MillisecondsPerGameTurn * SPELL_SECONDS_PER_MILLISECOND;
	if (TimeRemaining >= 0.0f && Age > TimeRemaining)
	{
		CloseDown();
	}
	float strength = 0.0f;
	if (creator == NULL || !creator->IsFunctional())
	{
		CloseDown();
		creator = NULL;
		return true;
	}
	ProcessInfo.Active = true;
	creator->UpdateSpellInfo(this, &ProcessInfo);
	if (IsCastFromHand())
	{
		SpellCastPos.x = (int32_t)(ProcessInfo.GesturePosition.x * SPELL_MAP_UNITS_PER_METRE);
		SpellCastPos.z = (int32_t)(ProcessInfo.GesturePosition.z * SPELL_MAP_UNITS_PER_METRE);
		SpellCastPos.altitude = 0.0f;
		if (!IsCastRuleOKAtPos())
		{
			GInterfaceStatus* status = GetInterfaceStatus();
			if (status != NULL && status == GGame::g_game->MyInterfaceStatus())
			{
				status->GetInterface()->InterfaceActionForceToNormal();
			}
		}
	}
	if (!ClosedDown)
	{
		strength = GetSpellStrength();
		PayForOneGameTurn();
		MiniMapActivitySet(Pos, SPELL_MINI_MAP_ACTIVITY_FULL);
		ProcessInfo.Strength = strength;
		return true;
	}
	ProcessInfo.Active = false;
	ProcessInfo.Strength = strength;
	return true;
}

// BW1W120 00721730 BW1M119 0151da60
void Spell::CreatureNoticesPlayerCastingSpell(const MapCoords& pos)
{
	GMagicEffectInfo* info = GetMagicEffectInfo();
	GPlayer*          player = GetPlayer();
	if (player == NULL)
	{
		return;
	}
	if (info->PerceivedPlayerDesire < INVALID_CREATURE_DESIRE)
	{
		player->MakeCreatureEmpathiseWithPlayer(info->PerceivedPlayerDesire, 1.0f, pos);
	}
	if (info->SecondPerceivedPlayerDesire < INVALID_CREATURE_DESIRE)
	{
		player->MakeCreatureEmpathiseWithPlayer(info->SecondPerceivedPlayerDesire, 1.0f, pos);
	}
	if (info->PerceivedTownDesire < INVALID_CREATURE_DESIRE)
	{
		player->MakeCreatureEmpathiseWithPlayerTownDesire((TOWN_DESIRE_INFO)info->PerceivedTownDesire, 1.0f, pos);
	}
}

// BW1W120 00720ae0 BW1M119 0151f350
void Spell::InitialiseDefaultEffect(EffectValues* values)
{
	GPlayer* effect_player = creator != NULL ? creator->GetPlayer() : GetPlayer();
	values->Setup(GetMagicEffectInfo(), creator, effect_player);
}

// BW1W120 00720b20 BW1M119 0151f290
bool32_t Spell::InitialiseDefaultEffectAndPayForIt(EffectValues* values)
{
	InitialiseDefaultEffect(values);
	float strength = PayForOneEvent();
	if (strength > 0.0f)
	{
		values->ModifyWithMultiplier(strength);
		return true;
	}
	return false;
}

// BW1W120 00720b70 BW1M119 0151f140
bool32_t Spell::ApplyEffectToSpell(EffectValues* values, Spell* target)
{
	float strike = GetSpellStrength() * GetMagicEffectInfo()->StrikeMultiplier;
	if (target->GetSpellStrength() == 0.0f)
	{
		return true;
	}
	target->PayFor(strike, true);
	PayForOneEvent();
	float target_strength = target->GetSpellStrength();
	float own_strength = GetSpellStrength();
	if (target_strength <= 0.0f && own_strength > 0.0f)
	{
		target->SetUpDestroyedReaction();
		return true;
	}
	target->UpdateStruckReaction();
	return false;
}

// BW1W120 00720f40 BW1M119 0151eb40
bool32_t Spell::SpellEvent(const SpellEventInfo& info)
{
	if (info.Type == SPELL_EVENT_TYPE_START || info.Type == SPELL_EVENT_TYPE_START_WITHOUT_PARTICLES)
	{
		return true;
	}
	return ApplyDefaultSpellEffect(info);
}

// BW1W120 00720c30 BW1M119 0151ebc0
bool32_t Spell::ApplyDefaultSpellEffect(const SpellEventInfo& event)
{
	EffectValues values;
	if (ClosedDown)
	{
		return false;
	}
	Pos.x = (int32_t)(event.Pos.x * SPELL_MAP_UNITS_PER_METRE);
	Pos.z = (int32_t)(event.Pos.z * SPELL_MAP_UNITS_PER_METRE);
	Pos.altitude = 0.0f;
	if (!InitialiseDefaultEffectAndPayForIt(&values))
	{
		return false;
	}
	values.ModifyWithMultiplier(GetTribalPower() * event.Strength);
	Object* target = static_cast<Object*>(event.Target);
	if (event.Type == SPELL_EVENT_TYPE_SPELL)
	{
		if (target != NULL && !ApplyEffectToSpell(&values, static_cast<Spell*>(event.Target)))
		{
			return false;
		}
	}
	else
	{
		if (event.CheckShields)
		{
			DefensiveShield* shield = TDefensiveShields::IsPointInAMagicalShield(event.Pos, values.Radius);
			if (shield != NULL)
			{
				SpellEventInfo shield_event(SPELL_EVENT_TYPE_SPELL, event.Pos, LHPoint(0.0f, 0.0f, 0.0f));
				shield_event.Target = this;
				if (!SpellEvent(shield_event))
				{
					return false;
				}
				shield->SetHitPoint(shield_event.Pos);
			}
		}
		if (event.Type == SPELL_EVENT_TYPE_DESTROY && target != NULL)
		{
			return target->CanBeDestroyedBySpell(this) == 1;
		}
		if (event.Type != SPELL_EVENT_TYPE_DESTROY)
		{
			Object* affected = NULL;
			bool    applied = true;
			if (event.Type == SPELL_EVENT_TYPE_HEAL && target != NULL)
			{
				if (target->IsEffectReceiver(&values))
				{
					target->ApplyEffect(values, 0);
					if ((GetMagicInfo()->MagicType == MAGIC_TYPE_HEAL ||
					     GetMagicInfo()->MagicType == MAGIC_TYPE_HEAL_PU_ONE) &&
					    target->IsPoisoned())
					{
						target->SetPoisoned(false);
					}
					affected = target;
				}
				else
				{
					applied = false;
				}
			}
			else
			{
				affected = values.ApplyEffectToMapPos(Pos);
			}
			if (applied && affected != NULL && GetPlayer() != NULL && !IsCreatureCasting())
			{
				MAGIC_TYPE             type = GetMagicInfo()->MagicType;
				DETECTED_PLAYER_ACTION action = CreatureMimicState::ComputeDetectedAction(affected, type, GetPlayer());
				if (action != DETECTED_PLAYER_ACTION_LAST)
				{
					GetPlayer()->ConsiderMakingCreatureMimicPlayer(GetInterfaceStatus(), action, affected, type);
				}
			}
		}
	}
	GMagicEffectInfo* info = GetMagicEffectInfo();
	if (info->CreatesReactionOnEvent != 0 && SpellReaction.Get() == NULL && info->ReactionType != -1)
	{
		SpellReaction.Set(Reaction::CreateReaction(this, (uint8_t)info->ReactionType, GetPlayer(), false));
	}
	MovementDirection = event.Velocity;
	return true;
}

// BW1W120 0071fe50 BW1M119 01520a30
int Spell::InitWithPos(GameThing* spell_creator, const MapCoords& pos, SpellCastData* data, const PSysProcessInfo& info)
{
	CreatureNoticesPlayerCastingSpell(pos);
	StartPos = pos;
	if (GetPlayer() != NULL)
	{
		GetPlayer()->GetStats()->IncrementCorrectSpell(magic_type);
	}
	SpellCastData defaults = {SPELL_DEFAULT_RADIUS, 0.0f, SPELL_NO_DURATION, SPELL_CAST_NO_TARGET};
	if (data == NULL)
	{
		data = &defaults;
	}
	SetInitialChants(data->Life);
	SetMaxObjectsToCreate(data->Target);
	TimeRemaining = data->Duration;
	LHPoint metres_pos((float)(int32_t)pos.x * SPELL_METRES_PER_MAP_UNIT, pos.altitude + LH3DIsland::GetAltitude(pos),
	                   (float)(int32_t)pos.z * SPELL_METRES_PER_MAP_UNIT);
	Pos = pos;
	SpellCastPos = pos;
	ProcessInfo = info;
	InitialHandVelocity = ProcessInfo.HandVelocity;
	SpellMagnitude = data->Radius;
	ParticleSystem = PSysInterface::Create(this, GetParticleType(), metres_pos, InitialHandVelocity, SpellMagnitude,
	                                       PSysInterface::NET_GAME_TYPE_GAME);
	GPlayer* player = GetPlayer();
	if (player != NULL)
	{
		player->LastSpell.Pos = SpellCastPos;
		player->LastSpell.Type = magic_type;
		player->LastSpell.GameTurn = GGame::g_game->data.GameTurn;
	}
	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetPlayer(player);
	}
	else
	{
		if (GetMagicInfo()->ParticleType != PARTICLE_TYPE_NONE)
		{
			return false;
		}
		SpellEvent(SpellEventInfo(SPELL_EVENT_TYPE_START_WITHOUT_PARTICLES, metres_pos));
	}
	GMagicEffectInfo* effect_info = GetMagicEffectInfo();
	if (effect_info->CreatesReactionOnInit != 0 && SpellReaction.Get() == NULL && effect_info->ReactionType != -1)
	{
		SpellReaction.Set(Reaction::CreateReaction(this, (uint8_t)effect_info->ReactionType, GetPlayer(), true));
	}
	if (GGame::g_game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
	{
		CreateSpellSeedGraphic();
	}
	return true;
}

// BW1W120 007200e0 BW1M119 01520950
int Spell::InitWithObject(GameThing* spell_creator, Object* object, SpellCastData* data, const PSysProcessInfo& info)
{
	int result = InitWithPos(spell_creator, object->Pos, data, info);
	if (result == 1 && ParticleSystem != NULL)
	{
		ParticleSystem->AddTarget(object);
	}
	return result;
}

// BW1W120 null BW1M119 01520890
void Spell::AddTarget(Object* target)
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->AddTarget(target);
	}
}

// BW1W120 00721930 BW1M119 0151cef0
bool32_t Spell::Save(GameOSFile& file)
{
	if (!GameThingWithPos::Save(file))
	{
		return false;
	}
	uint32_t marker = SPELL_MARKER_PARTICLE_SYSTEM;
	file.WriteIt(marker);
	file.WritePtr((GameThing*)ParticleSystem);
	marker = SPELL_MARKER_REACTION;
	file.WriteIt(marker);
	file.WritePtr((GameThing*)SpellReaction.Get());
	file.WriteIt(MovementDirection);
	file.WriteIt(SpellCastPos);
	file.WriteIt(InitialHandVelocity);
	file.WriteIt(Life);
	file.WriteIt(InitialLife);
	file.WriteIt(ClosedDown);
	file.WriteIt(CastByLocalInterface);
	file.WriteIt(CreatureCasting);
	file.WriteIt(HumanPlayerCasting);
	file.WriteIt(ProcessInfo);
	file.WriteIt(TimeRemaining);
	file.WriteIt(IsFree);
	file.WriteIt(field_0x5d);
	file.WritePtr(creator);
	file.WritePtr(Player);
	file.WritePtr(InterfaceStatus);
	file.WritePtr((GameThing*)SpellSeedLink);
	int32_t type = magic_type;
	file.WriteIt(type);
	file.WriteIt(Age);
	file.WriteIt(SpellMagnitude);
	file.WriteIt(StrengthMult);
	file.WriteIt(StartPos);
	file.WriteIt(MaintainingChantAccumulator);
	file.WriteIt(CastingChantAccumulator);
	return true;
}

// BW1W120 00721cd0 BW1M119 0151c7f0
bool32_t Spell::Load(GameOSFile& file)
{
	if (!GameThingWithPos::Load(file))
	{
		return false;
	}
	uint32_t marker;
	file.ReadIt(marker);
	file.ReadPtr((GameThing**)&ParticleSystem);
	file.ReadIt(marker);
	file.ReadPtr((GameThing**)&SpellReaction);
	file.ReadIt(MovementDirection);
	file.ReadIt(SpellCastPos);
	file.ReadIt(InitialHandVelocity);
	file.ReadIt(Life);
	file.ReadIt(InitialLife);
	file.ReadIt(ClosedDown);
	file.ReadIt(CastByLocalInterface);
	file.ReadIt(CreatureCasting);
	file.ReadIt(HumanPlayerCasting);
	file.ReadIt(ProcessInfo);
	file.ReadIt(TimeRemaining);
	file.ReadIt(IsFree);
	file.ReadIt(field_0x5d);
	file.ReadPtr(&creator);
	file.ReadPtr((GameThing**)&Player);
	file.ReadPtr(&InterfaceStatus);
	file.ReadPtr((GameThing**)&SpellSeedLink);
	int32_t type;
	file.ReadIt(type);
	magic_type = (MAGIC_TYPE)type;
	file.ReadIt(Age);
	file.ReadIt(SpellMagnitude);
	file.ReadIt(StrengthMult);
	file.ReadIt(StartPos);
	file.ReadIt(MaintainingChantAccumulator);
	file.ReadIt(CastingChantAccumulator);
	return true;
}

// BW1W120 00721040 BW1M119 0151e900
bool32_t SpellWithObjects::ProcessSpellObjectsAndRemoveToBeDeleted()
{
	bool32_t               processed = false;
	LHLinkedNode<Object*>* node = Objects.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Object*>* following = node->next.Get();
		Object*                object = node->payload;
		if (object->IsAvailable())
		{
			object->ProcessBySpell(this);
			processed = true;
		}
		else
		{
			Objects.Remove(object);
		}
		node = following;
	}
	return processed;
}

// BW1W120 00721290 BW1M119 0151e4b0
uint32_t SpellWithObjects::Process()
{
	CoreProcess();
	if (!ProcessSpellObjectsAndRemoveToBeDeleted() && ParticleSystem == NULL)
	{
		return SPELL_PROCESS_RESULT_FINISHED;
	}
	return SPELL_PROCESS_RESULT_RUNNING;
}

// BW1W120 007212f0 BW1M119 0151e450
uint32_t SpellWithObjects::ProcessSpellSeed()
{
	return Spell::ProcessSpellSeed();
}

// BW1W120 007211d0 BW1M119 0151e540
bool32_t SpellWithObjects::Save(GameOSFile& file)
{
	if (!Spell::Save(file))
	{
		return false;
	}
	file.WriteSafe(Objects);
	return true;
}

// BW1W120 007210f0 BW1M119 0151e710
bool32_t SpellWithObjects::Load(GameOSFile& file)
{
	if (!Spell::Load(file))
	{
		return false;
	}
	file.ReadSafe(Objects);
	return true;
}
