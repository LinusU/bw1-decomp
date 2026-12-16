#include <stdio.h> /* For sprintf */
#include <stdlib.h> /* For abort */
#include <string.h> /* For memcpy */

#include <Lionhead/LHLib/ver5.0/LHReturn.h> /* For LH_ERROR */

#include "LHAudioLog.h"

#include <LHReleasedFile.h> /* For LHReleasedFile */

#include "LH_AudioBank.h"
#include "LH_BankSample.h"
#include "MPGAudioDecoder.h"

static int Unused1 = 0;
static int Unused2 = 0;
#if defined(BW1_NATIVE)
// Converts one 0x280 byte sample table record from its on-disk (x86) layout.
static void BankSampleFromDisk(LH_BankSample* sample, const LH_BankSampleDisk* disk)
{
	memset((void*)sample, 0, sizeof(*sample));
	memcpy(sample->FileName, disk->FileName, sizeof(sample->FileName));
	sample->SampleNumber = disk->SampleNumber;
	sample->WaveNumber = disk->WaveNumber;
	sample->Size = disk->Size;
	sample->Offset = disk->Offset;
	sample->field_0x114 = disk->field_0x114;
	sample->Group = disk->Group;
	sample->Data = NULL; // a stale pointer from the tool that wrote the bank
	sample->Loaded = false;
	memcpy(&sample->Format.wFormatTag, disk->Format + 0, 2);
	memcpy(&sample->Format.nChannels, disk->Format + 2, 2);
	memcpy(&sample->Format.nSamplesPerSec, disk->Format + 4, 4);
	memcpy(&sample->Format.nAvgBytesPerSec, disk->Format + 8, 4);
	memcpy(&sample->Format.nBlockAlign, disk->Format + 12, 2);
	memcpy(&sample->Format.wBitsPerSample, disk->Format + 14, 2);
	memcpy(&sample->Format.cbSize, disk->Format + 16, 2);
	sample->LoopStart = disk->LoopStart;
	sample->LoopEnd = disk->LoopEnd;
	memcpy(sample->Markers, disk->Markers, sizeof(sample->Markers));
	sample->Priority = disk->Priority;
	sample->OverrideFlags = disk->OverrideFlags;
	sample->LoopCount = disk->LoopCount;
	sample->Pan = disk->Pan;
	sample->XPos = disk->XPos;
	sample->YPos = disk->YPos;
	sample->ZPos = disk->ZPos;
	sample->Volume = disk->Volume;
	sample->Pitch = disk->Pitch;
	sample->PitchVariance = disk->PitchVariance;
	sample->MinDistance = disk->MinDistance;
	sample->MaxDistance = disk->MaxDistance;
	sample->DistanceScale = disk->DistanceScale;
	sample->PlayType = (LH_SAMPLE_PLAY_TYPE)disk->PlayType;
	sample->Enabled = disk->Enabled;
	sample->AtmosInterval = disk->AtmosInterval;
}
#endif

LH_AudioBank::LH_AudioBank()
{
	UsingHeap = false;
	NumberOfSamples = 0;
	MusicBank = false;
	NumberOfAtmosSamples = 0;
	DataStart = NULL;
	Samples = NULL;
	File = new LHReleasedFile;
	AnimArrayWaveNumbers = NULL;
	AnimArray = NULL;
	Decoder = NULL;
	AtmosGroup = 0;
}

LH_AudioBank::~LH_AudioBank()
{
	if (UsingHeap && File->OpenFlag)
	{
		File->Close();
	}
	else if (DataStart != NULL && !UsingHeap)
	{
		free(DataStart);
	}
	if (Samples != NULL)
	{
		delete[] Samples;
	}
	delete File;
	if (AnimArray != NULL)
	{
		free(AnimArray);
	}
	if (AnimArrayWaveNumbers != NULL)
	{
		free(AnimArrayWaveNumbers);
	}
	AnimArray = NULL;
	MPGAudioDecoder* decoder = Decoder;
	if (decoder != NULL)
	{
		decoder->close();
		delete decoder;
	}
}

