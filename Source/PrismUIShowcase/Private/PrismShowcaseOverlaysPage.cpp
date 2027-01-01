#include "PrismShowcaseOverlaysPage.h"

#include "Core/PrismNotificationLibrary.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismToast.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismShowcaseOverlaysPage)

void UPrismShowcaseOverlaysPage::NativeConstruct()
{
	Super::NativeConstruct();
	Tooltip->SetContent(TooltipContent);
	TooltipArea->SetTooltipContent(TooltipContent);
	for (int32 Index = 0; Index < Dialogs.Num(); ++Index)
	{
		if (UPrismButton* Opener = FindPart<UPrismButton>(Dialogs[Index].Opener))
		{
			Opener->OnClicked().AddUObject(this, &ThisClass::OpenDialog, Index);
		}
	}
	for (int32 Index = 0; Index < Toasts.Num(); ++Index)
	{
		if (UPrismButton* Sender = FindPart<UPrismButton>(Toasts[Index].Sender))
		{
			Sender->OnClicked().AddUObject(this, &ThisClass::SendToast, Index);
		}
		if (UPrismToast* Toast = FindPart<UPrismToast>(Toasts[Index].Toast))
		{
			Toast->SetNotification(Toasts[Index].Notification);
			Toast->SetTimeLeftShare(Toasts[Index].TimeLeft);
		}
	}
}

void UPrismShowcaseOverlaysPage::NativeDestruct()
{
	for (const FPrismShowcaseDialog& Dialog : Dialogs)
	{
		if (UPrismButton* Opener = FindPart<UPrismButton>(Dialog.Opener))
		{
			Opener->OnClicked().RemoveAll(this);
		}
	}
	for (const FPrismShowcaseToast& Toast : Toasts)
	{
		if (UPrismButton* Sender = FindPart<UPrismButton>(Toast.Sender))
		{
			Sender->OnClicked().RemoveAll(this);
		}
		// They would go on in a corner of the screen, over the next page. Only the page's own: the game may have some.
		UPrismNotificationLibrary::RemovePrismNotification(this, Toast.Notification.Id, GetOwningPlayer());
	}
	Super::NativeDestruct();
}

void UPrismShowcaseOverlaysPage::OpenDialog(int32 Index)
{
	const FPrismShowcaseDialog& Each = Dialogs[Index];
	if (UPrismDialog* Dialog = UPrismDialog::Show(this, Each.Title, Each.Body, Each.Buttons, nullptr, nullptr, GetOwningPlayer(), Each.TimeoutSeconds))
	{
		Dialog->OnResult.AddUniqueDynamic(this, &ThisClass::HandleDialogResult);
	}
}

void UPrismShowcaseOverlaysPage::HandleDialogResult(FName ButtonId)
{
	AnswerText->SetText(FText::AsCultureInvariant(FString::Printf(TEXT("The last answer: %s"), *ButtonId.ToString())));
}

void UPrismShowcaseOverlaysPage::SendToast(int32 Index)
{
	const FPrismNotification& Each = Toasts[Index].Notification;
	UPrismNotificationLibrary::ShowPrismNotification(this, Each.Title, Each.Body, Each.Kind, Each.Id, Each.Icon, Each.Duration, Each.bUntilRemoved, Each.Priority, GetOwningPlayer());
}
