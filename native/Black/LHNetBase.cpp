// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/LHNetBase.h>

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <Black/FrontEnd.h> /* For WCHAR2CHAR */
#include <Black/Game.h>
#include <Black/PlayerProfile.h>
#include <Black/PlayerSymbol.h>
#include <GameSpy/src/GameSpy/Peer/peer.h>            /* For peerShutdown */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h> /* For LHNetGetCurrentProfileString */
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>   /* For class LHPlayer */
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>  /* For class LHSession */

#include <Lionhead/LHLib/ver5.0/LHWin.h>                   /* For NEW */
#include <Lionhead/LHMultiplayer/ver4.0/LHLobby.h>         /* For class LHLobby */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetEvent.h>      /* For LHNetEvent::UserFileDirectory */
#include <Lionhead/LHMultiplayer/ver4.0/LHTransport.h>     /* For class LHTransport */
#include <Lionhead/LHMultiplayer/ver4.0/LHTransportInfo.h> /* For class LHTransportInfo */

#include <windows.h>

#define LH_NET_BASE_USER_FILE_DIRECTORY ".\\Scripts\\CreatureMind\\"

#define LH_NET_BASE_LOGIN_TEXT_LENGTH   0x100
#define LH_NET_BASE_PROFILE_FILE_LENGTH 0x30
#define LH_NET_BASE_RANDOM_NAME_RANGE   10000
#define LH_NET_BASE_RANDOM_NAME_FORMAT  "_%04d"
#define LH_NET_BASE_HAS_SYMBOL_FLAG     2
#define LH_NET_BASE_TATTOO_PLAYER_ARG   1

// BW1W120 00d204a8
LHNetBase LHNetBase::Instance;

// BW1W120 005ea7b0 BW1M119 0137e780
LHNetBase::LHNetBase()
{
	Lobby = NULL;
	InternetLobby = NULL;
	RemoteLobby = NULL;
	field_0xc = 0;
	Transport = NULL;
	Channel = NULL;
	Session = NULL;
	CurrentLobby = NULL;
	User = NULL;
	State = (LH_NET_STATE)0;
	field_0x34 = 0;
	field_0x38 = 0;
	Peer = NULL;
	memset(UserName, 0, sizeof(UserName));

	DWORD size = sizeof(UserName);
	GetUserNameA(UserName, &size);

	User = NEW(88) LHNetUser();
	Lobby = NEW(89) LHLobby();
	InternetLobby = NEW(90) LHLobby();
	RemoteLobby = NEW(91) LHLobby();

	Transport = LHTransport::Create(LH_TRANSPORT_TYPE_UDP);
	LHTransportInfo info(LH_TRANSPORT_DEFAULT_PORT);
	Transport->Open(NULL, NULL, &info);

	LHNetEvent::UserFileDirectory = LH_NET_BASE_USER_FILE_DIRECTORY;
}

// BW1W120 005ebac0
void StripOutUnprintable(char* text)
{
	char* out = text;
	for (; *text != 0; text++)
	{
		if (isprint(*text))
		{
			*out++ = *text;
		}
	}
	*out = 0;
}

// BW1W120 005ea980 BW1M119 0137e440
void LHNetBase::Shutdown()
{
	if (Session != NULL)
	{
		Session->MigrateHost();
		Session->Close();
		if (Session->Fake)
		{
			delete Session;
		}
	}
	Session = NULL;
	LHLobby::ShutdownInternalLobbyServer();
	if (CurrentLobby != NULL)
	{
		CurrentLobby->Close();
	}
	delete Lobby;
	delete RemoteLobby;
	delete InternetLobby;
	User->Logout();
	delete User;
	User = NEW(119) LHNetUser();
	Channel = NULL;
	CurrentLobby = NULL;
	Lobby = NEW(122) LHLobby();
	InternetLobby = NEW(123) LHLobby();
	RemoteLobby = NEW(124) LHLobby();
	GGame::g_game->network.Close();
	if (Peer != NULL)
	{
		peerShutdown(Peer);
	}
	Peer = NULL;
	LHLobby::GameRunning = false;
}

