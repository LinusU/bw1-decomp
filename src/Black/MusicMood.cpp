#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include "GameTimeConstants.h"
#include "MusicMoodController.h"
#include "MusicMood.h"
#include "Serialise.h"
#include <time.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include "FrontEnd.h"
#include "GatheringBox.h"
#include "MusicMoodCallbacks.h"

bool redbook_status(unsigned int device_id)
{
	if (device_id != 0)
	{
		MCI_STATUS_PARMS status;
		status.dwItem = MCI_STATUS_MODE;
		mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
		switch (status.dwReturn)
		{
		case MCI_MODE_STOP:
			return false;
		case MCI_MODE_PLAY:
			return true;
		}
	}
	return false;
}

unsigned int redbook_gettrack(unsigned int device_id)
{
	MCI_STATUS_PARMS status;
	status.dwItem = MCI_STATUS_CURRENT_TRACK;
	mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
	return status.dwReturn;
}

bool redbook_play(unsigned int device_id, int track)
{
	if (device_id != 0)
	{
		MCI_STATUS_PARMS status;
		status.dwItem = MCI_STATUS_POSITION;
		status.dwTrack = track;
		mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD)&status);
		MCI_PLAY_PARMS play;
		play.dwFrom = status.dwReturn;
		play.dwTo = MUSIC_MOOD_CD_PLAY_TO_POSITION;
		mciSendCommand(device_id, MCI_PLAY, MCI_FROM, (DWORD)&play);
		return true;
	}
	return false;
}

bool redbook_stop(unsigned int device_id)
{
	if (device_id != 0)
		mciSendCommand(device_id, MCI_STOP, 0, 0);
	return true;
}

