// Native definitions of the directory helpers that upstream has not recovered yet.
#include <Black/PathCreator.h>

#include <stdio.h>
#include <string.h>
#include <windows.h>

#define PATH_CREATOR_FILE_PATTERN_FORMAT "%s\\*.*"
#define PATH_CREATOR_FILE_PATH_FORMAT    "%s\\%s"
#define PATH_CREATOR_CURRENT_DIRECTORY   "."
#define PATH_CREATOR_PARENT_DIRECTORY    ".."

bool32_t PathCreator::CreateDir(char* path)
{
	return CreateDirectoryA(path, NULL);
}

// BW1W120 0078ec00 BW1M119 01138020
bool32_t PathCreator::DeleteDir(char* path)
{
	char pattern[MAX_PATH];
	sprintf(pattern, PATH_CREATOR_FILE_PATTERN_FORMAT, path);
	WIN32_FIND_DATAA findData;
	HANDLE           find = FindFirstFileA(pattern, &findData);
	while (find != INVALID_HANDLE_VALUE)
	{
		if (strcmp(findData.cFileName, PATH_CREATOR_CURRENT_DIRECTORY) != 0 &&
		    strcmp(findData.cFileName, PATH_CREATOR_PARENT_DIRECTORY) != 0)
		{
			char file[MAX_PATH];
			sprintf(file, PATH_CREATOR_FILE_PATH_FORMAT, path, findData.cFileName);
			if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				DeleteDir(file);
			}
			else
			{
				DeleteFileA(file);
			}
		}
		if (!FindNextFileA(find, &findData))
		{
			FindClose(find);
			break;
		}
	}
	RemoveDirectoryA(path);
	return true;
}