LH_AudioBank* LH_AudioSystem::LHBankRegister(char* filename, unsigned char mode)
{
	if (!WaveInstalled || !SystemInstalled)
	{
		LH_LOG_ERROR_CODE(63, LH_AUDIO_ERROR_BANK_REGISTER_NOT_INSTALLED);
		return NULL;
	}
	if (filename == NULL)
	{
		return NULL;
	}

	LH_AudioBank* bank = new LH_AudioBank;
	if (bank == NULL)
	{
		LH_LOG_ERROR_CODE1(77, LH_AUDIO_ERROR_BANK_REGISTER_BANK_ALLOCATION, filename);
		return NULL;
	}

	bank->File->SetName(filename);
	if (bank->File->Open(LH_FILE_READ_ONLY))
	{
		LH_LOG_ERROR_CODE1(85, LH_AUDIO_ERROR_BANK_REGISTER_OPEN_BANK, filename);
		delete bank;
		return NULL;
	}

	if (bank->File->OpenSegment(LHFileSegmentBankInfo))
	{
		LH_LOG_ERROR_CODE1(92, LH_AUDIO_ERROR_BANK_REGISTER_OPEN_SEGMENT, filename);
		delete bank;
		return NULL;
	}
	bank->File->ReadLong();
	bank->File->ReadLong();
	bank->MusicBank = bank->File->ReadLong();

	if (bank->File->OpenSegment(LHFileSegmentWaveData))
	{
		LH_LOG_ERROR_CODE1(117, LH_AUDIO_ERROR_BANK_REGISTER_OPEN_SEGMENT, filename);
		delete bank;
		return NULL;
	}
	if (mode == LH_BANK_MODE_PRELOAD)
	{
		uint32_t size = bank->File->GetSegmentSize();
		void*    data = malloc(size);
		if (data == NULL)
		{
			LH_LOG_ERROR_CODE1(129, LH_AUDIO_ERROR_BANK_REGISTER_PRELOAD_ALLOCATION, filename);
			bank->File->CloseSegment();
			bank->File->Close();
			delete bank;
			return NULL;
		}
		if (bank->File->GetSegmentData(data, size, -1))
		{
			LH_LOG_ERROR_CODE1(138, LH_AUDIO_ERROR_BANK_REGISTER_GET_SEGMENT_DATA, filename);
			bank->File->CloseSegment();
			bank->File->Close();
			delete bank;
			return NULL;
		}
		bank->UsingHeap = false;
		bank->DataStart = data;
		bank->AtmosVolume = 0;
		sprintf(bank->FileName, filename);
	}
	else if (HeapInstalled)
	{
		bank->UsingHeap = true;
		bank->AtmosVolume = 0;
		sprintf(bank->FileName, filename);
	}
	else
	{
		LH_LOG_ERROR_CODE(161, LH_AUDIO_ERROR_BANK_REGISTER_HEAP_NOT_INSTALLED);
		bank->File->CloseSegment();
		bank->File->Close();
		delete bank;
		return NULL;
	}
	bank->File->CloseSegment();

	if (bank->File->OpenSegment(LHFileSegmentBankSampleTable))
	{
		LH_LOG_ERROR_CODE1(174, LH_AUDIO_ERROR_BANK_REGISTER_OPEN_SEGMENT, filename);
		bank->File->Close();
		delete bank;
		return NULL;
	}
#if defined(BW1_NATIVE)
	unsigned long counts = (uint32_t)bank->File->ReadLong(); // the two 16-bit counts are packed in 32 bits
#else
	unsigned long counts = bank->File->ReadLong();
#endif
	unsigned long atmosSamples = LH_AUDIO_HIGH_WORD(counts);
	unsigned long samples = LH_AUDIO_LOW_WORD(counts);
	bank->Samples = new LH_BankSample[samples];
	if (bank->Samples == NULL)
	{
		LH_LOG_ERROR_CODE1(188, LH_AUDIO_ERROR_BANK_REGISTER_SAMPLE_TABLE_ALLOCATION, filename);
		bank->File->CloseSegment();
		bank->File->Close();
		delete bank;
		return NULL;
	}
#if defined(BW1_NATIVE)
	// The table is stored as 0x280 byte records of 32-bit fields
	LH_BankSampleDisk* diskSamples = (LH_BankSampleDisk*)malloc(samples * sizeof(LH_BankSampleDisk) + 1);
	bool               sampleTableFailed =
		diskSamples == NULL || bank->File->GetSegmentData(diskSamples, samples * sizeof(LH_BankSampleDisk), -1);
	if (!sampleTableFailed)
	{
		for (unsigned long i = 0; i < samples; i++)
		{
			BankSampleFromDisk(&bank->Samples[i], &diskSamples[i]);
		}
	}
	free(diskSamples);
	if (sampleTableFailed)
#else
	if (bank->File->GetSegmentData(bank->Samples, samples * sizeof(LH_BankSample), -1))
#endif
	{
		LH_LOG_ERROR_CODE1(197, LH_AUDIO_ERROR_BANK_REGISTER_GET_SEGMENT_DATA, filename);
		bank->File->CloseSegment();
		bank->File->Close();
		delete bank;
		return NULL;
	}
	bank->NumberOfSamples = samples;
	bank->NumberOfAtmosSamples = atmosSamples;
	if (atmosSamples > 0)
	{
		LHAtmosAddBank(bank);
	}
	bank->File->CloseSegment();

	if (bank->File->OpenSegment(LHFileSegmentAnimArray))
	{
		bank->File->CloseSegment();
		if (mode == LH_BANK_MODE_PRELOAD)
		{
			bank->File->Close();
			bank->File = NULL;
		}
		if (bank->MusicBank)
		{
			unsigned long group = LH_AUDIO_LOW_WORD(bank->Samples->Group);
			if (MusicTotalGroups < group)
			{
				MusicTotalGroups = group;
			}
		}
		return bank;
	}
	bank->AnimArrayTableHeight = bank->File->ReadLong();
	bank->AnimArrayTableWidth = bank->File->ReadLong();
#if defined(BW1_NATIVE)
	// The table is stored as 32-bit entries; they are widened to the native long
	unsigned long tableCount = bank->AnimArrayTableHeight * bank->AnimArrayTableWidth;
	unsigned long tableSize = tableCount * sizeof(int32_t);
	int32_t*      diskTable = (int32_t*)malloc(tableSize + 1);
	bank->AnimArray = (long*)malloc(tableCount * sizeof(long) + 1);
	bool tableFailed = diskTable == NULL || bank->AnimArray == NULL || bank->File->GetSegmentData(diskTable, tableSize, -1);
	if (!tableFailed)
	{
		for (unsigned long i = 0; i < tableCount; i++)
		{
			bank->AnimArray[i] = diskTable[i];
		}
	}
	free(diskTable);
	if (tableFailed)
#else
	unsigned long tableSize = bank->AnimArrayTableHeight * bank->AnimArrayTableWidth * sizeof(long);
	bank->AnimArray = (long*)malloc(tableSize);
	if (bank->File->GetSegmentData(bank->AnimArray, tableSize, -1))
#endif
	{
		LH_LOG_ERROR_CODE1(238, LH_AUDIO_ERROR_BANK_REGISTER_GET_SEGMENT_DATA, filename);
		free(bank->AnimArray);
		bank->AnimArray = NULL;
		LH_LOG_ERROR_CODE(241, LH_AUDIO_ERROR_BANK_RELEASE_INVALID_BANK);
		return NULL;
	}
	bank->File->CloseSegment();

	if (bank->File->OpenSegment(LHFileSegmentAnimArrayWaveNumbers))
	{
		LH_LOG_ERROR_CODE1(248, LH_AUDIO_ERROR_BANK_REGISTER_OPEN_SEGMENT, filename);
		free(bank->AnimArray);
		bank->AnimArray = NULL;
		LH_LOG_ERROR_CODE(251, LH_AUDIO_ERROR_BANK_RELEASE_INVALID_BANK);
		return NULL;
	}
	uint32_t waveNumbersSize = bank->File->GetSegmentSize();
#if defined(BW1_NATIVE)
	// Stored as 32-bit entries, widened like the table
	unsigned long waveNumbersCount = waveNumbersSize / sizeof(int32_t);
	int32_t*      diskWaveNumbers = (int32_t*)malloc(waveNumbersSize + 1);
	bank->AnimArrayWaveNumbers = (long*)malloc(waveNumbersCount * sizeof(long) + 1);
	bool waveNumbersFailed = diskWaveNumbers == NULL || bank->AnimArrayWaveNumbers == NULL ||
	                         bank->File->GetSegmentData(diskWaveNumbers, waveNumbersCount * sizeof(int32_t), -1);
	if (!waveNumbersFailed)
	{
		for (unsigned long i = 0; i < waveNumbersCount; i++)
		{
			bank->AnimArrayWaveNumbers[i] = diskWaveNumbers[i];
		}
	}
	free(diskWaveNumbers);
	if (waveNumbersFailed)
#else
	bank->AnimArrayWaveNumbers = (long*)malloc(waveNumbersSize);
	if (bank->File->GetSegmentData(bank->AnimArrayWaveNumbers, waveNumbersSize, -1))
#endif
	{
		LH_LOG_ERROR_CODE1(260, LH_AUDIO_ERROR_BANK_REGISTER_GET_SEGMENT_DATA, filename);
		free(bank->AnimArrayWaveNumbers);
		bank->AnimArrayWaveNumbers = NULL;
		free(bank->AnimArray);
		bank->AnimArray = NULL;
		return NULL;
	}
	for (unsigned long row = 0; row < bank->AnimArrayTableHeight; row++)
	{
#if defined(BW1_NATIVE)
		if (bank->AnimArray[(row + 1) * bank->AnimArrayTableWidth - 1] < 0 ||
		    (unsigned long)bank->AnimArray[(row + 1) * bank->AnimArrayTableWidth - 1] >= waveNumbersCount)
		{
			fprintf(stderr, "LHBankRegister: %s: wave number index out of range\n", filename);
			abort();
		}
#endif
		bank->AnimArray[(row + 1) * bank->AnimArrayTableWidth - 1] =
			(long)&bank->AnimArrayWaveNumbers[bank->AnimArray[(row + 1) * bank->AnimArrayTableWidth - 1]];
	}
	if (mode == LH_BANK_MODE_PRELOAD)
	{
		bank->File->Close();
		bank->File = NULL;
	}
	return bank;
}

