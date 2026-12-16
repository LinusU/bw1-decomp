#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "InterfaceCollide.h"

#include "ColourConstants.h" /* For White */
#include <Black/Game.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/HelpProfile.h>
#include <Black/LeashStatus.h>
#include <Black/Bubble.h>
#include <Black/Game3DObject.h>
#include <Lionhead/LH3DLib/development/Leash.h>
#include <Black/CreatureMental.h>
#include <Black/Camera.h>
#include <Black/Creature.h>
#include <Black/SpellSeed.h>
#include <Black/SpellSeedInfo.h>
#include <Black/CameraModeNew3.h>
#include <Black/camerahelp.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Black/CitadelEntrance.h>
#include <Black/CitadelHeart.h>
#include <Black/OneOffSpellSeed.h>
#include <Black/ShowNeedsInfo.h>
#include <Black/ShowNeedsVisuals.h>
#include <Black/Temple.h>
#include <Black/ToolTips.h>
#include <Black/Workshop.h>
#include <LHALL/Released/Headers/LH3DDivers.h>

// The camera must be this close to what it looks at, and pitched at least this far, to offer zooming in.
#define TOOLTIP_ZOOM_MAX_HEADING_DISTANCE 15.0f
#define TOOLTIP_ZOOM_MIN_PITCH            0.55f

namespace
{
// How a leash looks depends on the kind of leash: the part of the texture used, how thick it is and how it repeats.
// The cursor hits the land a little before the depth the landscape reports.
const float CURSOR_COLLIDE_DISTANCE_BIAS = 2.3f;

const uint8_t INTERFACE_LOCK_MASK = 0xff;
}

// Distance the camera may not cross while the hand is over something.
static const int HAND_NO_CROSS_DISTANCE = 250;

// The lock bits in the first byte of GInterfaceFlags::Flags.
static const uint32_t LOCK_FLAGS_MASK = 0xff;

// What the interface does about the hand for each action state.
struct HandStateTableEntry
{
	HAND_STATE (GInterface::*Calculate)();
	HAND_STATE State;
	bool       NoCross;
};

static const HandStateTableEntry HandStateTable[INTERFACE_ACTION_STATE_LAST] = {
	/* NORMAL */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* GUI */ {NULL, HAND_STATE_OVER_GAME_PANEL, true},
	/* LANDSCAPE */ {&GInterface::CalculateHandLandscapeState, HAND_STATE_NONE, false},
	/* WAIT_FOR_SELECT_LOCKED */ {NULL, HAND_STATE_OVER_OBJECT, true},
	/* LOCKED_SELECT */ {&GInterface::CalculateHandStateLockedSelect, HAND_STATE_NONE, false},
	/* WAIT_FOR_SELECT_LOCK_OFF */ {NULL, HAND_STATE_OVER_OBJECT, true},
	/* WAIT_FOR_SELECT_LOCK_OFF_COMPLETION */ {NULL, HAND_STATE_OVER_OBJECT, true},
	/* WAIT_FOR_PLACE_IN_HAND */ {NULL, HAND_STATE_OVER_OBJECT, true},
	/* USING_REC_SYSTEM */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* USING_CONT_REC_SYSTEM */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* HAND_OBJECT_LOCKED_APPLY_TO_POS */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* HAND_OBJECT_LOCKED_APPLY_TO_OBJECT */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* WAIT_FOR_APPLY_RELEASE */ {NULL, HAND_STATE_IN_THROW, false},
	/* WAIT_FOR_HAND_PLUCK */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* INTERFACE_OFF */ {&GInterface::CalculateHandStateIntOff, HAND_STATE_NONE, false},
	/* WAIT_FOR_GIVE */ {NULL, HAND_STATE_WAIT_FOR_GIVE, true},
	/* FIGHTING */ {NULL, HAND_STATE_FIGHT, false},
	/* BUBBLE_GRIP */ {NULL, HAND_STATE_BUBBLE_GRIP, true},
	/* WAIT_FOR_APPLY_RELEASE_NO_ACTION */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* WAIT_FOR_START_LOCKED_SELECT */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* WAIT_FOR_DELAY_ON_LEASH_SUPPLY */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* LEASH_INTERACT */ {NULL, HAND_STATE_LEASH_INTERACT, true},
	/* FIGHT_APPLY */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
	/* FIGHT_SELECT */ {&GInterface::CalculateHandStateNormal, HAND_STATE_NONE, false},
};

// The distance from the camera of what a human was drawn as, for what the cursor is over.
static float GetHumanCollideDistance(LH3DObject* object3d)
{
	LH3DBoundingBox& box = object3d->GetMesh()->BoundingBox;
	float            dx = object3d->matrix._41 - LH3DTech::g_camera.pos.x;
	float            dy = object3d->matrix._42 + box.size.y * object3d->scale - LH3DTech::g_camera.pos.y;
	float            dz = object3d->matrix._43 - LH3DTech::g_camera.pos.z;
	return sqrt(dx * dx + dy * dy + dz * dz) - (box.DiagonalLength * object3d->scale + LH3DTech::GetNearClipping());
}

