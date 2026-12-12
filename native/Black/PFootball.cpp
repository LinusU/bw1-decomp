// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/FootballInfo.h>
#include <Black/FootballPositionInfo.h>

// BW1W120 00d46ae8
GPFootballInfo GPFootballInfo::Infos[FOOTBALL_INFO_LAST];
// BW1W120 00d46c10
GPFootballPositionInfo GPFootballPositionInfo::Infos[PFOOTBALL_POSITION_INFO_LAST];