void LH_AudioSystem::LHBankRelease(LH_AudioBank* bank)
{
	if (bank == NULL || !SystemInstalled)
	{
		LH_LOG_ERROR_CODE(296, LH_AUDIO_ERROR_BANK_RELEASE_INVALID_BANK);
		return;
	}

	if (MusicInstalled)
	{
		EnterCriticalSection(&LHMusicCriticalSection);
		for (unsigned long i = 0; i < LH_MUSIC_INFO_COUNT; i++)
		{
			if (MusicInfos[i].Bank == bank)
			{
				MusicInfos[i].Bank = NULL;
				MusicInfos[i].Status = LH_MUSIC_STATUS_STOPPED;
				MusicInfos[i].Volume = 0;
				MusicInfos[i].CurrentVolume = 0;
				if (LH_MusicInfo::master == i)
				{
					LH_MusicInfo::master = LH_MUSIC_NO_INFO;
				}
				QSWaveMixSetVolume(QMixer, MusicInfos[i].Channel, QMIX_IMMEDIATE, 0);
				if (!QSWaveMixIsChannelDone(QMixer, MusicInfos[i].Channel))
				{
					QSWaveMixFlushChannel(QMixer, MusicInfos[i].Channel, 0);
				}
				break;
			}
		}
		LeaveCriticalSection(&LHMusicCriticalSection);
	}
	if (bank->NumberOfAtmosSamples > 0)
	{
		LHAtmosReleaseBank(bank);
	}
	for (LH_SampleInfo* info = FirstSampleInfo; info <= LastSampleInfo; info++)
	{
		if (info->Bank == bank)
		{
			if (info->Playing == true)
			{
				QSWaveMixFlushChannel(QMixer, info->Channel, 0);
			}
			info->Bank = NULL;
			info->AttachedObject = NULL;
			info->SampleNumber = 0;
			info->PlayType = LH_SAMPLE_PLAY_TYPE_RESTART;
			info->Frequency = LH_AUDIO_HW_RATE_22K;
			info->Priority = 0;
			info->Wave = NULL;
		}
	}
	if (bank->UsingHeap)
	{
		LHHeapFreeAllWavsFromBank(bank);
	}
	delete bank;
}

