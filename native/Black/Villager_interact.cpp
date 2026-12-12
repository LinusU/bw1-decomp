// Native definitions of Villager code that upstream has not recovered yet: the search for objects a disciple can
// interact with, and the walk of a child to the creche.
#include <Black/Villager.h>

#include <Black/Abode.h>
#include <Black/Audio.h>
#include <Black/Camera.h>
#include <Black/Creche.h>
#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/GameInfo.h>
#include <Black/Global.h>
#include <Black/Map.h>
#include <Black/ObjectInfo.h>
#include <Black/Rand.h>
#include <Black/Town.h>
#include <Black/Utils.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LHLib/ver5.0/LHOrderedLinkedList.h>

#define INTERACT_SEARCH_SPIRAL_SIZE  9
#define INTERACT_DESIRE_MAX_DISTANCE 6.0f
#define INTERACT_MIN_DESIRE          0.001f

#define CRECHE_TOUCH_EPSILON          0.001f
#define CRECHE_LAST_SKY_FOR_SOUND     1.2
#define CRECHE_SOUND_EVENT_CHILD_CALL 0x52
#define CRECHE_PROMENADE_STEPS        9
#define CRECHE_PROMENADE_HALF_STEPS   4
#define CRECHE_PROMENADE_POINT_STRIDE 5
#define CRECHE_PROMENADE_METRIC_SIZE  10
#define CRECHE_PROMENADE_JITTER       1.0f
#define CRECHE_PROMENADE_HALF_JITTER  0.5f
#define CRECHE_PROMENADE_STATE_SHIFT  16
#define CRECHE_PROMENADE_POINT_MASK   0xffff

// The promenade state of a child is the number of the point it walks to in the low half and its step in the high
// half.
void GetNextDstPromemade(Creche* creche, long& state, MapCoords* dst, const MapCoords& from);

static float GetInteractWeight(Villager* villager, Object* object)
{
	float distance = object->GetDistanceFromObject((Object*)villager);
	if (!(distance > 0.0f))
		distance = 0.0f;
	float desire = villager->CalculateDesireChangeByDistance(distance, INTERACT_DESIRE_MAX_DISTANCE);
	return desire * ((const GObjectInfo*)object->info)->VillagerInteractDesire;
}

// BW1W120 00756e80
bool32_t Villager::FindCloseObjectsForInteract(LHOrderedLinkedList<SortedObject>* objects, const MapCoords& pos)
{
	if (objects == NULL)
		return false;
	MapCoords searchPos = pos;
	long      spiralX = 1;
	long      spiralZ = 1;
	bool32_t  found = false;
	for (int count = INTERACT_SEARCH_SPIRAL_SIZE; count != 0; count--)
	{
		if (searchPos.InBounds())
		{
			for (MapCellIterator it = searchPos.GetFirstIterator(); it.object != NULL;)
			{
				Object* object = it.object;
				if (object != this && object->IsAvailable())
				{
					float weight = GetInteractWeight(this, object);
					if (weight > INTERACT_MIN_DESIRE)
					{
						OrderedNode<SortedObject>* node = new OrderedNode<SortedObject>((SortedObject*)object, NULL);
						OrderedNode<SortedObject>* previous = NULL;
						OrderedNode<SortedObject>* current = objects->head;
						while (current != NULL)
						{
							if (GetInteractWeight(this, current->data) < weight)
								break;
							previous = current;
							current = current->next;
						}
						node->next = current;
						if (previous == NULL)
							objects->head = node;
						else
							previous->next = node;
						objects->count++;
						found = true;
					}
				}
				it.object = object->GetMapChild(*it.cell);
				it.MoveToMobileObsIfNeededAndPoss();
			}
		}
		searchPos += *GUtils::Spiral(spiralX, spiralZ);
	}
	return found;
}

