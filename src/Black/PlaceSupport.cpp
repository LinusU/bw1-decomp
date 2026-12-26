#include "PlaceSupport.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DLine.h> /* For LH3DLine::AddLine */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::ProjectPoint */
#include <Lionhead/LH3DLib/development/LH3DText.h> /* For struct GatheringText */
#include <Lionhead/LH3DLib/development/LHPoint.h>  /* For struct LHPoint */
#include <Lionhead/LH3DLib/development/LHRegion.h> /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>        /* For LHSys */

#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "CreatureAttitudeConstants.h"
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include "EditorIconBase.h" /* For EditorIconBase::DrawBox */
#include "Game.h"           /* For GGame::g_game */
#include "MapCoords.h"      /* For struct MapCoords */

#ifndef VERSION_BW1W100
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#endif

LH3DColor      ShowLine::DefaultColor(0x7c, 0x2b, 0x40);
GatheringText* ShowLine::Font;

#ifndef VERSION_BW1W100
bool PlaceRectangle::Update(const MapCoords& pos, bool32_t select, bool32_t cancel)
{
	if (cancel)
	{
		Selecting = false;
		return false;
	}
	if (Selecting)
	{
		End = pos.GetLHPoint();
		if (select)
		{
			Selecting = false;
			return true;
		}
	}
	else if (select)
	{
		Start = pos.GetLHPoint();
		Selecting = true;
	}
	return false;
}

void PlaceRectangle::Draw()
{
	if (Selecting)
	{
		Draw(GetMinPoint(), GetWidth(), GetDepth(), &Color);
	}
}

void PlaceRectangle::ForEach(bool32_t(__cdecl* action)(const MapCoords& pos), float step)
{
	LHPoint first = GetMinPoint();
	LHPoint last = GetMaxPoint();
	LHPoint point = first;
	point.y = 0.0f;
	for (; point.x < last.x; point.x += step)
	{
		for (point.z = first.z; point.z < last.z; point.z += step)
		{
			MapCoords coords(point);
			if (!action(coords))
			{
				return;
			}
		}
	}
}

LHPoint PlaceRectangle::GetMinPoint()
{
	LHPoint point;
	point.x = min(Start.x, End.x);
	point.z = min(Start.z, End.z);
	point.y = LH3DIsland::GetAltitude(point);
	point.y = 0.0f;
	return point;
}

LHPoint PlaceRectangle::GetMaxPoint()
{
	LHPoint point;
	point.x = max(Start.x, End.x);
	point.z = max(Start.z, End.z);
	point.y = LH3DIsland::GetAltitude(point);
	point.y = 0.0f;
	return point;
}

MapCoords PlaceRectangle::GetMinCoords()
{
	MapCoords coords;
	GLandscape::ConvertLandscapePointToMapCoord(GetMinPoint(), coords);
	return coords;
}

MapCoords PlaceRectangle::GetMaxCoords()
{
	MapCoords coords;
	GLandscape::ConvertLandscapePointToMapCoord(GetMaxPoint(), coords);
	return coords;
}

float PlaceRectangle::GetWidth()
{
	return GetMaxPoint().x - GetMinPoint().x;
}

float PlaceRectangle::GetDepth()
{
	return GetMaxPoint().z - GetMinPoint().z;
}

bool PlaceRectangle::Contains(const MapCoords& pos)
{
	LHPoint first = GetMinPoint();
	LHPoint last = GetMaxPoint();
	LHPoint point = pos.GetLHPoint();
	if (point.x >= first.x && point.x < last.x && point.z >= first.z && point.z < last.z)
	{
		return true;
	}
	return false;
}

