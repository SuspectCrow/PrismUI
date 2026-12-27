#include "Styles/PrismToggleStyle.h"

#include "Styles/PrismBuiltInStyles.h"

UPrismToggleStyle::UPrismToggleStyle()
{
	// A new style asset starts as a working control, not as an invisible one.
	ResetToKind(Kind);
	Sounds.Click = TEXT("Sound.Toggle");
}

void UPrismToggleStyle::ResetToKind(EPrismIndicatorKind InKind)
{
	Kind = InKind;
	Look = PrismBuiltInStyles::GetIndicatorLook(Kind);
	Size = PrismBuiltInStyles::GetIndicatorSize(Kind);
}

#if WITH_EDITOR
void UPrismToggleStyle::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(UPrismToggleStyle, Kind))
	{
		ResetToKind(Kind);
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif
