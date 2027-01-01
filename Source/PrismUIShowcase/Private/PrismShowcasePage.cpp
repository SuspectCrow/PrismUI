#include "PrismShowcasePage.h"

#include "Blueprint/WidgetTree.h"
#include "PrismUIShowcaseModule.h"
#include "Widgets/PrismButtonBase.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismShowcasePage)

void UPrismShowcasePage::NativeConstruct()
{
	Super::NativeConstruct();
	const auto ForEach = [this](const TArray<FName>& Names, TFunctionRef<void(UPrismButtonBase&)> Apply)
	{
		for (const FName Name : Names)
		{
			if (UPrismButtonBase* Control = WidgetTree->FindWidget<UPrismButtonBase>(Name))
			{
				Apply(*Control);
			}
			else
			{
				UE_LOG(LogPrismUIShowcase, Warning, TEXT("[Page] Page=%s Control=%s Result=NotFound"), *GetClass()->GetName(), *Name.ToString());
			}
		}
	};
	ForEach(SelectedControls, [](UPrismButtonBase& Control) { Control.SetLooksSelected(true); });
	ForEach(LoadingControls, [](UPrismButtonBase& Control) { Control.SetIsLoading(true); });
}
