#pragma once

#include "CoreMinimal.h"
#include "Input/CommonBoundActionBar.h"
#include "Input/CommonBoundActionButtonInterface.h"
#include "Input/UIActionBindingHandle.h"
#include "Widgets/PrismButton.h"
#include "PrismActionBar.generated.h"

class UPrismKeyHint;

/**
 * One entry of a Prism Action Bar: the action's key on a chip, then its name ("Esc  Back"). A click runs the action,
 * and while a hold action is held the chip fills. A Ghost Prism Button underneath: Variant, Size and Style work as on
 * any Prism Button. In a Blueprint, a Prism Key Hint named "KeyHint" and a Prism Text named "Label" are filled in.
 */
UCLASS(meta = (DisplayName = "Prism Action Button"))
class PRISMUI_API UPrismActionButton : public UPrismButton, public ICommonBoundActionButtonInterface
{
	GENERATED_BODY()

public:
	UPrismActionButton(const FObjectInitializer& ObjectInitializer);

	//~ ICommonBoundActionButtonInterface
	virtual void SetRepresentedAction(FUIActionBindingHandle InBindingHandle) override;

	FUIActionBindingHandle GetRepresentedAction() const { return BindingHandle; }
	UPrismKeyHint* GetKeyHint() const { return KeyHint; }

	//~ UWidget
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	//~ UPrismButtonBase
	virtual void BuildDefaultWidgetTree() override;

	//~ UCommonButtonBase
	virtual void NativeOnClicked() override;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismKeyHint> KeyHint;

private:
	void HandleHoldProgressed(float Progress);
	void StopWatchingHold();

	FUIActionBindingHandle BindingHandle;
	FDelegateHandle HoldProgressedHandle;
};

/**
 * A row of the actions the screen in front accepts, each with its key for the device in use: CommonUI's Bound Action
 * Bar with Prism Action Buttons. It lists what the active screen registered to show in the action bar: its Back
 * (when the screen shows it), buttons with a Triggering Input Action, and actions from the Register Prism UI Action
 * node. Put one at the bottom of a root layout or a screen.
 */
UCLASS(meta = (DisplayName = "Prism Action Bar"))
class PRISMUI_API UPrismActionBar : public UCommonBoundActionBar
{
	GENERATED_BODY()

public:
	UPrismActionBar(const FObjectInitializer& ObjectInitializer);

protected:
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
};
