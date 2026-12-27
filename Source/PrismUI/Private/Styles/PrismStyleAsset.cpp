#include "Styles/PrismStyleAsset.h"

#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismBuiltInStyles.h"

#if WITH_EDITOR
void UPrismStyleAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	// Styles are resolved by the same path as themes, so the same notification refreshes every widget using them.
	FPrismThemeRegistry::BroadcastThemeChanged();
}

void UPrismStyleAsset::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	FPrismThemeRegistry::BroadcastThemeChanged();
}
#endif

UPrismButtonStyle::UPrismButtonStyle()
{
	// A new style asset starts as a working button, not as an invisible one.
	Look = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Primary);
}