// BW1W120 005ebaa0 BW1M119 0137d1d0
void LHNetBase::ListenForChats()
{
	LHLobby::ShutdownInternalLobbyServer();
	if (CurrentLobby != NULL)
	{
		CurrentLobby->Close();
	}
}

// BW1W120 005eb970 BW1M119 0137d250
void LHNetBase::UpdateUserData()
{
	char          file[LH_NET_BASE_PROFILE_FILE_LENGTH];
	unsigned long size = sizeof(file);
	LHNetGetCurrentProfileString((char*)LH_NET_PROFILE_FILE_NAME, file, &size);
	strcpy(LHLobby::UserFile, file);
	if (LHLobby::UserData != NULL)
	{
		delete (uint8_t*)LHLobby::UserData;
	}
	PlayerSymbol::RebuildLocalTattoo(&PlayerProfile::Profile, NULL, GGame::g_game->MyPlayer()->GetPlayerNumber(),
	                                 LH_NET_BASE_TATTOO_PLAYER_ARG, NULL);
	uint8_t*       data = NEW(158) uint8_t[sizeof(PlayerProfile) + PLAYER_SYMBOL_COMPRESSED_SIZE];
	PlayerProfile* profile = (PlayerProfile*)data;
	*profile = PlayerProfile::Profile;
	profile->UserDataFlags = 0;
	if (PlayerSymbol::SymbolPixels[PlayerProfile::Profile.PlayerSymbol] != NULL)
	{
		profile->UserDataFlags = LH_NET_BASE_HAS_SYMBOL_FLAG;
	}
	if (profile->UserDataFlags & LH_NET_BASE_HAS_SYMBOL_FLAG)
	{
		memset(data + sizeof(PlayerProfile), 0xff, PLAYER_SYMBOL_COMPRESSED_SIZE);
		PlayerSymbol::CompressSymbol(data + sizeof(PlayerProfile), PlayerProfile::Profile.PlayerSymbol);
	}
	LHLobby::UserData = data;
	LHLobby::UserDataLen = sizeof(PlayerProfile);
	if (profile->UserDataFlags & LH_NET_BASE_HAS_SYMBOL_FLAG)
	{
		LHLobby::UserDataLen += PLAYER_SYMBOL_COMPRESSED_SIZE;
	}
}

// BW1W120 005ebaf0 BW1M119 0137cd50
void LHNetBase::StartAGame(LH_PACKET_SOURCE source)
{
	char password[LH_NET_BASE_LOGIN_TEXT_LENGTH];
	char name[LH_NET_BASE_LOGIN_TEXT_LENGTH];
	strcpy(password, WCHAR2CHAR((char16_t*)PlayerProfile::Profile.LoginPassword));
	strcpy(name, WCHAR2CHAR((char16_t*)PlayerProfile::Profile.LoginName));
	StripOutUnprintable(name);
	if (strlen(name) == 0)
	{
		strcpy(name, WCHAR2CHAR((char16_t*)PlayerProfile::Profile.CurrentProfile));
		StripOutUnprintable(name);
		if (strlen(name) == 0)
		{
			sprintf(name, LH_NET_BASE_RANDOM_NAME_FORMAT, GetTickCount() % LH_NET_BASE_RANDOM_NAME_RANGE);
		}
	}
	User->Login(name, password);

	char          file[LH_NET_BASE_PROFILE_FILE_LENGTH];
	unsigned long size = sizeof(file);
	LHNetGetCurrentProfileString((char*)LH_NET_PROFILE_FILE_NAME, file, &size);
	UpdateUserData();
	State = LH_NET_STATE_GAME;
	ListenForChats();
	Session = NEW(545) LHSession;
	Session->FakeOpen(User);
	LHPlayer* player = Session->Players.GetStart() != NULL ? Session->Players.GetStart()->payload : NULL;
	Session->SetUserData(player->UserId, LHLobby::UserFile, LHLobby::UserDataLen, LHLobby::UserData);
}