// Whether the sphere around the mesh is clearly further from the camera than the object that the cursor is over.
static bool IsBehindCollidedObject(LH3DObject* object3d, float collided_distance)
{
	LH3DBoundingBox& box = object3d->GetMesh()->BoundingBox;
	const LHMatrix&  m = object3d->matrix;
	const LHPoint&   c = box.centre;
	float            x = c.z * m._31 + c.y * m._21 + c.x * m._11 + m._41;
	float            y = c.x * m._12 + c.z * m._32 + c.y * m._22 + m._42;
	float            z = c.x * m._13 + c.y * m._23 + c.z * m._33 + m._43;
	float            depth = LH3DTech::g_world_to_camera._13 * x + LH3DTech::g_world_to_camera._23 * y +
	                         LH3DTech::g_world_to_camera._33 * z + LH3DTech::g_world_to_camera._43;
	return depth > collided_distance + box.DiagonalLength * object3d->scale;
}

// The arrows a tooltip shows when the hand pitches or rotates the camera.
static const KEYALIGN TOOLTIP_ALIGN_ARROWS_VERTICAL = (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN);

static const KEYALIGN TOOLTIP_ALIGN_ARROWS_ALL =
	(KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);

typedef void (*ToolTipCalculator)(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                  HELP_EVENT_TYPE* event);

// What the hand tooltip says for each hand state. A state with a calculator leaves the choice to it.
struct HandStateToolTip
{
	ToolTipCalculator Calculate;
	BINDABLE_ACTIONS  Action;
	unsigned long     Text;
	KEYALIGN          Align;
	const char*       Name;
	HELP_EVENT_TYPE   Event;
};

