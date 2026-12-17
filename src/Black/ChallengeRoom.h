#ifndef BW1_DECOMP_CHALLENGE_ROOM_INCLUDED_H
#define BW1_DECOMP_CHALLENGE_ROOM_INCLUDED_H

#include <assert.h>    /* For static_assert */
#include <stdint.h>    /* For uint8_t */
#include <re_common.h> /* For bool32_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>   /* For class LHLinkedList */

#include "chlasm/ScriptChallengeEnums.h" /* For enum ScriptChallengeEnums */
#include "PictureRoom.h"                 /* For struct PictureRoomBase */
#include "ScriptDLL.h"                   /* For enum VMType */

// Forward Declares

class GameOSFile;

struct SnapShotData
{
	ScriptChallengeEnums Challenge;
	char*                ScriptName;
	uint32_t             HelpText;
	float                Alignment;
	float                Success;
	LHPoint              Position;
	LHPoint              Focus;
	uint32_t             Type; // SNAPSHOT's quest/challenge keyword
};

#define CHALLENGE_ROOM_PICTURE_COUNT      21
#define CHALLENGE_ROOM_CONTROL_COUNT      106
#define CHALLENGE_ROOM_SCRIPT_NAME_LENGTH 0x40
#define CHALLENGE_ROOM_MAX_SCRIPT_VALUES  12
#define CHALLENGE_ROOM_SCROLL_TEXT_LENGTH 0x2000
#define CHALLENGE_ROOM_PICTURE_ALPHA_REF  0xfa
#define CHALLENGE_ROOM_START_SAMPLE_FIRST 0x2e
#define CHALLENGE_ROOM_START_SAMPLE_MASK  3

// Forward Declares

struct LH3DMaterial;
struct LH3DTexture;
struct SubmeshName;

struct TempleChallenge
{
	uint16_t Id;
	char     ScriptName[CHALLENGE_ROOM_SCRIPT_NAME_LENGTH + 2];
	uint32_t HelpText;
	float    Success;
	float    Alignment;
	LHPoint  Position;
	LHPoint  Focus;
	uint32_t StartTurn;
	uint32_t CompletedTurn;
	uint32_t NumValues;
	uint32_t Values[CHALLENGE_ROOM_MAX_SCRIPT_VALUES];
	VMType   Types[CHALLENGE_ROOM_MAX_SCRIPT_VALUES];
	uint32_t Type;

	// Constructors

	// BW1W120 00781210 BW1M119 011be570
	TempleChallenge(GameOSFile& file);
	// BW1W120 00781230 BW1M119 011be4a0
	TempleChallenge(uint16_t id, char* script_name, unsigned long help_text, float alignment, float success,
	                const LHPoint& position, const LHPoint& focus, unsigned long num_values, void** values,
	                VMType* types);

	// Non-virtual methods

	// BW1W120 007812a0 BW1M119 011be1e0
	void SetupValues(char* script_name, unsigned long help_text, float alignment, float success,
	                 const LHPoint& position, const LHPoint& focus, unsigned long num_values, void** values,
	                 VMType* types);
	// BW1W120 00781460 BW1M119 011be010
	void StartScript(int set_camera);
	// BW1W120 007817a0 BW1M119 011bd0c0
	void LoadChallenge(GameOSFile& param_1);
	// BW1W120 007814e0 BW1M119 011bd880
	void SaveChallenge(GameOSFile& file);
	// BW1W120 007813b0 BW1M119 011be190
	LHPoint GetPosition() const;
	// BW1W120 007813d0 BW1M119 inlined
	LHPoint GetFocus() const;
	// BW1W120 007813f0 BW1M119 011be100
	float GetSuccess() const;
	// BW1W120 00781440 BW1M119 inlined
	bool32_t IsCompleted() const;
};