bool32_t LH_AudioSystem::LHBankIsUsingHeap(LH_AudioBank* bank)
{
	if (bank != NULL && SystemInstalled)
	{
		return bank->UsingHeap;
	}
	return false;
}

char* LH_AudioSystem::LHBankGetFileName(LH_AudioBank* bank)
{
	if (bank != NULL && SystemInstalled)
	{
		return bank->FileName;
	}
	return NULL;
}

unsigned long LH_AudioSystem::LHBankGetNumberOfSamples(LH_AudioBank* bank)
{
	if (bank != NULL && SystemInstalled)
	{
		return bank->NumberOfSamples;
	}
	return 0;
}

LH_BankSample* LH_AudioBank::LHGetFirstBankSample()
{
	return Samples;
}

unsigned long LH_AudioBank::LHGetBankDataStart()
{
	return (unsigned long)DataStart;
}

LHReleasedFile* LH_AudioBank::LHGetBankFileHandle()
{
	return File;
}

bool32_t LH_AudioBank::LHIsMusicBank()
{
	return MusicBank;
}

float LH_AudioBank::LHBankGetMusicMaxDistance()
{
	if (Samples != NULL && MusicBank)
	{
		return Samples->MaxDistance;
	}
	return LH_BANK_MUSIC_DISTANCE_NONE;
}

float LH_AudioBank::LHBankGetMusicMinDistance()
{
	if (Samples != NULL && MusicBank)
	{
		return Samples->MinDistance;
	}
	return LH_BANK_MUSIC_DISTANCE_NONE;
}

long LH_AudioBank::LHBankGetMusicGroupId()
{
	if (Samples != NULL && MusicBank)
	{
		return LH_AUDIO_LOW_WORD(Samples->Group);
	}
	return LH_BANK_MUSIC_GROUP_NONE;
}
