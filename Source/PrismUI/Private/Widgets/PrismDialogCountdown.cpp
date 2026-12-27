// The countdown of a Prism Dialog (see UPrismDialog::Show): when it runs out, one of the buttons is chosen.

#include "Widgets/PrismDialog.h"

#include "HAL/PlatformTime.h"
#include "PrismUIModule.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismRichText.h"

namespace PrismDialogCountdownPrivate
{
	/** The placeholder for the seconds left in a body or a button's label. */
	const TCHAR* const SecondsArgument = TEXT("Seconds");

	/** How often a countdown looks at the clock: a new second shows at most this late. */
	constexpr float CountdownInterval = 0.05f;

	bool HasSeconds(const FText& Text)
	{
		TArray<FString> Arguments;
		FText::GetFormatPatternParameters(Text, Arguments);
		return Arguments.Contains(SecondsArgument);
	}
}

void UPrismDialog::SetTimeout(float Seconds, FName ButtonId)
{
	TimeoutSeconds = FMath::Max(Seconds, 0.f);
	TimeoutButtonId = ButtonId;
	if (TimeoutSeconds > 0.f)
	{
		const FPrismDialogButton* Button = FindTimeoutButton();
		if (!Button)
		{
			UE_LOG(LogPrismUI, Warning, TEXT("[Dialog] Show Title=\"%s\" TimeoutButtonId=%s Result=NoCountdown: no button has that Id and none is marked Cancel"), *Title.ToString(), *ButtonId.ToString());
			TimeoutSeconds = 0.f;
		}
		else if (!ButtonId.IsNone() && Button->Id != ButtonId)
		{
			UE_LOG(LogPrismUI, Warning, TEXT("[Dialog] Show Title=\"%s\" TimeoutButtonId=%s Result=NoSuchButton: the countdown chooses the Cancel button %s"), *Title.ToString(), *ButtonId.ToString(), *Button->Id.ToString());
		}
	}
	SecondsLeft = FMath::CeilToInt32(TimeoutSeconds);
	if (TimeoutSeconds > 0.f)
	{
		RefreshBackAction();
		ApplyContent();
	}
}

const FPrismDialogButton* UPrismDialog::FindTimeoutButton() const
{
	const FPrismDialogButton* Named = TimeoutButtonId.IsNone() ? nullptr : Buttons.FindByPredicate([this](const FPrismDialogButton& Entry) { return Entry.Id == TimeoutButtonId; });
	return Named ? Named : Buttons.FindByPredicate([](const FPrismDialogButton& Entry) { return Entry.bCancel; });
}

void UPrismDialog::StartCountdown()
{
	// The platform clock from an engine ticker, not a Slate timer: Slate counts a frame longer than 1/8 s short, which a
	// change of display mode makes, and runs no timers for a dialog that is covered or in a minimized window.
	StopCountdown();
	CountdownEnd = FPlatformTime::Seconds() + TimeoutSeconds;
	CountdownTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float) { return UpdateCountdown(FPlatformTime::Seconds()); }), PrismDialogCountdownPrivate::CountdownInterval);
}

void UPrismDialog::StopCountdown()
{
	FTSTicker::RemoveTicker(CountdownTicker);
	CountdownTicker.Reset();
}

bool UPrismDialog::UpdateCountdown(double Now)
{
	const double TimeLeft = CountdownEnd - Now;
	if (TimeLeft > 0.0)
	{
		// Rounded up, and never above the whole time, which the clock's rounding could give at the start.
		const int32 NewSecondsLeft = FMath::Min(FMath::CeilToInt32(TimeLeft), FMath::CeilToInt32(TimeoutSeconds));
		if (NewSecondsLeft != SecondsLeft)
		{
			SecondsLeft = NewSecondsLeft;
			RefreshSeconds();
		}
		return true;
	}

	const UCommonActivatableWidgetContainerBase* Stack = OwningStack.Get();
	if (!IsActivated() && Stack && Stack->GetActiveWidget() == this)
	{
		// The stack is moving away from it: closed by code, which is no answer (the stack then drops it and the
		// countdown with it), or being covered, which is over in a moment.
		return true;
	}
	if (const FPrismDialogButton* Button = FindTimeoutButton())
	{
		Choose(Button->Id);
	}
	return false;
}

FText UPrismDialog::WithSeconds(const FText& Text) const
{
	return TimeoutSeconds > 0.f && PrismDialogCountdownPrivate::HasSeconds(Text) ? FText::FormatNamed(Text, PrismDialogCountdownPrivate::SecondsArgument, SecondsLeft) : Text;
}

void UPrismDialog::RefreshSeconds()
{
	// A shorter number ("9" after "10") must not make the texts, and the panel around them, narrower: each keeps the
	// width it had.
	if (BodyText && PrismDialogCountdownPrivate::HasSeconds(Body))
	{
		if (!BodyMinWidth.IsSet())
		{
			BodyMinWidth = BodyText->GetMinDesiredWidth();
		}
		BodyText->SetMinDesiredWidth(FMath::Max(BodyMinWidth.GetValue(), static_cast<float>(BodyText->GetDesiredSize().X)));
		BodyText->SetText(WithSeconds(Body));
	}
	for (int32 Index = 0; Index < ButtonWidgets.Num(); ++Index)
	{
		if (ButtonWidgets[Index] && PrismDialogCountdownPrivate::HasSeconds(Buttons[Index].Label))
		{
			ButtonWidgets[Index]->SetMinDimensions(FMath::CeilToInt32(ButtonWidgets[Index]->GetDesiredSize().X), 0);
			ButtonWidgets[Index]->SetLabelText(WithSeconds(Buttons[Index].Label));
		}
	}
	RefreshBackAction();
}
