#include "Widgets/PrismSectionParts.h"

#include "Blueprint/WidgetTree.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismStateShape.h"

void UPrismSectionToggle::BuildDefaultWidgetTree()
{
	Background = WidgetTree->ConstructWidget<UPrismStateShape>(UPrismStateShape::StaticClass(), TEXT("Background"));
	WidgetTree->RootWidget = Background;
}

bool UPrismSectionToggle::UsesForegroundColor() const
{
	return !PrismNativeTree::IsNativeClass(*this);
}

void UPrismSectionToggle::SetLook(const FPrismInteractiveLook& InLook)
{
	if (Background)
	{
		Background->SetLook(InLook);
	}
}

void UPrismSectionToggle::ApplyStates(EPrismWidgetState States, bool bAnimate)
{
	if (Background)
	{
		Background->SetStateFlags(States, bAnimate);
	}
}
