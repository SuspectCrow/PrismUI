#include "Core/PrismUISettings.h"

#include "Application/SlateApplicationBase.h"
#include "Core/PrismThemeRegistry.h"

UPrismUISettings::UPrismUISettings()
{
}

#if WITH_EDITOR
void UPrismUISettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	// A new default theme shows up in open designers without a restart.
	FPrismThemeRegistry::BroadcastThemeChanged();
	// Text shadow textures are checked when they are painted; a cached widget is painted again only when told.
	if (PropertyChangedEvent.GetMemberPropertyName() == GET_MEMBER_NAME_CHECKED(UPrismUISettings, TextShadowResolution)
		&& FSlateApplicationBase::IsInitialized())
	{
		FSlateApplicationBase::Get().InvalidateAllWidgets(/*bClearResourcesImmediately*/ false);
	}
}
#endif
