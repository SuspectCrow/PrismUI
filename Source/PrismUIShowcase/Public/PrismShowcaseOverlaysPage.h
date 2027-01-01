#pragma once

#include "CoreMinimal.h"
#include "Core/PrismNotification.h"
#include "PrismShowcasePage.h"
#include "Widgets/PrismDialog.h"
#include "Widgets/PrismTooltip.h"
#include "PrismShowcaseOverlaysPage.generated.h"

class UPrismText;

/** A dialog the page opens. */
USTRUCT(BlueprintType)
struct PRISMUISHOWCASE_API FPrismShowcaseDialog
{
	GENERATED_BODY()

	/** The Prism Button on the page that opens it, by name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FName Opener;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FText Title;

	/** In rich text: theme tags work. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (MultiLine = "true"))
	FText Body;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	TArray<FPrismDialogButton> Buttons;

	/** Above 0: after so many seconds it chooses its Cancel button by itself. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (ClampMin = "0"))
	float TimeoutSeconds = 0.f;
};

/** A notification the page shows twice: standing still on the page, and sent by a button. */
USTRUCT(BlueprintType)
struct PRISMUISHOWCASE_API FPrismShowcaseToast
{
	GENERATED_BODY()

	/** The Prism Button on the page that sends it, by name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification")
	FName Sender;

	/** The Prism Toast on the page that stands still, by name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification")
	FName Toast;

	/** How much of its time the one that stands still has left. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification", meta = (ClampMin = "0", ClampMax = "1"))
	float TimeLeft = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification")
	FPrismNotification Notification;
};

/** The showcase's page of what appears over a screen: opens its dialogs and sends its notifications. */
UCLASS(Abstract, meta = (DisplayName = "Prism Showcase Overlays Page"))
class PRISMUISHOWCASE_API UPrismShowcaseOverlaysPage : public UPrismShowcasePage
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase", meta = (TitleProperty = "Opener"))
	TArray<FPrismShowcaseDialog> Dialogs;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase", meta = (TitleProperty = "Sender"))
	TArray<FPrismShowcaseToast> Toasts;

	/** What both tooltips say: the one that stands still and the one that Tooltip Area shows. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	FPrismTooltipContent TooltipContent;

protected:
	//~ UUserWidget
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Says what was chosen in the last dialog. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismText> AnswerText;

	/** Stands still on the page. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismTooltipWidget> Tooltip;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismTooltipArea> TooltipArea;

private:
	void OpenDialog(int32 Index);
	void SendToast(int32 Index);

	UFUNCTION()
	void HandleDialogResult(FName ButtonId);
};