static const HandStateToolTip HandStateToolTips[HAND_STATE_UNKNOWN + 1] = {
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "HAND_STATE_NONE", HELP_EVENT_TYPE_0}, // HAND_STATE_NONE
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Pointer Normal",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_POINTER_NORMAL
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Pointer Select",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_POINTER_SELECT
	{&GInterface::CalculateMoveToolTip, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Normal",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_NORMAL
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_19, KEYALIGN_ANCHOR_LEFT, "Can Select",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_CAN_SELECT
	{&GInterface::CalculateMagicCast, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Has Magic",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_HAS_MAGIC
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Has Magic Control",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_HAS_MAGIC_CONTROL
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Getting Info", HELP_EVENT_TYPE_0}, // HAND_STATE_GETTING_INFO
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_21, KEYALIGN_ANCHOR_LEFT, "Can Apply",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_CAN_APPLY
	{&GInterface::CalculatePickUpOrCatch, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Can Pick up",
	 HELP_EVENT_TYPE_0},                                                                  // HAND_STATE_CAN_PICK_UP
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Applying", HELP_EVENT_TYPE_0}, // HAND_STATE_APPLYING
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Dropping Object",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_DROPPING_OBJECT
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Over game panel",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_OVER_GAME_PANEL
	{&GInterface::CalculateCanSelectLock, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Can Select Lock",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_CAN_SELECT_LOCK
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_19, TOOLTIP_ALIGN_ARROWS_VERTICAL, "Select Lock",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_SELECT_LOCK
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_19, KEYALIGN_ANCHOR_LEFT, "Can Apply Lock",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_CAN_APPLY_LOCK
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_TOOLTIP_19, TOOLTIP_ALIGN_ARROWS_VERTICAL, "Apply Lock",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_APPLY_LOCK
	{NULL, BINDABLE_ACTION_NONE, HELP_TEXT_TOOLTIP_15, TOOLTIP_ALIGN_ARROWS_ALL, "Using Gesture",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_USING_GESTURE
	{&GInterface::CalculateOverObject, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Over Object",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_OVER_OBJECT
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_19, TOOLTIP_ALIGN_ARROWS_ALL, "Creature Interaction",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_CREATURE_INTERACTION
	{&GInterface::CalculateMoveToolTip, BINDABLE_ACTION_NONE, 0, TOOLTIP_ALIGN_ARROWS_ALL, "Grip Landscape",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_GRIP_LANDSCAPE
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_05, TOOLTIP_ALIGN_ARROWS_ALL, "Rotate Landscape",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_ROTATE_LANDSCAPE
	{NULL, BINDABLE_ACTION_ZOOM_ON, HELP_TEXT_TOOLTIP_136, TOOLTIP_ALIGN_ARROWS_VERTICAL, "Zoom Landscape",
	 HELP_EVENT_TYPE_0},                                                                  // HAND_STATE_ZOOM_LANDSCAPE
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "In Throw", HELP_EVENT_TYPE_0}, // HAND_STATE_IN_THROW
	{&GInterface::CalculateObjectInHand, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Object In Hand",
	 HELP_EVENT_TYPE_0},                                                             // HAND_STATE_OBJECT_IN_HAND
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Off", HELP_EVENT_TYPE_0}, // HAND_STATE_OFF
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Wait for Give",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_WAIT_FOR_GIVE
	{&GInterface::CalculateDuringFight, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Fight",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_FIGHT
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_18, TOOLTIP_ALIGN_ARROWS_VERTICAL, "Over Bubble",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_OVER_BUBBLE
	{NULL, BINDABLE_ACTION_ACTION, HELP_TEXT_TOOLTIP_18, TOOLTIP_ALIGN_ARROWS_VERTICAL, "Bubble Grip",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_BUBBLE_GRIP
	{&GInterface::CalculateInCitadel, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Inside Citadel",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_INSIDE_CITADEL
	{NULL, BINDABLE_ACTION_ACTION, 0, KEYALIGN_ANCHOR_LEFT, "Leash Interact",
	 HELP_EVENT_TYPE_0}, // HAND_STATE_LEASH_INTERACT
	{NULL, BINDABLE_ACTION_ACTION, 0, KEYALIGN_ANCHOR_LEFT, "Over leash", HELP_EVENT_TYPE_0}, // HAND_STATE_OVER_LEASH
	{NULL, BINDABLE_ACTION_NONE, 0, KEYALIGN_ANCHOR_LEFT, "Unknown", HELP_EVENT_TYPE_0},      // HAND_STATE_UNKNOWN
};

// Remembers the object that was drawn under the cursor when it is the nearest so far. A distance of zero asks for
// the object to be tested against the cursor pixel by pixel, to find the distance.
// BW1W120 005d56c0 BW1M119 0107d9c0
void GInterface::SendObjectDrawCollision(Object* object, float distance, LH3DObject* lh3d_object)
{
	if ((flags.Flags & LOCK_FLAGS_MASK) || !object->IsInteractable() || object->IsInMagicHand())
	{
		return;
	}
	if (distance == 0.0f)
	{
		LH3DObject* object3d = lh3d_object != NULL ? lh3d_object : (LH3DObject*)object->Game3dObject;
		if (Collide.object != NULL && IsBehindCollidedObject(object3d, Collide.ObjectDistance))
		{
			return;
		}
		if (object3d->IsHuman())
		{
			distance = GetHumanCollideDistance(object3d);
		}
		else
		{
			bool hit;
			if (object->info->type == OBJECT_TYPE_FOREST_TREE)
			{
				if (object->IsObjectInMap())
				{
					object->GetWorldMatrix(&object3d->matrix);
				}
				hit = object3d->CheckPixelCollide();
			}
			else
			{
				hit = object3d->CheckTriangleCollide();
			}
			if (!hit)
			{
				return;
			}
			distance = LH3DTech::GetNearClipping() / LH3DPrimitive::g_vertex_inside_triangle.rhw;
		}
	}
	if (Collide.ObjectDistance <= distance)
	{
		return;
	}
	Collide.SetObject(object, distance);
}

// Where the cursor is on the screen decides what it is over in the world.
// BW1W120 005d5980 BW1M119 01025e60
bool32_t GInterface::SendScreenCursorCollision(LHCoord* position)
{
	MapCoords coords;
	float     depth = 0.0f;
	if (GGame::g_game->landscape.GetMapCoordFromScreenCoord(position, &coords, &depth))
	{
		Collide.pos = coords;
		Collide.PosDistance = depth + CURSOR_COLLIDE_DISTANCE_BIAS;
		interface_collide.pos = coords;
		interface_collide.PosDistance = Collide.PosDistance;
		return true;
	}
	interface_collide.pos.SetToZero();
	interface_collide.PosDistance = FLT_MAX;
	return false;
}

// BW1W120 005d5a30 BW1M119 0136d240
bool32_t GInterface::SendBubbleCollision(Bubble* bubble, float distance)
{
	if (!(flags.Flags & INTERFACE_LOCK_MASK))
	{
		if (Collide.BubbleDistance <= distance)
		{
			return false;
		}
		Collide.bubble = bubble;
		Collide.BubbleDistance = distance;
	}
	return true;
}

// Picks what the cursor is over from the nearest of the object, the bubble, the land and the leash.
// BW1W120 005d5a70 BW1M119 010768d0
void GInterface::UpdateInterfaceCollide()
{
	bool leash_attached = status->LeashStatus->ObjectAttachedTo != NULL;
	if (!(flags.Flags & LOCK_FLAGS_MASK))
	{
		if (Collide.BubbleDistance < Collide.ObjectDistance)
		{
			Collide.ClearObject();
		}
		else if (Collide.PosDistance > Collide.ObjectDistance)
		{
			Collide.ClearBubble();
		}
		else
		{
			// The object is behind the land under the cursor: it only counts if the cursor is over its footprint.
			Game3DObject* object3d = Collide.object != NULL ? Collide.object->Game3dObject : NULL;
			if (object3d != NULL && object3d->GetMesh() != NULL)
			{
				LHPoint point;
				GLandscape::ConvertMapCoordToLandscapePoint(Collide.pos, point);
				float dx = point.x - object3d->matrix._41;
				float dz = point.z - object3d->matrix._43;
				LH3DBoundingBox& box = object3d->GetMesh()->BoundingBox;
				if (box.size.x * box.size.x + box.size.z * box.size.z > dx * dx + dz * dz)
				{
					Collide.ClearBubble();
				}
				else
				{
					Collide.ClearObject();
				}
			}
			else
			{
				Collide.ClearObject();
			}
		}

		float leash_distance;
		if (Collide.object != NULL)
		{
			if (leash_attached &&
			    LocalLeash->CheckCollide(LocalScreenCursorXY.x, LocalScreenCursorXY.y, 2.0f, NULL,
			                             &leash_distance) &&
			    Collide.ObjectDistance > leash_distance && Collide.object != NULL && !Collide.object->IsCreature())
			{
				Collide.ClearObject();
				Collide.leash = (Leash*)1;
				Collide.LeashDistance = leash_distance;
			}
		}
		else
		{
			bool bubble_nearer = Collide.PosDistance < Collide.BubbleDistance;
			if (bubble_nearer)
			{
				Collide.ClearBubble();
			}
			if (leash_attached &&
			    LocalLeash->CheckCollide(LocalScreenCursorXY.x, LocalScreenCursorXY.y, 2.0f, NULL,
			                             &leash_distance) &&
			    (bubble_nearer ? Collide.PosDistance : Collide.BubbleDistance) > leash_distance)
			{
				if (!bubble_nearer)
				{
					Collide.ClearBubble();
				}
				Collide.leash = (Leash*)1;
				Collide.LeashDistance = leash_distance;
			}
		}
	}

	if (Collide.object != NULL)
	{
		Collide.pos = Collide.object->Pos;
		Collide.PosDistance = Collide.ObjectDistance;
	}
	else if (Collide.bubble != NULL)
	{
		LHPoint bubble_pos = Collide.bubble->Pos;
		float   bubble_distance = Collide.BubbleDistance;
		Collide.pos = MapCoords(bubble_pos);
		Collide.PosDistance = bubble_distance;
	}

	if (Collide.object == HoverObject)
	{
		HoverTime += (int)LH3DTech::g_game_time_inc * 0.001f;
	}
	else
	{
		HoverTime = 0.0f;
		HoverObject = Collide.object;
	}
}

// Forgets the object under the cursor if the player can no longer interact with it.
// BW1W120 005d5df0 BW1M119 inlined
void GInterfaceCollide::ValidateObject()
{
	if (object != NULL)
	{
		if (object->IsInteractable())
		{
			return;
		}
		ClearObject();
	}
}

// Remembers the object under the cursor, but only if the player can interact with it.
// BW1W120 005d5e40 BW1M119 inlined
void GInterfaceCollide::SetObject(Object* new_object, float distance)
{
	if (new_object != NULL && new_object->IsInteractable() == 1)
	{
		object = new_object;
		ObjectDistance = distance;
	}
	else
	{
		ClearObject();
	}
}

// Locks the interface to the action being applied, unless it is already locked, and notes the turn it began.
// BW1W120 005d6540 BW1M119 015e1820
void GInterfaceFlags::SetApplyLock()
{
	if ((Flags & LOCK_FLAGS_MASK) == 0)
	{
		ApplyLock = 1;
		field_0xc = GGame::g_game->data.GetGameTurn();
	}
}

// BW1W120 005d67d0 BW1M119 0136edf0
void GInterface::CalculateInCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                    HELP_EVENT_TYPE* event)
{
	GGame::g_game->temple->CalculateTooltipsInsideCitadel(action, text, align);
}

// BW1W120 005d67f0 BW1M119 01087f60
bool32_t GInterface::CalculateLeashToolTip(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                           HELP_EVENT_TYPE* event)
{
	GLeashStatus* leash_status = GGame::g_game->MyInterface()->status->LeashStatus;
	Object*       object = GGame::g_game->MyInterface()->Collide.object;
	if (!leash_status->Activated)
	{
		return false;
	}
	GameThingWithPos* attached = leash_status->ObjectAttachedTo;
	if (attached != NULL)
	{
		if (attached == GGame::g_game->MyInterface()->Collide.object)
		{
			*action = BINDABLE_ACTION_ACTION;
			*text = HELP_TEXT_TOOLTIP_49;
			*event = HELP_EVENT_TYPE_41;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		}
		return false;
	}
	if (object == NULL)
	{
		*action = BINDABLE_ACTION_ACTION;
		*text = HELP_TEXT_TOOLTIP_FOCUS_CREATURE;
		*event = HELP_EVENT_TYPE_47;
		GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_47);
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return false;
	}
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature == NULL || !creature->IsMatureEnoughForAdvancedLeash() || object == creature ||
	    object->ValidAsInterfaceTarget() != true)
	{
		return false;
	}
	OneOffSpellSeed* spell_seed = dynamic_cast<OneOffSpellSeed*>(object);
	SpellIcon*       spell_icon = dynamic_cast<SpellIcon*>(object);
	if (spell_icon != NULL || spell_seed != NULL)
	{
		return false;
	}
	*action = BINDABLE_ACTION_ACTION;
	*text = HELP_TEXT_TOOLTIP_50;
	*event = HELP_EVENT_TYPE_40;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
	return false;
}

// BW1W120 005d6980 BW1M119 0101ee20
void GInterface::CalculateMoveToolTip(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                      HELP_EVENT_TYPE* event)
{
	if (CalculateLeashToolTip(action, text, align, event))
	{
		return;
	}
	*action = BINDABLE_ACTION_MOVE;
	CameraModeNew3* camera_mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
	uint32_t        mouse_flags = camera_mode != NULL ? camera_mode->MouseTriconFlags : 0;
	bool32_t        rotating =
		(mouse_flags & CAMERA_TRICON_INPUT_ROTATE) && (CameraHelp::EnabledFeatures & CAMERA_FEATURE_ROTATE);
	if ((mouse_flags & CAMERA_TRICON_INPUT_PITCH) && (CameraHelp::EnabledFeatures & CAMERA_FEATURE_PITCH))
	{
		*text = HELP_TEXT_TOOLTIP_04;
		*align = TOOLTIP_ALIGN_ARROWS_VERTICAL;
		*event = HELP_EVENT_TYPE_28;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (rotating)
	{
		*text = HELP_TEXT_TOOLTIP_05;
		*align = TOOLTIP_ALIGN_ARROWS_ALL;
		*event = HELP_EVENT_TYPE_25;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (GGame::g_game->MyInterface()->interface_collide.pos.IsWater())
	{
		GInterface* interface_ = GGame::g_game->MyInterface();
		LHPoint     point;
		GLandscape::ConvertMapCoordToLandscapePoint(interface_->interface_collide.pos, point);
		if (GGame::g_game->MyInterface()->InInfluence && FishRush::CollideWithFish(&point))
		{
			*action = BINDABLE_ACTION_ACTION;
			*text = HELP_TEXT_TOOLTIP_PICK_UP;
			*event = HELP_EVENT_TYPE_0;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
	}
	camera_mode = dynamic_cast<CameraModeNew3*>(GGame::g_game->GetCamera()->GetCurrentMode());
	if (camera_mode != NULL && camera_mode->ScreenCentreHit)
	{
		GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_44);
		if (camera_mode->HeadingDistance < TOOLTIP_ZOOM_MAX_HEADING_DISTANCE &&
		    GGame::g_game->GetCamera()->CalculatePitch() > TOOLTIP_ZOOM_MIN_PITCH &&
		    (CameraHelp::EnabledFeatures & CAMERA_FEATURE_ZOOM))
		{
			*action = BINDABLE_ACTION_ZOOM_IN;
			*text = HELP_TEXT_TOOLTIP_ZOOM_OUT;
			*event = HELP_EVENT_TYPE_29;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
	}
	*text = HELP_TEXT_TOOLTIP_MOVE;
	*align = TOOLTIP_ALIGN_ARROWS_ALL;
	*event = HELP_EVENT_TYPE_33;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
}

// BW1W120 005d6c10 BW1M119 0136e980
void GInterface::CalculateMagicCast(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                    HELP_EVENT_TYPE* event)
{
	GInterface* interface_ = GGame::g_game->MyInterface();
	if (!interface_->InInfluence)
	{
		CalculateMoveToolTip(action, text, align, event);
		return;
	}
	GInterfaceStatus* status = interface_->status;
	Object*           target = interface_->Collide.object;
	Object*           hand_object = status->GetFirstObjectInCurrentHand();
	SpellSeed*        spell_seed = hand_object->IsSpellSeed();
	if (spell_seed == NULL || spell_seed->info == NULL)
	{
		return;
	}
	MAGIC_TYPE magic_type =
		spell_seed->GetSpellSeedInfo()->GetMagicType((GESTURE_TYPE)interface_->SpellSelectionGesture);
	if (target != NULL)
	{
		if (!hand_object->ValidToApplyThisToObject(status, target))
		{
			CalculateMoveToolTip(action, text, align, event);
			return;
		}
		*action = BINDABLE_ACTION_ACTION;
		*text = HELP_TEXT_TOOLTIP_15;
		*event = HELP_EVENT_TYPE_9;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (!hand_object->ValidToApplyThisToMapCoord(status, interface_->Collide.pos))
	{
		CalculateMoveToolTip(action, text, align, event);
		return;
	}
	*action = BINDABLE_ACTION_ACTION;
	*text = HELP_TEXT_TOOLTIP_15;
	*event = HELP_EVENT_TYPE_9;
	if (magic_type >= MAGIC_TYPE_STORM_WIND_RAIN && magic_type <= MAGIC_TYPE_PHYSICAL_SHIELD)
	{
		*text = HELP_TEXT_TOOLTIP_127;
	}
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
}

// BW1W120 005d6d70 BW1M119 0136e6c0
void GInterface::CalculatePickUpOrCatch(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                        HELP_EVENT_TYPE* event)
{
	Object*     object = GGame::g_game->MyInterface()->Collide.object;
	GInterface* interface_ = GGame::g_game->MyInterface();
	if (interface_->Limits.OnlyInteractWithHighlights)
	{
		CalculateMoveToolTip(action, text, align, event);
		return;
	}
	if (object != NULL && (object->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) && object->Pos.Altitude() >= 0.0f)
	{
		*action = BINDABLE_ACTION_ACTION;
		*text = HELP_TEXT_TOOLTIP_14;
		*event = HELP_EVENT_TYPE_3;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (object->IsCannotBePickedUp() || CalculateLeashToolTip(action, text, align, event))
	{
		return;
	}
	OneOffSpellSeed* spell_seed = dynamic_cast<OneOffSpellSeed*>(object);
	if (spell_seed != NULL)
	{
		*text = spell_seed->GetOverwritePickUpToolTip();
		*event = HELP_EVENT_TYPE_0;
		ToolTips::SubmitToolTips(*text, *action, *align, true, event);
		return;
	}
	*action = BINDABLE_ACTION_ACTION;
	*event = HELP_EVENT_TYPE_2;
	uint32_t pick_up_text = object->GetOverwritePickUpToolTip();
	*text = pick_up_text != 0 ? pick_up_text : HELP_TEXT_TOOLTIP_PICK_UP;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
	if (!object->InterfaceValidToTap(GGame::g_game->MyInterface()->status))
	{
		return;
	}
	uint32_t tap_text = object->GetOverwriteTapToolTip();
	*text = tap_text != 0 ? tap_text : HELP_TEXT_TOOLTIP_08;
	*action = BINDABLE_ACTION_ACTION;
	*event = HELP_EVENT_TYPE_8;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
}

// BW1W120 005d6f40 BW1M119 01086dd0
void GInterface::CalculateObjectInHand(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                       HELP_EVENT_TYPE* event)
{
	Object* hand_object = GGame::g_game->MyInterface()->status->GetFirstObjectInCurrentHand();
	if (hand_object != NULL && hand_object->IsQueryIcon())
	{
		*action = BINDABLE_ACTION_ACTION;
		*text = HELP_TEXT_TOOLTIP_10;
		*event = HELP_EVENT_TYPE_42;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (!GGame::g_game->MyInterface()->InInfluence)
	{
		CalculateMoveToolTip(action, text, align, event);
		return;
	}
	Object* target = GGame::g_game->MyInterface()->Collide.object;
	*action = BINDABLE_ACTION_ACTION;
	if (target != NULL && hand_object != NULL)
	{
		GInterfaceStatus* status;
		if (target->IsScaffold() && hand_object->IsScaffold())
		{
			status = GGame::g_game->MyInterface()->status;
			if (!hand_object->ValidToApplyThisToObject(status, target))
			{
				goto default_tooltip;
			}
			*text = HELP_TEXT_TOOLTIP_51;
			*event = HELP_EVENT_TYPE_0;
		}
		else if (target->InterfaceValidToGiveObject(GGame::g_game->MyInterface()->status, hand_object) == 1)
		{
			*text = HELP_TEXT_TOOLTIP_21;
			*event = HELP_EVENT_TYPE_5;
		}
		else
		{
			status = GGame::g_game->MyInterface()->status;
			if (!hand_object->ValidToApplyThisToObject(status, target))
			{
				goto default_tooltip;
			}
			if (target->IsSacrificeAltar())
			{
				*text = HELP_TEXT_TOOLTIP_27;
				*event = HELP_EVENT_TYPE_7;
			}
			else
			{
				*text = HELP_TEXT_TOOLTIP_28;
				*event = HELP_EVENT_TYPE_6;
			}
		}
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
default_tooltip:
	*text = HELP_TEXT_TOOLTIP_124;
	if (hand_object != NULL)
	{
		uint32_t drop_text = hand_object->GetOverwriteDropToolTip();
		if (drop_text != 0)
		{
			*text = drop_text;
		}
	}
	*align = KEYALIGN_ANCHOR_LEFT;
	*event = HELP_EVENT_TYPE_0;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
	*text = HELP_TEXT_TOOLTIP_02;
	*align = TOOLTIP_ALIGN_ARROWS_ALL;
	*event = HELP_EVENT_TYPE_4;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
}

// BW1W120 005d7190 BW1M119 0136ddc0
void GInterface::CalculateOverObject(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                     HELP_EVENT_TYPE* event)
{
	if (CalculateLeashToolTip(action, text, align, event))
	{
		return;
	}
	Object*    object = GGame::g_game->MyInterface()->Collide.object;
	SpellIcon* spell_icon = object->CastSpellIcon();
	if (spell_icon == NULL || spell_icon->GetWorshipSpellIcon() == NULL)
	{
		MultiMapFixed* building = dynamic_cast<MultiMapFixed*>(object);
		if (building != NULL && (!building->IsBuilt() || !building->IsRepaired()) && !building->IsFeature() &&
		    (building->GetPlayer() == NULL || building->GetPlayer() == GGame::g_game->MyPlayer()))
		{
			*action = BINDABLE_ACTION_NONE;
			if (CameraHelp::EnabledFeatures & CAMERA_FEATURE_PITCH)
			{
				*text = HELP_TEXT_TOOLTIP_WOOD_REQUIRED;
				*event = HELP_EVENT_TYPE_0;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				*text = HELP_TEXT_TOOLTIP_BUILDING_COMPLETED;
				ToolTips::SubmitToolTips(*text, *action, *align, false, event);
				return;
			}
		}
	}
	ShowNeedsVisuals* show_needs = dynamic_cast<ShowNeedsVisuals*>(object);
	if (show_needs != NULL)
	{
		*text = HELP_TEXT_TOOLTIP_PICK_UP;
		if (show_needs->info == &GShowNeedsInfo::Infos[SHOW_NEEDS_INFO_WORKSHOP_WOOD])
		{
			*text = HELP_TEXT_TOOLTIP_WOOD_REQUIRED;
		}
		else if (show_needs->info == &GShowNeedsInfo::Infos[SHOW_NEEDS_INFO_HUNGER])
		{
			*text = HELP_TEXT_TOOLTIP_FOOD_DESIRE;
		}
		else if (show_needs->info == &GShowNeedsInfo::Infos[SHOW_NEEDS_INFO_LIFE])
		{
			*text = HELP_TEXT_TOOLTIP_REST_DESIRE;
		}
		*event = HELP_EVENT_TYPE_0;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (object == NULL)
	{
		CalculateMoveToolTip(action, text, align, event);
		return;
	}
	if (object->IsCitadelHeart())
	{
		*text = HELP_TEXT_TOOLTIP_TEMPLE_HEALTH;
		*event = HELP_EVENT_TYPE_0;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (object->IsTownCentre() || object->IsTotemStatue())
	{
		*text = HELP_TEXT_TOOLTIP_BELIEF_LEFT;
		*event = HELP_EVENT_TYPE_0;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		*text = HELP_TEXT_TOOLTIP_POPULATION;
		*event = HELP_EVENT_TYPE_0;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (object->IsCreature())
	{
		if (object->IsControlledByScript() || object->GetPlayer() == NULL ||
		    (object->GetPlayer() != GGame::g_game->MyPlayer() && !GGame::g_game->MyInterface()->InInfluence))
		{
			CalculateMoveToolTip(action, text, align, event);
			return;
		}
		*text = HELP_TEXT_TOOLTIP_19;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (!GGame::g_game->MyInterface()->InInfluence && object->InterfaceMustBeInInfluenceForInteraction())
	{
		CalculateMoveToolTip(action, text, align, event);
		return;
	}
	CitadelEntrance* entrance = dynamic_cast<CitadelEntrance*>(object);
	Workshop*        workshop = dynamic_cast<Workshop*>(object);
	spell_icon = object->CastSpellIcon();
	if (spell_icon != NULL)
	{
		*text = spell_icon->GetOverwriteTapToolTip();
		*event = HELP_EVENT_TYPE_0;
		ToolTips::SubmitToolTips(*text, *action, *align, true, event);
		return;
	}
	if (workshop != NULL && workshop->IsBuilt())
	{
		*text = HELP_TEXT_TOOLTIP_129;
		*event = HELP_EVENT_TYPE_0;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (entrance != NULL && entrance->Heart != NULL && entrance->Heart->IsBuilt())
	{
		if (entrance->Heart->GetPlayer() != GGame::g_game->MyPlayer())
		{
			return;
		}
		*action = BINDABLE_ACTION_ACTION;
		*text = HELP_TEXT_TOOLTIP_89;
		*event = HELP_EVENT_TYPE_0;
		ToolTips::SubmitToolTips(*text, *action, *align, false, event);
		return;
	}
	if (object->IsStoragePit(NULL))
	{
		*action = BINDABLE_ACTION_NONE;
		*text = HELP_TEXT_TOOLTIP_STORED;
		*event = HELP_EVENT_TYPE_0;
	}
	else if (object->IsSacrificeAltar())
	{
		*text = HELP_TEXT_TOOLTIP_PRAYER_ENERGY;
		*event = HELP_EVENT_TYPE_0;
	}
	else if (object->IsTownDesireFlag())
	{
		*action = BINDABLE_ACTION_NONE;
		*text = HELP_TEXT_TOOLTIP_NEED;
		*event = HELP_EVENT_TYPE_0;
	}
	else if (object->IsScriptHighlight())
	{
		*action = BINDABLE_ACTION_ACTION;
		if (static_cast<ScriptHighlight*>(object)->Active)
		{
			*text = HELP_TEXT_TOOLTIP_46;
			*event = HELP_EVENT_TYPE_34;
		}
		else
		{
			*text = HELP_TEXT_TOOLTIP_17;
			*event = HELP_EVENT_TYPE_35;
		}
	}
	else
	{
		if (!object->InterfaceValidToTap(GGame::g_game->MyInterface()->status) || object->IsCannotBePickedUp())
		{
			CalculateMoveToolTip(action, text, align, event);
			return;
		}
		uint32_t tap_text = object->GetOverwriteTapToolTip();
		*text = tap_text != 0 ? tap_text : HELP_TEXT_TOOLTIP_08;
		*action = BINDABLE_ACTION_ACTION;
		*event = HELP_EVENT_TYPE_8;
	}
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
}

// BW1W120 005d76c0 BW1M119 0136dbe0
void GInterface::CalculateDuringFight(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                      HELP_EVENT_TYPE* event)
{
	Object* object = GGame::g_game->MyInterface()->Collide.object;
	*action = BINDABLE_ACTION_ACTION;
	if (object != NULL && object->IsCreature())
	{
		if (object->GetPlayer() == GGame::g_game->MyPlayer())
		{
			*text = HELP_TEXT_TOOLTIP_23;
			*event = HELP_EVENT_TYPE_36;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
		if (object == GGame::g_game->MyPlayer()->GetCreature()->mind->agenda.SubActionAgenda.Partner)
		{
			*text = HELP_TEXT_TOOLTIP_24;
			*event = HELP_EVENT_TYPE_37;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
	}
	*text = HELP_TEXT_TOOLTIP_47;
	*event = HELP_EVENT_TYPE_39;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
}

// BW1W120 005d77c0 BW1M119 0136da00
void GInterface::CalculateCanSelectLock(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                        HELP_EVENT_TYPE* event)
{
	if (CalculateLeashToolTip(action, text, align, event))
	{
		return;
	}
	Object* object = GGame::g_game->MyInterface()->Collide.object;
	if (object != NULL)
	{
		if (object->IsTownCentre() || object->IsTotemStatue())
		{
			*text = HELP_TEXT_TOOLTIP_BELIEF_LEFT;
			*event = HELP_EVENT_TYPE_0;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			*text = HELP_TEXT_TOOLTIP_POPULATION;
			*event = HELP_EVENT_TYPE_0;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
		if (!object->IsInHandInteract())
		{
			*action = BINDABLE_ACTION_ACTION;
			*event = HELP_EVENT_TYPE_0;
			uint32_t interactable_text = object->GetOverwriteInteractableToolTip();
			*text = interactable_text != 0 ? interactable_text : HELP_TEXT_TOOLTIP_19;
			ToolTips::SubmitToolTips(*text, *action, *align, false, event);
			return;
		}
	}
	CalculateMoveToolTip(action, text, align, event);
}

// BW1W120 005d78d0 BW1M119 01087140
void GInterface::CalculateToolTip(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align,
                                  HELP_EVENT_TYPE* event)
{
	const HandStateToolTip& entry = HandStateToolTips[GGame::g_game->MyInterface()->HandState.hand_state];
	if (entry.Calculate != NULL)
	{
		entry.Calculate(action, text, align, event);
		return;
	}
	*action = entry.Action;
	*text = entry.Text;
	*align = entry.Align;
	*event = entry.Event;
	ToolTips::SubmitToolTips(*text, *action, *align, false, event);
}

// BW1W120 005d7e40 BW1M119 01077010
void GInterface::CalculateHandState()
{
	if (!IsActive())
	{
		HandState.hand_state = HAND_STATE_OFF;
		return;
	}
	if (GGame::g_game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
	{
		HandState.hand_state = HAND_STATE_INSIDE_CITADEL;
		return;
	}
	const HandStateTableEntry& entry = HandStateTable[ActionState];
	if (entry.Calculate == NULL)
	{
		HandState.hand_state = entry.State;
		if (entry.NoCross)
		{
			CameraModeNew3::SetNoCross(HAND_NO_CROSS_DISTANCE);
		}
		return;
	}
	HAND_STATE state = (this->*entry.Calculate)();
	HandState.hand_state = state != HAND_STATE_NONE ? state : CalculateHandStateNormal();
}

// BW1W120 005d7f20 BW1M119 01077820
HAND_STATE GInterface::CalculateHandStateNormal()
{
	Object* object = Collide.object;
	if (status->ObjectHeldInHand())
	{
		Object* held = status->GetFirstObjectInCurrentHand();
		if (held == NULL)
		{
			return HAND_STATE_NORMAL;
		}
		return held->IsSpellSeed() ? HAND_STATE_HAS_MAGIC : HAND_STATE_OBJECT_IN_HAND;
	}
	if (Collide.leash != NULL)
	{
		CameraModeNew3::SetNoCross(HAND_NO_CROSS_DISTANCE);
		return HAND_STATE_OVER_LEASH;
	}
	if (object == NULL)
	{
		if (Collide.bubble != NULL)
		{
			CameraModeNew3::SetNoCross(HAND_NO_CROSS_DISTANCE);
			return HAND_STATE_OVER_BUBBLE;
		}
		return HAND_STATE_NORMAL;
	}
	if (!object->IsInteractable())
	{
		return HAND_STATE_NORMAL;
	}
	if (InInfluence || !object->InterfaceMustBeInInfluenceForInteraction())
	{
		CameraModeNew3::SetNoCross(HAND_NO_CROSS_DISTANCE);
		if (object->ValidForLockedSelectProcess(status) == 1)
		{
			if ((flags.Flags & LOCK_FLAGS_MASK) && flags.Select)
			{
				return HAND_STATE_NORMAL;
			}
			return HAND_STATE_CAN_SELECT_LOCK;
		}
		if (object->ValidForLockedApplyProcess(status) == 1)
		{
			if ((flags.Flags & LOCK_FLAGS_MASK) && flags.Apply)
			{
				return HAND_STATE_APPLY_LOCK;
			}
			return HAND_STATE_CAN_APPLY_LOCK;
		}
		if (object->ValidForPlaceInHand(status) == 1 && !object->IsCannotBePickedUp())
		{
			return HAND_STATE_CAN_PICK_UP;
		}
	}
	return object->IsInteractable() ? HAND_STATE_OVER_OBJECT : HAND_STATE_NORMAL;
}

// BW1W120 005d8090 BW1M119 010a2800
HAND_STATE GInterface::CalculateHandLandscapeState()
{
	if ((flags.Flags & LOCK_FLAGS_MASK) && flags.Select)
	{
		if (flags.field_0x10_0 && (CameraHelp::EnabledFeatures & CAMERA_FEATURE_ZOOM))
		{
			return HAND_STATE_ZOOM_LANDSCAPE;
		}
		return HAND_STATE_GRIP_LANDSCAPE;
	}
	return HAND_STATE_NONE;
}

// BW1W120 005d80c0 BW1M119 inlined
HAND_STATE GInterface::CalculateHandStateLockedSelect()
{
	Object* object = Collide.object;
	if (object == NULL)
	{
		return HAND_STATE_NORMAL;
	}
	if (object->info->type == OBJECT_TYPE_CREATURE)
	{
		return object->CastCreature()->FightStarted ? HAND_STATE_SELECT_LOCK : HAND_STATE_CREATURE_INTERACTION;
	}
	return HAND_STATE_SELECT_LOCK;
}

// BW1W120 005d8100 BW1M119 0136d4a0
HAND_STATE GInterface::CalculateHandStateIntOff()
{
	if (InGameEditor())
	{
		return CalculateHandStateNormal();
	}
	return HAND_STATE_OFF;
}
