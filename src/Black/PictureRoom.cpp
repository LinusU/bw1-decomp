#include "PictureRoom.h"

#include "alexmfc.h" /* For NeedsBiggerText */
#include "ChallengeRoomCamera.h"
#include "Temple.h"
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>

// BW1W120 00e01ec8
LH3DMaterial* PictureRoomBase::PictureMaterials[PICTURE_ROOM_PICTURE_TEXTURE_COUNT];
// BW1W120 00e01ed4
LH3DTexture* PictureRoomBase::PictureTextures[PICTURE_ROOM_PICTURE_TEXTURE_COUNT];
// BW1W120 00e01ee0
LH3DTexture* PictureRoomBase::HiResPictureTexture;
// BW1W120 00e01ee4
LH3DMaterial* PictureRoomBase::HiResPictureMaterial;

uint32_t PictureRoomBase::HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
bool32_t PictureRoomBase::HiResPictureShown;

int GetScrollTextSize()
{
	return NeedsBiggerText() ? PICTURE_ROOM_SCROLL_TEXT_SIZE_LARGE_GLYPHS : PICTURE_ROOM_SCROLL_TEXT_SIZE_NORMAL;
}

#define PICTURE_ROOM_DEFAULT_CAMERA_ZOOM_MIN 9.0f
#define PICTURE_ROOM_DEFAULT_CAMERA_ZOOM_MAX 80.0f
#define PICTURE_ROOM_INNER_ROOM_FIELD_0XC    37.0f
#define PICTURE_ROOM_FLOOR_ALPHA_REFLECTIVE  0xd0
#define PICTURE_ROOM_FLOOR_ALPHA_OPAQUE      0xff

// BW1W120 0078f660
static void ResetPictures()
{
	for (int i = 0; i < PICTURE_ROOM_PICTURE_TEXTURE_COUNT; i++)
	{
		PictureRoomBase::PictureTextures[i] = NULL;
		PictureRoomBase::PictureMaterials[i] = NULL;
	}
	PictureRoomBase::HiResPictureTexture = NULL;
	PictureRoomBase::HiResPictureMaterial = NULL;
	PictureRoomBase::HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
	PictureRoomBase::HiResPictureShown = false;
}

// BW1W120 0078f110
PictureRoomBase::PictureRoomBase(const char* name) : TempleRoom(name)
{
	ResetPictures();

	DomeMesh = NULL;
	DomeObject = NULL;
	ExtraMesh = NULL;
	ExtraObject = NULL;
	FloorMeshName = NULL;
	CameraZoomMin = PICTURE_ROOM_DEFAULT_CAMERA_ZOOM_MIN;
	CameraZoomMax = PICTURE_ROOM_DEFAULT_CAMERA_ZOOM_MAX;
	RoomType = 0;
	CameraPoints[0].Set(0.0f, -7.0f, 8.0f);
	CameraPoints[2].Set(0.0f, 6.0f, -4.0f);
	CameraPoints[1].Set(0.0f, 7.0f, 10.0f);
	CameraPoints[3].Set(0.0f, -6.0f, -4.0f);
	CameraFlag = 0;
}

// BW1W120 0078f1d0
bool32_t PictureRoomBase::IsAvailable()
{
	return true;
}

// BW1W120 0078f1e0
PictureRoomBase::~PictureRoomBase() {}

// BW1W120 0078f1f0
void PictureRoomBase::Draw()
{
	if (FloorMeshName != NULL)
	{
		if (LH3DLevelOfDetail::g_citadellod.Reflections && LH3DLevelOfDetail::g_citadellod.Lightmaps)
		{
			inner_room->Draw(true, ControlDrawData, NumControls);
			DrawAdditional(true);
			inner_room->DrawGlow(true);
			inner_room->DrawFloor(PICTURE_ROOM_FLOOR_ALPHA_REFLECTIVE);
		}
		else
		{
			inner_room->DrawFloor(PICTURE_ROOM_FLOOR_ALPHA_OPAQUE);
		}
	}
	DomeObject->SetNeedClipping(true);
	DomeObject->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
	DomeObject->Draw();
	if (ExtraObject != NULL)
	{
		ExtraObject->SetNeedClipping(true);
		ExtraObject->SetColorSpecular(Temple::CitadelColour.GetColor(), Temple::CitadelSpecular.GetColor());
		ExtraObject->Draw();
	}
	TempleRoom::Draw();
}

