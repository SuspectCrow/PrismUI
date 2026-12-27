#pragma once

#include "CoreMinimal.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Stats/Stats.h"

/**
 * Prism UI's profiling markers: `stat PrismUI` in a running game, and CPU events in Unreal Insights. Both compile out
 * of Shipping. Times are per frame and include the scopes nested inside; counts are per frame.
 */
DECLARE_STATS_GROUP(TEXT("PrismUI"), STATGROUP_PrismUI, STATCAT_Advanced);

DECLARE_CYCLE_STAT_EXTERN(TEXT("Shape paint"), STAT_PrismShapePaint, STATGROUP_PrismUI, );
DECLARE_CYCLE_STAT_EXTERN(TEXT("Shape mesh build"), STAT_PrismMeshBuild, STATGROUP_PrismUI, );
DECLARE_CYCLE_STAT_EXTERN(TEXT("Look resolve"), STAT_PrismLookResolve, STATGROUP_PrismUI, );
DECLARE_CYCLE_STAT_EXTERN(TEXT("Theme broadcast"), STAT_PrismThemeBroadcast, STATGROUP_PrismUI, );
DECLARE_CYCLE_STAT_EXTERN(TEXT("Text shadow mask draw"), STAT_PrismTextShadowMask, STATGROUP_PrismUI, );

DECLARE_DWORD_COUNTER_STAT_EXTERN(TEXT("Shapes painted"), STAT_PrismShapePaints, STATGROUP_PrismUI, );
DECLARE_DWORD_COUNTER_STAT_EXTERN(TEXT("Shape meshes built"), STAT_PrismMeshBuilds, STATGROUP_PrismUI, );
DECLARE_DWORD_COUNTER_STAT_EXTERN(TEXT("Looks resolved"), STAT_PrismLookResolves, STATGROUP_PrismUI, );
DECLARE_DWORD_COUNTER_STAT_EXTERN(TEXT("Theme broadcasts"), STAT_PrismThemeBroadcasts, STATGROUP_PrismUI, );
DECLARE_DWORD_COUNTER_STAT_EXTERN(TEXT("Widgets told of a theme change"), STAT_PrismThemeWidgetsTold, STATGROUP_PrismUI, );
DECLARE_DWORD_COUNTER_STAT_EXTERN(TEXT("Text shadow masks drawn"), STAT_PrismTextShadowMasks, STATGROUP_PrismUI, );

#if !UE_BUILD_SHIPPING
namespace PrismStats
{
	/** Shape meshes built since the start, for the debug overlay (Prism.Debug): stats count only while they are shown. Game thread. */
	extern uint32 MeshesBuilt;
}
#endif

/**
 * Times the enclosing scope in `stat PrismUI` and in Unreal Insights. A cycle stat alone reaches Insights only with
 * named events on (`stat namedevents`), so the scope also writes its own CPU event, which the CPU channel records.
 */
#define PRISM_SCOPE_CYCLE(StatId, InsightsName) \
	SCOPE_CYCLE_COUNTER(StatId); \
	TRACE_CPUPROFILER_EVENT_SCOPE_STR(InsightsName)
