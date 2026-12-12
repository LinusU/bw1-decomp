// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/LHNetBase.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h>                   /* For NEW */
#include <Lionhead/LHMultiplayer/ver4.0/LHLobby.h>         /* For class LHLobby */
#include <Lionhead/LHMultiplayer/ver4.0/LHNetEvent.h>      /* For LHNetEvent::UserFileDirectory */
#include <Lionhead/LHMultiplayer/ver4.0/LHTransport.h>     /* For class LHTransport */
#include <Lionhead/LHMultiplayer/ver4.0/LHTransportInfo.h> /* For class LHTransportInfo */

#include <windows.h>

#define LH_NET_BASE_USER_FILE_DIRECTORY ".\\Scripts\\CreatureMind\\"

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
