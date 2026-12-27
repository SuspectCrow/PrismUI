#pragma once

#include "CoreMinimal.h"
#include "CommonInputBaseTypes.h"
#include "Widgets/PrismButton.h"
#include "PrismTestHoldButton.generated.h"

/** For the automation tests only: a Prism Button whose hold the test moves forward itself. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismTestHoldButton : public UPrismButton
{
	GENERATED_BODY()

public:
	/** One frame of a hold. False when the hold is over. */
	bool Hold(float DeltaTime) { return NativeOnHoldProgress(DeltaTime); }

	/** What an input action's hold tells the button. */
	void TellActionProgress(float Progress) { HandleActionHoldProgress(Progress); }
	void TellActionPressed() { HandleActionHoldPressed(); }
	void TellActionReleased() { HandleActionHoldReleased(); }
	void TriggerAction() { HandleActionExecuted(); }
	/** One frame with the action's key down. */
	void HoldAction(float DeltaTime) { AdvanceActionHold(DeltaTime); }

	FReply PreviewKeyDown(const FKeyEvent& Event) { return NativeOnPreviewKeyDown(FGeometry(), Event); }
	void GetPointer() { NativeOnHovered(); }
	void LosePointer() { NativeOnUnhovered(); }
	void Close() { NativeDestruct(); }
	void Reopen() { SynchronizeProperties(); }

	void SetCommonUIClickSound(USoundBase* Sound) { ClickedSlateSoundOverride.SetResourceObject(Sound); }

	virtual void HandleThemeChanged() override
	{
		++ThemeChanges;
		Super::HandleThemeChanged();
	}
	int32 ThemeChanges = 0;

	void SetHoldData(TSubclassOf<UCommonUIHoldData> InData)
	{
		HoldData = InData;
		UpdateHoldData(ECommonInputType::MouseAndKeyboard);
	}
};

/** For the automation tests only: hold times of a control's own. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismTestHoldData : public UCommonUIHoldData
{
	GENERATED_BODY()

public:
	UPrismTestHoldData() { KeyboardAndMouse.HoldTime = 0.4f; }
};
