// Native, non-matching implementations of the music mood controller that upstream has not decompiled yet.
#include <time.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <Black/FrontEnd.h>
#include <Black/GatheringBox.h>
#include <Black/MusicMood.h>
#include <Black/MusicMoodCallbacks.h>
#include <Black/MusicMoodController.h>
#include <Black/Serialise.h>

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
	for (MusicMood* mood = Moods; mood != NULL; mood = mood->Next)
	{
		if (mood->LastPlayed < oldestTime || oldest == NULL)
		{
			oldestTime = mood->LastPlayed;
			oldest = mood;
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
