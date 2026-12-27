#include "Widgets/PrismShowDialog.h"

#include "PrismUIModule.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismShowDialogAction* UPrismShowDialogAction::ShowPrismDialog(UObject* WorldContextObject, FText Title, FText Body, const TArray<FPrismDialogButton>& Buttons,
	TSubclassOf<UPrismDialog> DialogClass, UCommonActivatableWidgetContainerBase* Stack, APlayerController* OwningPlayer, float TimeoutSeconds, FName TimeoutButtonId)
{
	UPrismShowDialogAction* Action = NewObject<UPrismShowDialogAction>();
	Action->WorldContext = WorldContextObject;
	Action->Title = Title;
	Action->Body = Body;
	Action->Buttons = Buttons;
	Action->DialogClass = DialogClass;
	Action->Stack = Stack;
	Action->OwningPlayer = OwningPlayer;
	Action->TimeoutSeconds = TimeoutSeconds;
	Action->TimeoutButtonId = TimeoutButtonId;
	// Kept alive by the game instance until the result comes, however long the player takes.
	Action->RegisterWithGameInstance(WorldContextObject);
	return Action;
}

void UPrismShowDialogAction::Activate()
{
	Dialog = UPrismDialog::Show(WorldContext, Title, Body, Buttons, DialogClass, Stack, OwningPlayer, TimeoutSeconds, TimeoutButtonId);
	if (!Dialog)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Dialog] ShowPrismDialog Title=\"%s\" Result=NotOpened"), *Title.ToString());
		SetReadyToDestroy();
		return;
	}
	Dialog->OnResult.AddDynamic(this, &UPrismShowDialogAction::HandleResult);
	Dialog->OnSlateReleased().AddUObject(this, &UPrismShowDialogAction::HandleDialogGone);
}

void UPrismShowDialogAction::HandleDialogGone()
{
	// A stack uses the same dialog for its next question, whose answer is not this node's.
	Dialog->OnResult.RemoveDynamic(this, &UPrismShowDialogAction::HandleResult);
	Dialog->OnSlateReleased().RemoveAll(this);
	SetReadyToDestroy();
}

void UPrismShowDialogAction::HandleResult(FName ButtonId)
{
	if (Dialog)
	{
		Dialog->OnResult.RemoveDynamic(this, &UPrismShowDialogAction::HandleResult);
		Dialog->OnSlateReleased().RemoveAll(this);
	}
	OnResult.Broadcast(ButtonId);
	SetReadyToDestroy();
}

const FName UPrismShowConfirmAction::YesId(TEXT("Yes"));
const FName UPrismShowConfirmAction::NoId(TEXT("No"));

TArray<FPrismDialogButton> UPrismShowConfirmAction::MakeButtons(const FText& YesLabel, const FText& NoLabel)
{
	FPrismDialogButton YesButton;
	YesButton.Id = YesId;
	// A library default, as the rule allows: a game gives its own (translated) words through the node.
	YesButton.Label = YesLabel.IsEmpty() ? LOCTEXT("DialogYes", "Yes") : YesLabel;
	YesButton.Variant = EPrismButtonVariant::Primary;
	YesButton.bFocused = true;

	FPrismDialogButton NoButton;
	NoButton.Id = NoId;
	NoButton.Label = NoLabel.IsEmpty() ? LOCTEXT("DialogNo", "No") : NoLabel;
	NoButton.Variant = EPrismButtonVariant::Secondary;
	NoButton.bCancel = true;
	return { YesButton, NoButton };
}

UPrismShowConfirmAction* UPrismShowConfirmAction::ShowPrismConfirm(UObject* WorldContextObject, FText Title, FText Body, FText YesLabel, FText NoLabel,
	TSubclassOf<UPrismDialog> DialogClass, UCommonActivatableWidgetContainerBase* Stack, APlayerController* OwningPlayer)
{
	UPrismShowConfirmAction* Action = NewObject<UPrismShowConfirmAction>();
	Action->WorldContext = WorldContextObject;
	Action->Title = Title;
	Action->Body = Body;
	Action->Buttons = MakeButtons(YesLabel, NoLabel);
	Action->DialogClass = DialogClass;
	Action->Stack = Stack;
	Action->OwningPlayer = OwningPlayer;
	Action->RegisterWithGameInstance(WorldContextObject);
	return Action;
}

void UPrismShowConfirmAction::Activate()
{
	Dialog = UPrismDialog::Show(WorldContext, Title, Body, Buttons, DialogClass, Stack, OwningPlayer);
	if (!Dialog)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Dialog] ShowPrismConfirm Title=\"%s\" Result=NotOpened"), *Title.ToString());
		SetReadyToDestroy();
		return;
	}
	Dialog->OnResult.AddDynamic(this, &UPrismShowConfirmAction::HandleResult);
	Dialog->OnSlateReleased().AddUObject(this, &UPrismShowConfirmAction::HandleDialogGone);
}

void UPrismShowConfirmAction::HandleDialogGone()
{
	// A stack uses the same dialog for its next question, whose answer is not this node's.
	Dialog->OnResult.RemoveDynamic(this, &UPrismShowConfirmAction::HandleResult);
	Dialog->OnSlateReleased().RemoveAll(this);
	SetReadyToDestroy();
}

void UPrismShowConfirmAction::HandleResult(FName ButtonId)
{
	if (Dialog)
	{
		Dialog->OnResult.RemoveDynamic(this, &UPrismShowConfirmAction::HandleResult);
		Dialog->OnSlateReleased().RemoveAll(this);
	}
	if (ButtonId == YesId)
	{
		Yes.Broadcast();
	}
	else
	{
		No.Broadcast();
	}
	SetReadyToDestroy();
}

#undef LOCTEXT_NAMESPACE