// BW1W120 00757a50
void GetNextDstPromemade(Creche* creche, long& state, MapCoords* dst, const MapCoords& from)
{
	int32_t packed = (int32_t)state;
	int     point = packed & CRECHE_PROMENADE_POINT_MASK;
	int     step = packed >> CRECHE_PROMENADE_STATE_SHIFT;
	int     numPoints = 0;

	LH3DMesh* mesh = creche->Game3dObject->GetMesh();
	if (mesh->IsContainsExtraMetrics())
	{
		const uint8_t* metrics = mesh->GetEMetricsData();
		if (metrics != NULL)
			numPoints = ((const int32_t*)metrics)[1] / CRECHE_PROMENADE_METRIC_SIZE;
	}

	if (from == creche->GetDoorPos())
	{
		point = GAME_RAND(107, numPoints);
		if (point < 0 || point >= numPoints)
			point = 0;
		step = 0;
	}
	else
	{
		if (point < 0)
			point = 0;
		else if (point >= numPoints)
			point = numPoints - 1;
		step++;
		if (step < 0)
		{
			step = 0;
		}
		else if (step > CRECHE_PROMENADE_STEPS)
		{
			step = 0;
			point = GAME_RAND(129, numPoints);
			if (point < 0 || point >= numPoints)
				point = 0;
		}
	}

	int offset = step;
	if (step > CRECHE_PROMENADE_HALF_STEPS && step <= CRECHE_PROMENADE_STEPS)
		offset = CRECHE_PROMENADE_STEPS - step;

	if (numPoints != 0)
	{
		LHPoint extraPos;
		creche->Game3dObject->GetExtraPos(point * CRECHE_PROMENADE_POINT_STRIDE + offset, &extraPos);
		float jitterZ = GAME_FLOAT_RAND(144, CRECHE_PROMENADE_JITTER) - CRECHE_PROMENADE_HALF_JITTER;
		float jitterX = GAME_FLOAT_RAND(144, CRECHE_PROMENADE_JITTER) - CRECHE_PROMENADE_HALF_JITTER;
		extraPos.x += jitterX;
		extraPos.z += jitterZ;
		*dst = MapCoords(extraPos);
	}
	else
	{
		*dst = creche->GetDoorPos();
	}
	state = (int32_t)(((uint32_t)step << CRECHE_PROMENADE_STATE_SHIFT) | (uint32_t)point);
}

// BW1W120 00757c90
bool32_t Villager::ChildAtCreche()
{
	if (CheckChild() == true)
		return true;
	Town* town = GetTown();
	if (town == NULL)
		return false;
	if (CheckChildTownDesires() == true)
		return true;
	Creche* creche = town->creche;
	float   sky = LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime());
	if (creche == NULL)
		return false;

	long      promenadeState = (long)(int32_t)field_0xc4;
	MapCoords destination;
	if (!((double)sky <= CRECHE_LAST_SKY_FOR_SOUND && creche->IsFunctional()))
	{
		Abode* abode = GetAbode();
		if (abode != NULL)
		{
			Villager* firstVillager = abode->villagers.head;
			if (firstVillager != NULL && (firstVillager->Flags & VILLAGER_FLAG_AT_HOME))
				GoHome();
			return false;
		}
		if (!creche->IsTouching(this, CRECHE_TOUCH_EPSILON))
			return false;
		GetNextDstPromemade(creche, promenadeState, &destination, Pos);
		field_0xc4 = (uint32_t)promenadeState;
		SetupMoveToPos(destination, VILLAGER_STATE_CHILD_AT_CRECHE);
		return false;
	}

	long sound[SOUND_KEY_LENGTH];
	sound[0] = 0;
	sound[1] = 0;
	sound[2] = IMPACT_SOUND_HITTER_ABODE;
	sound[3] = 0;
	sound[4] = CRECHE_SOUND_EVENT_CHILD_CALL;
	LHPoint soundPos;
	creche->Get3DSoundPos(&soundPos);
	LHPoint cameraPos;
	GGame::g_game->GetCamera()->GetPosition(cameraPos);
	float distance = soundPos.GetDistance(cameraPos);
	GGlobal::Global.audio->SamplePlayAnimEffect(
		creche, distance, sound, 0, GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_EDITOR), 0, 0.0f, 0.0f);
	GetNextDstPromemade(creche, promenadeState, &destination, Pos);
	field_0xc4 = (uint32_t)promenadeState;
	SetupMoveToPos(destination, VILLAGER_STATE_CHILD_AT_CRECHE);
	return true;
}