class ChallengeRoom : public PictureRoomBase
{
public:
	// BW1W120 00dd0bd8 BW1M119 01a7dbe8
	static LHLinkedList<TempleChallenge*> Challenges;
	// BW1W120 00dd0bec
	static bool32_t StartPending;
	// BW1W120 00dd0bf0
	static TempleChallenge* PendingChallenge;
	// BW1W120 00dd0bf4
	static LH3DTexture* ScrollTexture;
	// BW1W120 00dd0bf8
	static LH3DMaterial* ScrollMaterial;
	// BW1W120 00dd0bfc
	static int ScrollOffset;
	// BW1W120 00dd0c00
	static bool32_t ButtonHighlighted;
	// BW1W120 00dd0c04
	static SubmeshName* ScrollSubMesh;
	// BW1W120 00dd0c08
	static bool32_t ScrollSubMeshShown;
	// BW1W120 00dccbd4
	static int ScrollLineCount;
	// BW1W120 00dccbd8
	static wchar_t ScrollText[CHALLENGE_ROOM_SCROLL_TEXT_LENGTH];
	// BW1W120 00c25168
	static bool32_t (*ControlSetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c25310
	static bool32_t (*ControlGetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c254b8
	static ControlDescriptionData Controls[CHALLENGE_ROOM_CONTROL_COUNT];

	// Static methods

	// BW1W120 00784720 BW1M119 011b54f0
	static void AddThingReferences(TempleChallenge* challenge);
	// BW1W120 00784750 BW1M119 011b5420
	static void ReleaseThingReferences(TempleChallenge* challenge);

	// BW1W120 00784de0 BW1M119 011b4630
	static void ChallengeClear();
	// BW1W120 00784f30 BW1M119 011b4150
	static unsigned long GetNumOfChallenges();
	// BW1W120 00784f40 BW1M119 011b3fd0
	static TempleChallenge* GetChallengeAtPosition(unsigned long position);
	// BW1W120 00784b30 BW1M119 011b4de0
	static bool32_t CreateChallengeFiles(char* path);
	// BW1W120 00784a30 BW1M119 011b4e70
	static bool32_t CopyChallengeFiles(char* source_path, char* destination_path);
	// BW1W120 00784070 BW1M119 011b5e60
	static void InitPictureTextures();
	// BW1W120 007840c0 BW1M119 011b5d90
	static void DestroyPictureTextures();
	// BW1W120 00784510 BW1M119 011b5740
	static void FindTextureFilenameLoResWithPath(char* path, unsigned long index);
	// BW1W120 00784450 BW1M119 011b5810
	static void FindTextureFilenameHiResWithPath(char* path, unsigned long index);
	// BW1W120 00784570 BW1M119 inlined
	static LH3DMaterial* FindPictureAndUV(unsigned long index, float& u0, float& v0, float& u1, float& v1);
	// BW1W120 00784640 BW1M119 011b5690
	static void MakeHiResPicture(unsigned long index);
	// BW1W120 00784690 BW1M119 011b55c0
	static void FindScreenShot(unsigned long index);
	// BW1W120 00784100 BW1M119 011b5c00
	static void MakeScrollText(int use_scroll_submesh);
	// BW1W120 007821f0 BW1M119 011bc4a0
	static void ChallengePicturesSet(CallbackData& data, unsigned long index);
	// BW1W120 00782260 BW1M119 011bc1a0
	static void ChallengePicturesGet(CallbackData& data, unsigned long index);
	// BW1W120 00782410 BW1M119 011bc0b0
	static void ChallengeButtonsSet(CallbackData& data, unsigned long index);
	// BW1W120 00782490 BW1M119 011bbfa0
	static void ChallengeButtonsGet(CallbackData& data, unsigned long index);
	// BW1W120 00782560 BW1M119 011bbed0
	static void ChallengeFramesSilverGet(CallbackData& data, unsigned long index);
	// BW1W120 007825d0 BW1M119 011bbe00
	static void ChallengeFramesGoldGet(CallbackData& data, unsigned long index);
	// BW1W120 00784390 BW1M119 011b58e0
	static void ChallengeScrollSet(CallbackData& data);
	// BW1W120 00784210 BW1M119 011b59a0
	static void ChallengeScrollGet(CallbackData& data);

	// Override methods

	// BW1W120 00784b60 BW1M119 011b4d20
	virtual bool32_t IsAvailable();
	// BW1W120 00781d20 BW1M119 011bcc70
	virtual void PreDraw();
	// BW1W120 00781d30 BW1M119 011bc720
	virtual void Draw();
	// BW1W120 00782170 BW1M119 011bc680
	virtual void Update();
	// BW1W120 007821d0 BW1M119 011bc580
	virtual void UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 00781bc0 BW1M119 011bcd60
	virtual void InitEngine();
	// BW1W120 00781b80 BW1M119 011bcec0
	virtual void CloseEngine();
	// BW1W120 00781cc0 BW1M119 011bccc0
	virtual void PreToolTipProcess();
	// BW1W120 00784f00 BW1M119 011b41a0
	virtual void OnEnterRoom();

	// Constructors

	// BW1W120 00781a60 BW1M119 011bcf60
	ChallengeRoom();

	// Virtual methods

	// BW1W120 007821b0 BW1M119 011bc600
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);

	// Non-virtual methods

	// BW1W120 00784ea0 BW1M119 inlined
	void Clear();
	// BW1W120 00784990 BW1M119 011b5130
	unsigned long GetNumberOfChallenges();
	// BW1W120 007849a0 BW1M119 011b5080
	unsigned long GetNumberOfCompletedChallenges();
	// BW1W120 00784c10 BW1M119 011b4b90
	bool StartScript(unsigned long challenge_id);
	// BW1W120 00784d10 BW1M119 011b4810
	void ChallengeLoad(GameOSFile& file);
	// BW1W120 00784780 BW1M119 011b5180
	void UpdateChallenge(SnapShotData& data, unsigned long count, void** values, VMType* types, int take_picture);
	// BW1W120 00784c70 BW1M119 011b4a70
	void ChallengeSave(GameOSFile& file);
};

#endif /* BW1_DECOMP_CHALLENGE_ROOM_INCLUDED_H */
