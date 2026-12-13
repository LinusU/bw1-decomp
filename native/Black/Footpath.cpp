// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/Footpath.h>

#include <Black/FootpathLink.h>
#include <Black/Game.h>
#include <Black/MultiMapFixed.h>

// BW1W120 00cd035c
char GFootpath::LinkFilename[MAX_PATH];

// BW1W120 00538900
void GFootpath::DeleteAll()
{
	for (LHLinkedNode<MultiMapFixed*>* node = GGame::g_game->GameLists.multi_map_fixed.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		MultiMapFixed* fixed = node->payload;
		if (fixed->GetFootpathLink() != NULL)
		{
			fixed->GetFootpathLink()->ToBeDeleted(0);
			fixed->FootpathLink = NULL;
		}
	}
	LHListHead<GFootpath>& footpaths = GGame::g_game->GameLists.footpaths;
	for (GFootpath* footpath = footpaths.head; footpath != NULL;)
	{
		GFootpath* following = footpath->next.Get();
		footpath->ToBeDeleted(0);
		footpath = following;
	}
	footpaths.head = NULL;
	footpaths.count = 0;
}
