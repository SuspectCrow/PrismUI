#include "Core/PrismStats.h"

DEFINE_STAT(STAT_PrismShapePaint);
DEFINE_STAT(STAT_PrismMeshBuild);
DEFINE_STAT(STAT_PrismLookResolve);
DEFINE_STAT(STAT_PrismThemeBroadcast);
DEFINE_STAT(STAT_PrismTextShadowMask);

DEFINE_STAT(STAT_PrismShapePaints);
DEFINE_STAT(STAT_PrismMeshBuilds);
DEFINE_STAT(STAT_PrismLookResolves);
DEFINE_STAT(STAT_PrismThemeBroadcasts);
DEFINE_STAT(STAT_PrismThemeWidgetsTold);
DEFINE_STAT(STAT_PrismTextShadowMasks);

#if !UE_BUILD_SHIPPING
uint32 PrismStats::MeshesBuilt = 0;
#endif