void PlaceRectangle::Draw(const LHPoint& origin, float width, float depth, LH3DColor* color)
{
	float stepX = MAP_COORDS_METRES_PER_CELL;
	if (width <= 0.0f)
	{
		stepX = -MAP_COORDS_METRES_PER_CELL;
	}
	float stepZ = MAP_COORDS_METRES_PER_CELL;
	if (depth <= 0.0f)
	{
		stepZ = -MAP_COORDS_METRES_PER_CELL;
	}

	LHPoint first = origin;
	first.y += LH3DIsland::GetAltitude(first);
	LHPoint last = first;
	last.y += PLACE_RECTANGLE_POST_HEIGHT;
	LH3DLine::AddLine(first, last, color, NULL);

	first.Set(first.x + width, first.y, first.z + depth);
	last = first;
	last.y += PLACE_RECTANGLE_POST_HEIGHT;
	LH3DLine::AddLine(first, last, color, NULL);

	if (width != 0.0f || depth != 0.0f)
	{
		first = origin;
		last = origin;
		last.x = first.x + width;
		last.z = first.z + depth;
		for (float height = 0.0f; height < PLACE_RECTANGLE_LINE_HEIGHT; height += PLACE_RECTANGLE_LINE_STEP)
		{
			last.y = first.y = height;
			DrawEdge(first, first.x + width, first.z, stepX, 0.0f, height, color);
			DrawEdge(first, first.x, first.z + depth, 0.0f, stepZ, height, color);
			DrawEdge(last, last.x - width, last.z, -stepX, 0.0f, height, color);
			DrawEdge(last, last.x, last.z - depth, 0.0f, -stepZ, height, color);
		}
	}
}

void PlaceRectangle::DrawEdge(const LHPoint& start, float end_x, float end_z, float step_x, float step_z, float height,
                              LH3DColor* color)
{
	LHPoint from = start;
	from.y = LH3DIsland::GetAltitude(from) + height;
	float x = from.x;
	float z = from.z;
	while ((x != end_x || step_x == 0.0f) && (z != end_z || step_z == 0.0f))
	{
		if (step_x < 0.0)
		{
			x = max(x + step_x, end_x);
		}
		else
		{
			x = min(x + step_x, end_x);
		}
		if (step_z < 0.0)
		{
			z = max(z + step_z, end_z);
		}
		else
		{
			z = min(z + step_z, end_z);
		}
		LHPoint to(x, height, z);
		to.y = LH3DIsland::GetAltitude(to) + height;
		LH3DLine::AddLine(from, to, color, NULL);
		from = to;
	}
}
#endif

ShowLine::ShowLineItem ShowLine::Items[SHOW_LINE_LAST] = {
	ShowLineItem(LH3DColor(0xff, 0xff, 0xff), "SHOW START POS:", true, false),                //
	ShowLineItem(LH3DColor(0x80, 0x00, 0x80), "SHOW TOWN:", true, false),                     //
	ShowLineItem(LH3DColor(0xff, 0x00, 0xff), "SHOW SELECTED TOWN:", true, false),            //
	ShowLineItem(LH3DColor(0xff, 0x00, 0x00), "SHOW PAINT LINE:", true, false),               //
	ShowLineItem(LH3DColor(0xff, 0x00, 0x00), "SHOW CLIMATE:", true, false),                  //
	ShowLineItem(LH3DColor(0x00, 0x80, 0x00), "SHOW FOREST:", false, false),                  //
	ShowLineItem(LH3DColor(0x00, 0x80, 0x00), "SHOW TREE:", true, false),                     //
	ShowLineItem(LH3DColor(0x00, 0x00, 0x80), "SHOW INFLULENCE:", true, false),               //
	ShowLineItem(LH3DColor(0x00, 0x00, 0x00), "SHOW ARENA:", true, false),                    //
	ShowLineItem(LH3DColor(0xff, 0xff, 0xff), "SHOW PLANNED:", true, false),                  //
	ShowLineItem(LH3DColor(0x42, 0x37, 0xff), "SHOW ARTIFACT:", true, false),                 //
	ShowLineItem(LH3DColor(0xff, 0xff, 0x37), "SHOW DEBUG:", false, false),                   //
	ShowLineItem(LH3DColor(0xff, 0x00, 0xff), "SHOW FOOTPATHS:", false, false),               //
	ShowLineItem(LH3DColor(0x00, 0xff, 0x00), "SHOW SELECTED FOREST:", true, false),          //
	ShowLineItem(LH3DColor(0x00, 0x00, 0x00), "SHOW FOOTBALL DEBUG:", true, false),           //
	ShowLineItem(LH3DColor(0x19, 0x19, 0x19), "SHOW VILLAGER VISION:", false, false),         //
	ShowLineItem(LH3DColor(0x7d, 0x19, 0x7d), "SHOW SPELL DISPENSER:", true, false),          //
	ShowLineItem(LH3DColor(0xff, 0xff, 0xff), "SHOW WORSHIP SITE POINTS:", false, false),     //
	ShowLineItem(LH3DColor(0x37, 0x37, 0x37), "Town Percent At Worship Site:", false, false), //
};

#ifndef VERSION_BW1W100
ShowLine::ShowLine() {}

