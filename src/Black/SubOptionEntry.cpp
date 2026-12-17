#include "SubOptionEntry.h"

#include <string.h>
#include <windows.h> /* For HINSTANCE in LHSystem.h */

#include <Lionhead/LH3DLib/development/SubMeshDrawData.h>
#include <Lionhead/LHLib/ver5.0/LHKey.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

#include "Game.h"
#include "Interface.h"
#include "TempleRoom.h"

#define SUB_OPTION_ENTRY_HIGHLIGHT_RED_SCALE  12.0f
#define SUB_OPTION_ENTRY_HIGHLIGHT_BLUE_SCALE 20.0f
#define SUB_OPTION_ENTRY_HIGHLIGHT_FADE       0.002f
#define SUB_OPTION_ENTRY_PRESSED_DEPTH        -0.3f

uint32_t SubOptionEntryButton::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

uint32_t SubOptionEntryCheckBoxUnChecked::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

uint32_t SubOptionEntryCheckBoxChecked::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

uint32_t SubOptionEntrySlider::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

uint32_t SubOptionEntryPicture::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

uint32_t SubOptionEntryScroll::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

uint32_t SubOptionEntryListBox::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

uint32_t SubOptionEntryFrame::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return 0;
}

static void StartPressImmersion()
{
	GInterface* gameInterface = GGame::g_game->MyInterface();
	if (gameInterface != NULL)
	{
		gameInterface->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS, IMM_EFFECT_DONT_CHANGE);
	}
}

static void ResetDrawData(SubOptionEntry& entry, SubMeshDrawData& draw_data, int selected, int hit)
{
	entry.FillSubMeshData(draw_data, selected, hit);
	draw_data.SubMeshIndex = entry.SubMesh;
	draw_data.Color = LH3DColor(0xff, 0xff, 0xff, 0xff);
	draw_data.Matrix.SetIdentity();
	draw_data.field_0x54 = LH3DColor(0, 0, 0, 0xff);
	draw_data.field_0x58 = 0;
	draw_data.field_0x5c = 0;
	draw_data.Material = NULL;
}

static void GetWidgetLook(SubOptionEntry& entry, SubMeshDrawData& draw_data, int hit, CallbackData& data)
{
	memset(&data, 0, sizeof(data));
	data.SubMesh = entry.SubMesh;
	data.Highlighted = hit;
	entry.GetCallback(data);
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
}

static void GetWidgetRemap(SubMeshDrawData& draw_data, CallbackData& data)
{
	draw_data.Material = data.Material;
	draw_data.RemapMinU = data.U0;
	draw_data.RemapMinV = data.V0;
	draw_data.RemapMaxU = data.U1;
	draw_data.RemapMaxV = data.V1;
}

static void CallSetCallback(SubOptionEntry& entry)
{
	CallbackData data;
	memset(&data, 0, sizeof(data));
	data.SubMesh = entry.SubMesh;
	entry.SetCallback(data);
}

void SubOptionEntry::FillSubMeshData(SubMeshDrawData& draw_data, int param_2, int param_3)
{
	if (param_3)
	{
		uint8_t red = (uint8_t)(int)(TempleRoom::HighlightTime * SUB_OPTION_ENTRY_HIGHLIGHT_RED_SCALE *
		                             SUB_OPTION_ENTRY_HIGHLIGHT_FADE);
		uint8_t blue = (uint8_t)(int)(TempleRoom::HighlightTime * SUB_OPTION_ENTRY_HIGHLIGHT_BLUE_SCALE *
		                              SUB_OPTION_ENTRY_HIGHLIGHT_FADE);
		draw_data.Specular = LH3DColor(red, red, blue, 0xff);
	}
	else
	{
		draw_data.Specular = LH3DColor(0, 0, 0, 0xff);
	}
	draw_data.Material = NULL;
	draw_data.SubMeshIndex = SubMesh;
}

SubOptionEntry::SubOptionEntry(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh,
                               bool32_t param_4, bool32_t param_5)
{
	SubMesh = sub_mesh;
	field_0x8 = param_4;
	field_0xc = param_5;
	SetCallback = set_callback;
	GetCallback = get_callback;
}

SubOptionEntryButton::SubOptionEntryButton(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 0, 1)
{
	Pressed = 0;
}

SubOptionEntryCheckBoxUnChecked::SubOptionEntryCheckBoxUnChecked(OptionCallback set_callback,
                                                                 OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 1, 1)
{
	Pressed = 0;
}

SubOptionEntryCheckBoxChecked::SubOptionEntryCheckBoxChecked(OptionCallback set_callback, OptionCallback get_callback,
                                                             uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 1, 1)
{
	Pressed = 0;
}

SubOptionEntrySlider::SubOptionEntrySlider(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh,
                                           uint8_t thumb_sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 1, 1)
{
	ThumbSubMesh = thumb_sub_mesh;
}

SubOptionEntryPicture::SubOptionEntryPicture(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 1, 1)
{
}

SubOptionEntryScroll::SubOptionEntryScroll(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 0, 1)
{
	DragDelta = 0;
	Dragging = 0;
}

SubOptionEntryText::SubOptionEntryText(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 0, 1)
{
}

SubOptionEntryListBox::SubOptionEntryListBox(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 0, 1)
{
	Dragging = 0;
	DragDelta = 0;
}

SubOptionEntryFrame::SubOptionEntryFrame(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 0, 1)
{
}