unsigned int redbook_numtracks(unsigned int device_id)
{
	MCI_STATUS_PARMS status;
	status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
	mciSendCommand(device_id, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
	return status.dwReturn;
}

void MusicMood::SetNumTracks(int num_tracks)
{
	if (num_tracks != NumTracks)
	{
		MusicEmotion* emotions = NULL;
		if (num_tracks != 0)
		{
#ifdef VERSION_BW1W100
			emotions = NEW(150) MusicEmotion[num_tracks];
#else
			emotions = NEW(154) MusicEmotion[num_tracks];
#endif
			if (emotions != NULL)
			{
				if (Emotions != NULL)
					memcpy(emotions, Emotions, min(num_tracks, NumTracks) * sizeof(MusicEmotion));
			}
		}
		delete[] Emotions;
		Emotions = emotions;
		NumTracks = num_tracks;
	}
}

MusicMood::~MusicMood()
{
	delete[] Emotions;
}

MusicMood::MusicMood()
{
	Emotions = NULL;
	NumTracks = 0;
	MusicID = 0;
	LastPlayed = 0;
}

void MusicMoodController::Init()
{
	ReadDatabase(NULL, false);
	CleanMem();
}

void MusicMoodController::Close()
{
	CleanMem();
}

#define MUSIC_MOOD_MAX_MOODS            0x100
#define MUSIC_MOOD_LRU_START            0x7fffffff
#define MUSIC_MOOD_RESET_TIME           -0.1f
#define MUSIC_MOOD_IDLE_UPDATE_TIME     3600.0f
#define MUSIC_MOOD_ACTIVE_UPDATE_TIME   5.0f
#define MUSIC_MOOD_NO_MUSIC_UPDATE_TIME 15.0f
#define MUSIC_MOOD_SINGLE_TRACK         1

static MusicEmotion  NullEmotion;
static MusicMood*    Moods;
static float         UpdateTimer;
static MusicMood*    CurrentMood;
static unsigned int  CurrentTrack;
static unsigned long CurrentMusicID;

// BW1W120 00633ec0 BW1M119 011143c0
void MusicMoodController::UpdateCallback()
{
	if (CurrentMood != NULL && MusicMoodCallbacks::UpdateEmotion != NULL && GetCurrentMusicEmotion() != NULL)
	{
		MusicMoodCallbacks::UpdateEmotion(*GetCurrentMusicEmotion());
	}
}

// BW1W120 00634370 BW1M119 01113bf0
MusicEmotion* MusicMoodController::GetCurrentMusicEmotion()
{
	if (CurrentMood == NULL)
	{
		return NULL;
	}
	if (CurrentTrack >= 1 && CurrentTrack <= (unsigned int)CurrentMood->NumTracks)
	{
		return &CurrentMood->Emotions[CurrentTrack - 1];
	}
	return &NullEmotion;
}

// BW1W120 00633e40 BW1M119 011144d0
void MusicMoodController::SendPacket()
{
	MusicMoodPacket packet;
	packet.MusicID = CurrentMusicID;
	packet.Track = CurrentTrack;
	packet.NumTracks = CurrentMood != NULL ? CurrentMood->NumTracks : 0;
	packet.Emotion = GetCurrentMusicEmotion() != NULL ? *GetCurrentMusicEmotion() : NullEmotion;
	if (MusicMoodCallbacks::SendPacket != NULL)
	{
		MusicMoodCallbacks::SendPacket(packet);
	}
}

// BW1W120 00633e00 BW1M119 011145c0
void MusicMoodController::SetNullMood()
{
	if (CurrentMood != NULL)
	{
		UpdateCallback();
		CurrentMood = NULL;
		CurrentTrack = 0;
		CurrentMusicID = 0;
		SendPacket();
	}
}

// BW1W120 00634300 BW1M119 01113c90
void MusicMoodController::CleanMem()
{
	MusicMood* mood = Moods;
	while (mood != NULL)
	{
		MusicMood* next = mood->Next;
		delete mood;
		mood = next;
	}
	Moods = NULL;
	CurrentMood = NULL;
	CurrentMusicID = 0;
	CurrentTrack = 0;
	UpdateTimer = 0.0f;
}

// BW1W120 00634050 BW1M119 01114170
MusicMood* MusicMoodController::GetNewMood()
{
	MusicMood*    oldest = NULL;
	int           count = 0;
	unsigned long oldestTime = MUSIC_MOOD_LRU_START;
	for (MusicMood* candidate = Moods; candidate != NULL; candidate = candidate->Next)
	{
		if (candidate->LastPlayed < oldestTime || oldest == NULL)
		{
			oldestTime = candidate->LastPlayed;
			oldest = candidate;
		}
		count++;
	}
	if (count >= MUSIC_MOOD_MAX_MOODS && oldest != NULL)
	{
		oldest->SetNumTracks(0);
		return oldest;
	}
	MusicMood* mood = NEW(304) MusicMood;
	mood->Next = Moods;
	Moods = mood;
	return mood;
}

// BW1W120 00633ef0 BW1M119 01090dc0
void MusicMoodController::UpdateOnGameTurn(float delta_time, bool reset)
{
	UpdateTimer = (reset ? MUSIC_MOOD_RESET_TIME : UpdateTimer) - delta_time;
	if (UpdateTimer >= 0.0f)
	{
		return;
	}
	UpdateTimer = MUSIC_MOOD_IDLE_UPDATE_TIME;
	if (!FrontEnd::GatheringDialog->MusicMoodActive())
	{
		SetNullMood();
		return;
	}
	UpdateTimer = MUSIC_MOOD_ACTIVE_UPDATE_TIME;
	unsigned long music_id = FrontEnd::GatheringDialog->GetMusicID();
	if (music_id == 0)
	{
		UpdateTimer = MUSIC_MOOD_NO_MUSIC_UPDATE_TIME;
		SetNullMood();
		return;
	}
	if (music_id == CurrentMusicID && CurrentTrack == MUSIC_MOOD_SINGLE_TRACK && CurrentMood != NULL &&
	    CurrentMood->NumTracks == MUSIC_MOOD_SINGLE_TRACK)
	{
		return;
	}
	UpdateCallback();
	CurrentMusicID = music_id;
	CurrentTrack = MUSIC_MOOD_SINGLE_TRACK;
	CurrentMood = Moods;
	while (CurrentMood != NULL && CurrentMood->MusicID != music_id)
	{
		CurrentMood = CurrentMood->Next;
	}
	if (CurrentMood == NULL)
	{
		CurrentMood = GetNewMood();
		CurrentMood->MusicID = CurrentMusicID;
	}
	CurrentMood->SetNumTracks(MUSIC_MOOD_SINGLE_TRACK);
	CurrentMood->LastPlayed = time(NULL);
	SendPacket();
}

// BW1W120 006340e0 BW1M119 01113ef0
void MusicMoodController::ReadDatabase(Archive* archive, bool local_player)
{
	UpdateCallback();
	if (archive != NULL)
	{
		if (local_player)
		{
			CleanMem();
		}
		unsigned long music_id;
		*archive >> music_id;
		while (music_id != 0)
		{
			int track;
			if (local_player)
			{
				MusicMood* mood = GetNewMood();
				mood->MusicID = music_id;
				*archive >> mood->LastPlayed;
				int num_tracks;
				*archive >> num_tracks;
				mood->SetNumTracks(num_tracks);
				*archive >> track;
				while (track != 0)
				{
					track--;
					*archive >> mood->Emotions[track].Mood;
					*archive >> mood->Emotions[track].Fear;
					*archive >> track;
				}
			}
			else
			{
				unsigned long last_played;
				int           num_tracks;
				float         mood;
				float         fear;
				*archive >> last_played;
				*archive >> num_tracks;
				*archive >> track;
				while (track != 0)
				{
					track--;
					*archive >> mood;
					*archive >> fear;
					*archive >> track;
				}
			}
			*archive >> music_id;
		}
	}
	SendPacket();
}

// BW1W120 00634230 BW1M119 01113d80
void MusicMoodController::WriteDatabase(Archive* archive)
{
	UpdateCallback();
	if (archive == NULL)
	{
		return;
	}
	for (MusicMood* mood = Moods; mood != NULL; mood = mood->Next)
	{
		*archive << mood->MusicID;
		*archive << mood->LastPlayed;
		*archive << mood->NumTracks;
		for (int i = 0; i < mood->NumTracks; i++)
		{
			if (mood->Emotions[i].Mood != 0.0f || mood->Emotions[i].Fear != 0.0f)
			{
				*archive << (i + 1);
				*archive << mood->Emotions[i].Mood;
				*archive << mood->Emotions[i].Fear;
			}
		}
		*archive << 0;
	}
	*archive << 0;
}
