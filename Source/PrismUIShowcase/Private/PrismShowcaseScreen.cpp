#include "PrismShowcaseScreen.h"

#include "CommonInputSettings.h"
#include "ICommonInputModule.h"
#include "Input/CommonUIInputTypes.h"
#include "InputAction.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismText.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismShowcaseScreen)

void UPrismShowcaseScreen::SetNumber(int32 InNumber)
{
	Number = InNumber;
	const bool bFirst = Number <= 1;
	Title->SetText(FText::AsCultureInvariant(FString::Printf(TEXT("Screen %d"), Number)));
	BackButton->SetVisibility(bFirst ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	// The first one is always there: opening its page must not take the focus from the page list, and Back must close the
	// showcase instead of emptying the stack.
	bSupportsActivationFocus = !bFirst;
	// The stack uses a closed screen again, under another number.
	BackBinding.Unregister();
	if (!bFirst)
	{
		const UCommonInputSettings& Input = ICommonInputModule::GetSettings();
		const FSimpleDelegate Close = FSimpleDelegate::CreateUObject(this, &ThisClass::DeactivateWidget);
		FBindUIActionArgs Back = Input.GetEnhancedInputBackAction() ? FBindUIActionArgs(Input.GetEnhancedInputBackAction(), true, Close)
			: FBindUIActionArgs(Input.GetDefaultBackAction(), true, Close);
		Back.OverrideDisplayName = INVTEXT("Back");
		BackBinding = RegisterUIActionBinding(Back);
	}
}

void UPrismShowcaseScreen::NativeConstruct()
{
	Super::NativeConstruct();
	NextButton->OnClicked().AddWeakLambda(this, [this] { OnNext.ExecuteIfBound(); });
	BackButton->OnClicked().AddWeakLambda(this, [this] { DeactivateWidget(); });
}

void UPrismShowcaseScreen::NativeDestruct()
{
	NextButton->OnClicked().RemoveAll(this);
	BackButton->OnClicked().RemoveAll(this);
	Super::NativeDestruct();
}

UWidget* UPrismShowcaseScreen::NativeGetDesiredFocusTarget() const
{
	return NextButton;
}

TOptional<FUIInputConfig> UPrismShowcaseScreen::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}
