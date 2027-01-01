#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PrismShowcasePage.generated.h"

/**
 * A page of the Prism showcase. It does what only code can do: puts widgets into states, so a page can show a selected
 * or a loading button beside the others, and ties tabs to the pages they turn.
 */
UCLASS(Abstract, meta = (DisplayName = "Prism Showcase Page"))
class PRISMUISHOWCASE_API UPrismShowcasePage : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Names of the Prism controls on this page that look selected. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TArray<FName> SelectedControls;

	/** Names of the Prism controls on this page that are loading all the time. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TArray<FName> LoadingControls;

	/** Names of the Prism Check Boxes and Switches on this page that are on when the page first opens. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TArray<FName> CheckedControls;

	/** The states (bits of Prism Widget State) of the Prism State Shapes and Indicators on this page, by the widget's name. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TMap<FName, int32> ShapeStates;

	/** The Prism Tab Bars on this page, each with the Widget Switcher whose pages it turns. Both by name. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TMap<FName, FName> TabSwitchers;

protected:
	//~ UUserWidget
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	/** The widget of that name on this page. Null and a warning when there is none of that class. */
	template <typename WidgetType>
	WidgetType* FindPart(FName Name) const
	{
		return Cast<WidgetType>(FindPart(Name, WidgetType::StaticClass()));
	}

private:
	UWidget* FindPart(FName Name, const UClass* Class) const;
};