// BW1W120 0078f2d0
void PictureRoomBase::CloseEngine()
{
	if (!EngineInitialised)
	{
		return;
	}
	TempleRoom::CloseEngine();
	if (DomeMesh != NULL)
	{
		DomeMesh->Release();
	}
	if (DomeObject != NULL)
	{
		DomeObject->Release();
	}
	if (ExtraMesh != NULL)
	{
		ExtraMesh->Release();
	}
	if (ExtraObject != NULL)
	{
		ExtraObject->Release();
	}
}

// BW1W120 0078f320
void PictureRoomBase::InitEngine()
{
	TempleRoom::InitEngine(MeshName, FloorMeshName, LightsName, CameraName);

	// The inner room starts at the room's position.
	inner_room->Position = RoomPosition;
	inner_room->Radius = PICTURE_ROOM_INNER_ROOM_FIELD_0XC;

	DomeMesh = LH3DMesh::CreateFromHD(DomeMeshName, false);
	DomeObject = LH3DObject::Create(LH3DObject::STATIC);
	DomeObject->SetMesh(DomeMesh, NULL, NULL);
	DomeObject->SetDynamicLighting(true);
	DomeObject->SetPosition(LHPoint(0.0f, 0.0f, 0.0f), 0.0f, 1.0f);
	DomeObject->importance = 0.0f;
	if (ExtraMeshName != NULL)
	{
		ExtraMesh = LH3DMesh::CreateFromHD(ExtraMeshName, false);
		ExtraObject = LH3DObject::Create(LH3DObject::STATIC);
		ExtraObject->SetMesh(ExtraMesh, NULL, NULL);
		ExtraObject->SetDynamicLighting(true);
		ExtraObject->SetPosition(LHPoint(0.0f, 0.0f, 0.0f), 0.0f, 1.0f);
		ExtraObject->importance = 0.0f;
	}
	else
	{
		ExtraMesh = NULL;
		ExtraObject = NULL;
	}

	camera->Close();
	if (camera != NULL)
	{
		delete camera;
	}
	ChallengeRoomCamera* pictureCamera = NEW(165) ChallengeRoomCamera;
	camera = pictureCamera;
	pictureCamera->Init(CameraName);
	pictureCamera->RoomType = RoomType;
	pictureCamera->ZoomMin = CameraZoomMin;
	pictureCamera->ZoomMax = CameraZoomMax;
	for (int i = 0; i < PICTURE_ROOM_CAMERA_POINT_COUNT; i++)
	{
		pictureCamera->CameraPoints[i] = CameraPoints[i];
	}
	pictureCamera->CameraFlag = CameraFlag;
	DestroyHiResPicture();
	HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
}

// BW1W120 0078f5d0
void PictureRoomBase::Update()
{
	TempleRoom::Update();
}

// BW1W120 0078f5e0
void PictureRoomBase::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	TempleRoom::UpdateMouse(coord, message);
}

// BW1W120 0078f600
void PictureRoomBase::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	TempleRoom::UpdateKeyboard(key, modifiers);
}

// BW1W120 0078f620
void PictureRoomBase::DestroyHiResPicture()
{
	if (HiResPictureTexture != NULL)
	{
		HiResPictureTexture->Release();
		HiResPictureTexture = NULL;
	}
	if (HiResPictureMaterial != NULL)
	{
		HiResPictureMaterial->texture = NULL;
		HiResPictureMaterial = NULL;
	}
}
