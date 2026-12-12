// Native implementation of the hand state tooltips that upstream has not decompiled yet.
#include <Black/Interface.h>

#include <Black/Camera.h>
#include <Black/CameraModeNew3.h>
#include <Black/Citadel.h>
#include <Black/CitadelEntrance.h>
#include <Black/CitadelHeart.h>
#include <Black/Creature.h>
#include <Black/CreatureAgenda.h>
#include <Black/CreatureMental.h>
#include <Black/Game.h>
#include <Black/GameThingWithPos.h>
#include <Black/HelpProfile.h>
#include <Black/InterfaceStatus.h>
#include <Black/Landscape.h>
#include <Black/LeashStatus.h>
#include <Black/MultiMapFixed.h>
#include <Black/Object.h>
#include <Black/OneOffSpellSeed.h>
#include <Black/Player.h>
#include <Black/ScriptHighlight.h>
#include <Black/ShowNeedsInfo.h>
#include <Black/ShowNeedsVisuals.h>
#include <Black/SpellIcon.h>
#include <Black/SpellSeed.h>
#include <Black/SpellSeedInfo.h>
#include <Black/Temple.h>
#include <Black/ToolTips.h>
#include <Black/Workshop.h>
#include <Black/camerahelp.h>
#include <LHALL/Released/Headers/LH3DDivers.h>
#include <chlasm/HelpTextEnums.h>

// The arrows a tooltip shows when the hand pitches or rotates the camera.
static const KEYALIGN TOOLTIP_ALIGN_ARROWS_VERTICAL = (KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN);
static const KEYALIGN TOOLTIP_ALIGN_ARROWS_ALL =
	(KEYALIGN)(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);

// The camera must be this close to what it looks at, and pitched at least this far, to offer zooming in.
#define TOOLTIP_ZOOM_MAX_HEADING_DISTANCE 15.0f
#define TOOLTIP_ZOOM_MIN_PITCH            0.55f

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
