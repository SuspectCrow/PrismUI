#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Input/UIActionBindingHandle.h"
#include "PrismShowcaseScreen.generated.h"

class UPrismButton;
class UPrismText;

/** A small screen for the showcase's Prism Screen Stack: it opens the next one over it and, unless it is the first, closes. */
UCLASS(Abstract, meta = (DisplayName = "Prism Showcase Screen"))
class PRISMUISHOWCASE_API UPrismShowcaseScreen : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	/**
	 * Call it before the screen opens. The first screen leaves the focus and Back to the page it is part of. Back is bound here
	 * and not with Is Back Handler, which is read when the stack makes the widget: before anyone can give it a number.
	 */
	void SetNumber(int32 InNumber);
	int32 GetNumber() const { return Number; }

	/** The button that opens the next screen. */
	UPrismButton* GetNextButton() const { return NextButton; }

	/** The player asked for the next screen. */
	FSimpleDelegate OnNext;

protected:
	//~ UUserWidget
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	//~ UCommonActivatableWidget
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismText> Title;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismButton> NextButton;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismButton> BackButton;

private:
	int32 Number = 1;
	FUIActionBindingHandle BackBinding;
};
