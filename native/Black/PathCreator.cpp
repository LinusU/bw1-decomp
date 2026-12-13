// Native definition of the directory creation helper that upstream has not recovered yet.
#include <Black/PathCreator.h>

#include <windows.h>

bool32_t PathCreator::CreateDir(char* path)
{
	return CreateDirectoryA(path, NULL);
}
