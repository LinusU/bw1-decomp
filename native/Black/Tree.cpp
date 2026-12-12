// Native, non-matching implementations of the Tree functions that upstream has not decompiled yet.
#include <Black/Tree.h>

#include <Black/TreeInfo.h>

// BW1W120 0055d8a0 BW1M119 01161720
MESH_LIST Tree::GetMesh() const
{
	return GetInfo()->Mesh;
}