void ShowLine::Init()
{
	Font = GatheringText::gamefont[GAME_FONT_DEFAULT];
}

void ShowLine::Line(SHOW_LINE line, const MapCoords& pos, float height)
{
	if (GetItems()[line].Show)
	{
		LHPoint from;
		LHPoint to;
		to = from = pos.GetLHPoint();
		from.y += height;
		LH3DLine::AddLine(from, to, &GetColor(line), NULL);
	}
}
#endif

void ShowLine::Line(SHOW_LINE line, const MapCoords& from, const MapCoords& to, float value, float height)
{
	if (GetItems()[line].Show)
	{
		Line(line, from, to, height);
		char text[100];
		sprintf(text, "%.2f", value);
		TextLine(line, to, text, SHOW_LINE_TEXT_HEIGHT, NULL);
	}
}

void ShowLine::Line(SHOW_LINE line, const MapCoords& from, const MapCoords& to, float height)
{
	if (GetItems()[line].Show)
	{
		LHPoint start = from.GetLHPoint();
		LHPoint end = to.GetLHPoint();
		start.y += height;
		end.y += height;
		LH3DLine::AddLine(start, end, &GetColor(line), NULL);
	}
}

#ifndef VERSION_BW1W100
void ShowLine::Circle(SHOW_LINE line, const MapCoords& pos, float radius)
{
	if (GetItems()[line].Show)
	{
		pos.DrawCircle(radius, (unsigned long)(radius * 2.0f), &GetColor(line), SHOW_LINE_HEIGHT);
	}
}
#endif

void ShowLine::TextLine(SHOW_LINE line, const MapCoords& pos, char* text, float height, LH3DColor* color)
{
	if (GetItems()[line].Show && Font != NULL)
	{
		LHPoint point = pos.GetLHPoint();
		point.y += height;
		int   x;
		int   y;
		float depth;
		if (LH3DTech::ProjectPoint(&point, &x, &y, &depth) == LH3D_PROJECT_ON_SCREEN)
		{
			LHPoint from((float)x, (float)y, depth);
			LHPoint to = from;
			to.y -= height;
			LH3DColor lineColor = color != NULL ? *color : GetColor(line);
			LH3DLine::AddLine(from, to, &lineColor, NULL);
			float    size = LHSys.screen.Height() * SHOW_LINE_TEXT_SIZE;
			float    width = Font->GetStringWidth(text, strlen(text), size);
			LHRegion region;
			region.Set(x, y, width, size);
			LH3DColor boxColor;
			boxColor.b = 0xff - lineColor.b;
			boxColor.g = 0xff - lineColor.g;
			boxColor.r = 0xff - lineColor.r;
			boxColor.a = 0xff;
			EditorIconBase::DrawBox(&region, &boxColor, 0xff, false);
			float          textY = y;
			float          textX = x;
			int            length = strlen(text);
			GatheringText* font = Font;
			font->DrawTextRaw(CHAR2WCHAR(text), length, textX, textY, depth, size, &lineColor, false, NULL, 0.0f,
			                  EDITOR_ICON_TEXT_CLIP_BOTTOM);
		}
	}
}

#ifndef VERSION_BW1W100
void ShowLine::ShowMapCell(SHOW_LINE line, const MapCoords& pos)
{
	if (GetItems()[line].Show)
	{
		pos.ShowMapCell(&GetColor(line));
	}
}

void ShowLine::LineFromHand(SHOW_LINE line, const MapCoords& pos)
{
	if (GetItems()[line].Show)
	{
		LHPoint from = GGame::g_game->MyInterface()->GetStatus()->GetHandPos();
		LHPoint to = pos.GetLHPoint();
		from.y += SHOW_LINE_HEIGHT;
		LH3DLine::AddLine(from, to, &GetColor(line), NULL);
	}
}
#endif

LH3DColor ShowLine::GetColor(SHOW_LINE line)
{
	if (GetItems()[line].Flash &&
	    GGame::g_game->data.RealGameTurn % SHOW_LINE_FLASH_PERIOD > (SHOW_LINE_FLASH_PERIOD - 1) / 2)
	{
		LH3DColor color;
		color.Set(0xff, 0xff - GetItems()[line].Color.GetR(), 0xff - GetItems()[line].Color.GetG(),
		          0xff - GetItems()[line].Color.GetB());
		return color;
	}
	return GetItems()[line].Color;
}