void SubOptionEntryButton::GetSubMeshData(SubMeshDrawData& draw_data, int param_2, int param_3)
{
	CallbackData data;
	ResetDrawData(*this, draw_data, param_2, param_3);
	if (Pressed)
	{
		draw_data.Matrix._43 = SUB_OPTION_ENTRY_PRESSED_DEPTH;
	}
	GetWidgetLook(*this, draw_data, param_3, data);
}

uint32_t SubOptionEntryButton::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed)
		{
			StartPressImmersion();
		}
		Pressed = 1;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = 0;
		if (data)
		{
			CallSetCallback(*this);
		}
		break;
	}
	return 0;
}

void SubOptionEntryCheckBoxUnChecked::GetSubMeshData(SubMeshDrawData& draw_data, int param_2, int param_3)
{
	CallbackData data;
	ResetDrawData(*this, draw_data, param_2, param_3);
	GetWidgetLook(*this, draw_data, param_3, data);
}

uint32_t SubOptionEntryCheckBoxUnChecked::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed)
		{
			StartPressImmersion();
		}
		Pressed = 1;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = 0;
		if (data)
		{
			CallSetCallback(*this);
		}
		break;
	}
	return 0;
}

void SubOptionEntryCheckBoxChecked::GetSubMeshData(SubMeshDrawData& draw_data, int param_2, int param_3)
{
	CallbackData data;
	ResetDrawData(*this, draw_data, param_2, param_3);
	GetWidgetLook(*this, draw_data, param_3, data);
}

uint32_t SubOptionEntryCheckBoxChecked::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed)
		{
			StartPressImmersion();
		}
		Pressed = 1;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = 0;
		if (data)
		{
			CallSetCallback(*this);
		}
		break;
	}
	return 0;
}

void SubOptionEntrySlider::GetSubMeshData(SubMeshDrawData& draw_data, int param_2, int param_3)
{
	FillSubMeshData(draw_data, param_2, param_3);
}

uint32_t SubOptionEntrySlider::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	return 0;
}

void SubOptionEntryPicture::GetSubMeshData(SubMeshDrawData& draw_data, int param_2, int param_3)
{
	CallbackData data;
	ResetDrawData(*this, draw_data, param_2, param_3);
	GetWidgetLook(*this, draw_data, param_3, data);
	GetWidgetRemap(draw_data, data);
}

uint32_t SubOptionEntryPicture::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	if ((message == INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED ||
	     message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED) &&
	    data)
	{
		StartPressImmersion();
		CallSetCallback(*this);
	}
	return 0;
}

void SubOptionEntryScroll::GetSubMeshData(SubMeshDrawData& draw_data, int param_2, int param_3)
{
	CallbackData data;
	ResetDrawData(*this, draw_data, param_2, param_3);
	memset(&data, 0, sizeof(data));
	data.SubMesh = SubMesh;
	data.Highlighted = param_3;
	data.ScrollAmount = DragDelta;
	GetCallback(data);
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
	GetWidgetRemap(draw_data, data);
}

uint32_t SubOptionEntryScroll::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Dragging)
		{
			StartPressImmersion();
		}
		Dragging = 1;
		CallSetCallback(*this);
		LastMouseY = coord.y;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Dragging = 0;
		DragDelta = 0;
		break;
	}
	if (Dragging == 1)
	{
		DragDelta = coord.y - LastMouseY;
		LastMouseY = coord.y;
	}
	return 0;
}

void SubOptionEntryText::GetSubMeshData(SubMeshDrawData& draw_data, int param_2, int param_3)
{
	CallbackData data;
	ResetDrawData(*this, draw_data, param_2, param_3);
	GetWidgetLook(*this, draw_data, param_3, data);
	GetWidgetRemap(draw_data, data);
}

uint32_t SubOptionEntryText::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	return 0;
}

uint32_t SubOptionEntryText::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	CallbackData data;
	memset(&data, 0, sizeof(data));
	data.SubMesh = SubMesh;
	GetCallback(data);
	if (key == KB_BACKSPACE)
	{
		size_t length = strlen(data.Text);
		if (length != 0)
		{
			data.Text[length - 1] = '\0';
		}
	}
	else if (key != KB_RETURN)
	{
		char   character = LHSys::GetKeyboard().LHKeyToAscii(key, (modifiers & LH_MOD_SHIFT) != 0);
		size_t length = strlen(data.Text);
		data.Text[length] = character;
		data.Text[length + 1] = '\0';
	}
	SetCallback(data);
	return 0;
}

void SubOptionEntryListBox::GetSubMeshData(SubMeshDrawData& draw_data, int param_2, int param_3)
{
	CallbackData data;
	ResetDrawData(*this, draw_data, param_2, param_3);
	memset(&data, 0, sizeof(data));
	data.SubMesh = SubMesh;
	data.Highlighted = param_3;
	data.ScrollAmount = DragDelta;
	GetCallback(data);
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
	GetWidgetRemap(draw_data, data);
}

uint32_t SubOptionEntryListBox::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Dragging)
		{
			StartPressImmersion();
		}
		Dragging = 1;
		LastMouseY = coord.y;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Dragging = 0;
		if (data)
		{
			CallSetCallback(*this);
		}
		DragDelta = 0;
		break;
	}
	if (Dragging == 1)
	{
		DragDelta = coord.y - LastMouseY;
		LastMouseY = coord.y;
	}
	return 0;
}

void SubOptionEntryFrame::GetSubMeshData(SubMeshDrawData& draw_data, int param_2, int param_3)
{
	CallbackData data;
	ResetDrawData(*this, draw_data, param_2, param_3);
	GetWidgetLook(*this, draw_data, param_3, data);
	draw_data.Material = NULL;
}

uint32_t SubOptionEntryFrame::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, int data)
{
	return 0;
}
