#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "Widgets/PrismDialog.h"
#include "PrismShowDialog.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismShowDialogResultPin, FName, ButtonId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPrismShowConfirmPin);

/** The Show Prism Dialog node: opens a dialog and goes on from On Result when a button is chosen. */
UCLASS()
class PRISMUI_API UPrismShowDialogAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	/**
	 * Opens a Prism Dialog and goes on from On Result with the chosen button's Id.
	 *
	 * @param Title            The heading. Empty hides it.
	 * @param Body             The message, in rich text: theme tags work. Empty hides it.
	 * @param Buttons          The buttons, in order. Mark one Cancel for Back to choose it, and one Focused for focus
	 *                         to start there.
	 * @param DialogClass      A Blueprint made from Prism Dialog for a design of your own. Empty uses the ready one.
	 * @param Stack            A CommonUI stack (or queue) to add the dialog to. Empty puts it on the viewport, above
	 *                         everything else.
	 * @param OwningPlayer     The player whose input it takes. Empty uses the first local player.
	 * @param TimeoutSeconds   Above 0, the dialog chooses Timeout Button Id by itself after this many real seconds.
	 *                         Write {Seconds} in the body or in a button's label to show the seconds left:
	 *                         "Revert ({Seconds})".
	 * @param TimeoutButtonId  The Id of the button chosen when the time runs out. Empty uses the Cancel button.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Dialog", meta = (BlueprintInternalUseOnly = "true", WorldContext = "WorldContextObject",
		DisplayName = "Show Prism Dialog", AutoCreateRefTerm = "Buttons", AdvancedDisplay = "DialogClass,Stack,OwningPlayer,TimeoutSeconds,TimeoutButtonId"))
	static UPrismShowDialogAction* ShowPrismDialog(UObject* WorldContextObject, FText Title, FText Body, const TArray<FPrismDialogButton>& Buttons,
		TSubclassOf<UPrismDialog> DialogClass, UCommonActivatableWidgetContainerBase* Stack, APlayerController* OwningPlayer,
		float TimeoutSeconds = 0.f, FName TimeoutButtonId = NAME_None);

	/** Runs once, with the chosen button's Id. */
	UPROPERTY(BlueprintAssignable)
	FPrismShowDialogResultPin OnResult;

	/** The dialog the node opened, once it has run. */
	UPrismDialog* GetDialog() const { return Dialog; }

	//~ UBlueprintAsyncActionBase
	virtual void Activate() override;

private:
	UFUNCTION()
	void HandleResult(FName ButtonId);

	/** Lets go of a dialog that left without an answer: closed by code, or with its level. */
	void HandleDialogGone();

	UPROPERTY()
	TObjectPtr<UObject> WorldContext;

	UPROPERTY()
	TObjectPtr<UPrismDialog> Dialog;

	UPROPERTY()
	TSubclassOf<UPrismDialog> DialogClass;

	UPROPERTY()
	TObjectPtr<UCommonActivatableWidgetContainerBase> Stack;

	UPROPERTY()
	TObjectPtr<APlayerController> OwningPlayer;

	FText Title;
	FText Body;
	TArray<FPrismDialogButton> Buttons;
	float TimeoutSeconds = 0.f;
	FName TimeoutButtonId;
};

/** The Show Prism Confirm node: a yes / no question that goes on from Yes or from No. */
UCLASS()
class PRISMUI_API UPrismShowConfirmAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	/** The Ids of the two buttons, as the dialog reports them. */
	static const FName YesId;
	static const FName NoId;

	/**
	 * Asks a yes / no question in a Prism Dialog. Yes is the Primary button and has focus; No is the Cancel button, so
	 * Back answers No.
	 *
	 * @param Title         The question. Empty hides it.
	 * @param Body          More about it, in rich text. Empty hides it.
	 * @param YesLabel      The Yes button's text. Empty says "Yes".
	 * @param NoLabel       The No button's text. Empty says "No".
	 * @param DialogClass   A Blueprint made from Prism Dialog for a design of your own. Empty uses the ready one.
	 * @param Stack         A CommonUI stack (or queue) to add the dialog to. Empty puts it on the viewport.
	 * @param OwningPlayer  The player whose input it takes. Empty uses the first local player.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Dialog", meta = (BlueprintInternalUseOnly = "true", WorldContext = "WorldContextObject",
		DisplayName = "Show Prism Confirm", AdvancedDisplay = "DialogClass,Stack,OwningPlayer"))
	static UPrismShowConfirmAction* ShowPrismConfirm(UObject* WorldContextObject, FText Title, FText Body, FText YesLabel, FText NoLabel,
		TSubclassOf<UPrismDialog> DialogClass, UCommonActivatableWidgetContainerBase* Stack, APlayerController* OwningPlayer);

	/** The two buttons a confirm shows, with the labels filled in. */
	static TArray<FPrismDialogButton> MakeButtons(const FText& YesLabel, const FText& NoLabel);

	UPROPERTY(BlueprintAssignable)
	FPrismShowConfirmPin Yes;

	UPROPERTY(BlueprintAssignable)
	FPrismShowConfirmPin No;

	/** The dialog the node opened, once it has run. */
	UPrismDialog* GetDialog() const { return Dialog; }

	//~ UBlueprintAsyncActionBase
	virtual void Activate() override;

private:
	UFUNCTION()
	void HandleResult(FName ButtonId);

	/** Lets go of a dialog that left without an answer: closed by code, or with its level. */
	void HandleDialogGone();

	UPROPERTY()
	TObjectPtr<UObject> WorldContext;

	UPROPERTY()
	TObjectPtr<UPrismDialog> Dialog;

	UPROPERTY()
	TSubclassOf<UPrismDialog> DialogClass;

	UPROPERTY()
	TObjectPtr<UCommonActivatableWidgetContainerBase> Stack;

	UPROPERTY()
	TObjectPtr<APlayerController> OwningPlayer;

	FText Title;
	FText Body;
	TArray<FPrismDialogButton> Buttons;
};
