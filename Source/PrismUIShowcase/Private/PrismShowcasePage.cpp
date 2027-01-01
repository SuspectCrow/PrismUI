#include "PrismShowcasePage.h"

#include "Blueprint/WidgetTree.h"
#include "Components/WidgetSwitcher.h"
#include "PrismUIShowcaseModule.h"
#include "Widgets/PrismButtonBase.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismTabBar.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismShowcasePage)

void UPrismShowcasePage::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	for (const FName Name : CheckedControls)
	{
		if (UPrismCheckBox* Control = FindPart<UPrismCheckBox>(Name))
		{
			Control->SetIsChecked(true);
		}
	}
}

void UPrismShowcasePage::NativeConstruct()
{
	Super::NativeConstruct();
	for (const FName Name : SelectedControls)
	{
		if (UPrismButtonBase* Control = FindPart<UPrismButtonBase>(Name))
		{
			Control->SetLooksSelected(true);
		}
	}
	for (const FName Name : LoadingControls)
	{
		if (UPrismButtonBase* Control = FindPart<UPrismButtonBase>(Name))
		{
			Control->SetIsLoading(true);
		}
	}
	for (const TPair<FName, int32>& Each : ShapeStates)
	{
		if (UPrismStateShape* Shape = FindPart<UPrismStateShape>(Each.Key))
		{
			Shape->SetStates(Each.Value, /*bAnimate*/ false);
		}
	}
	for (const TPair<FName, FName>& Each : TabSwitchers)
	{
		UPrismTabBar* Tabs = FindPart<UPrismTabBar>(Each.Key);
		UWidgetSwitcher* Switcher = FindPart<UWidgetSwitcher>(Each.Value);
		if (Tabs && Switcher)
		{
			Tabs->SetLinkedSwitcher(Switcher);
		}
	}
}

UWidget* UPrismShowcasePage::FindPart(FName Name, const UClass* Class) const
{
	UWidget* Part = WidgetTree->FindWidget(Name);
	if (!Part || !Part->IsA(Class))
	{
		UE_LOG(LogPrismUIShowcase, Warning, TEXT("[Page] Page=%s Part=%s Class=%s Result=NotFound"), *GetClass()->GetName(), *Name.ToString(), *Class->GetName());
		return nullptr;
	}
	return Part;
}
