#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismKeyCapture.h"
#include "Framework/Commands/InputChord.h"
#include "Styles/PrismKeySelectorStyle.h"
#include "Widgets/PrismButtonBase.h"
#include "PrismKeySelector.generated.h"

class IInputProcessor;
class UHorizontalBox;
class UPrismIcon;
class UPrismShape;
class UPrismStateShape;
class UPrismText;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismOnKeySelected, FInputChord, SelectedKey);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismOnKeyListeningChanged, bool, bIsListening);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPrismOnKeyListeningCancelled);

/**
 * Picks a key by pressing it, for a key binding row. Click it, or press accept on it, and it waits for a key: keyboard,
 * mouse button, mouse wheel or gamepad, wherever the cursor is, and with Ctrl, Shift and Alt combos when allowed. While
 * it waits, every press goes to it and nothing else on screen reacts.
 *
 * It only reports the key (On Key Selected) and shows it. Storing it in the player's input settings, conflicts and
 * resetting to the default belong to whoever owns the row: when they refuse a key, they put the old one back with Set
 * Selected Key.
 *
 * Use it as it is, or make a Blueprint from it: a Prism State Shape "Background", a Prism Shape "Chip", a Prism Shape
 * "TimeoutFill", a Prism Text "KeyText" and a Prism Icon "KeyIcon" are driven by the look; each is optional.
 */
UCLASS(meta = (DisplayName = "Prism Key Selector"))
class PRISMUI_API UPrismKeySelector : public UPrismButtonBase
{
	GENERATED_BODY()

public:
	UPrismKeySelector(const FObjectInitializer& ObjectInitializer);

	/** Waits for a key. Another selector that was waiting stops, as if cancelled. Does nothing while disabled. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Selector")
	void StartListening();

	/** Stops waiting without a key, and says so through On Cancelled. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Selector")
	void CancelListening();

	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Selector")
	bool IsListening() const { return bListening; }

	/** Shows a key without reporting it: the row's current binding, or the old key back after a refused one. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Selector")
	void SetSelectedKey(FInputChord InSelectedKey);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Selector")
	FInputChord GetSelectedKey() const { return SelectedKey; }

	/** The text on the chip now; with Chip Per Key, the whole combo in one text. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Selector")
	FText GetKeyText() const;

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Selector")
	void SetAcceptedKeys(EPrismAcceptedKeys InAcceptedKeys);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Selector")
	void SetAllowCombos(bool bInAllowCombos);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Selector")
	void SetBlockedKeys(const TArray<FKey>& InBlockedKeys);

	/** Uses a style asset for the selector's design. Null returns to the Look below. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Selector")
	void SetPrismStyle(UPrismKeySelectorStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Selector")
	void SetLook(const FPrismKeySelectorLook& InLook);

	/** The look in use: the style asset's, or the widget's own. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Selector")
	const FPrismKeySelectorLook& GetEffectiveLook() const;

	/** The part of the time to press a key that is left, 1 to 0; 0 while not waiting. */
	float GetTimeLeftFraction() const;

	/** A key was pressed and is now shown. Not called by Set Selected Key. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Key Selector")
	FPrismOnKeySelected OnKeySelected;

	/** The selector started or stopped waiting for a key. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Key Selector")
	FPrismOnKeyListeningChanged OnListeningChanged;

	/** Waiting ended without a key: a cancel key, the time ran out, or another selector started. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Key Selector")
	FPrismOnKeyListeningCancelled OnCancelled;

	/** Called by the input pre-processor while waiting. Each returns whether the event is used up. */
	bool HandleCapturedKeyDown(const FKey& Key, bool bIsRepeat);
	bool HandleCapturedKeyUp(const FKey& Key);
	void TickListening(float DeltaTime);

	UPrismStateShape* GetBackground() const { return Background; }
	UPrismShape* GetChip() const { return Chip; }
	UPrismShape* GetTimeoutFill() const { return TimeoutFill; }
	UPrismText* GetKeyTextWidget() const { return KeyText; }
	UPrismIcon* GetKeyIcon() const { return KeyIcon; }
	UHorizontalBox* GetModifiers() const { return Modifiers; }

	//~ UPrismButtonBase
	virtual bool UsesForegroundColor() const override;

protected:
	//~ UPrismButtonBase
	virtual void BuildDefaultWidgetTree() override;
	virtual void RefreshStyle() override;
	virtual void ApplyStates(EPrismWidgetState States, bool bAnimate) override;

	//~ UCommonButtonBase
	virtual void NativeOnClicked() override;

	//~ UUserWidget
	virtual void NativeDestruct() override;

	/**
	 * The key shown now. Set Selected Key changes it without reporting; pressing a key changes it and reports. A view
	 * model can bind to it both ways.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, FieldNotify, Getter, Setter, BlueprintGetter = "GetSelectedKey", BlueprintSetter = "SetSelectedKey", Category = "Prism")
	FInputChord SelectedKey;

	/** Which keys count. A settings screen often has one column for keyboard and mouse and one for gamepad. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	EPrismAcceptedKeys AcceptedKeys = EPrismAcceptedKeys::Any;

	/**
	 * Ctrl, Shift and Alt held while a keyboard or mouse key goes down make a combo ("Ctrl + H"); one pressed and
	 * released on its own is chosen by itself. Off: a modifier is chosen the moment it goes down. Gamepad buttons never
	 * take modifiers.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	bool bAllowCombos = true;

	/** Keys that can never be chosen, such as the keys that open the menu. They still count as modifiers of a combo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TArray<FKey> BlockedKeys;

	/**
	 * Keys that stop waiting without a choice; they can never be chosen. The gamepad's View button, not B, so B can be
	 * bound like any other button.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TArray<FKey> CancelKeys;

	/** Seconds to press a key before waiting ends by itself. 0 waits until a key or a cancel key. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (ClampMin = "0", Units = "s"))
	float TimeoutSeconds = 10.f;

	/** On the chip while waiting for a key. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	FText ListeningText;

	/** On the chip when there is no key. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	FText EmptyText;

	/** The selector's design as an asset. When set, it replaces the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TObjectPtr<UPrismKeySelectorStyle> PrismStyle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "PrismStyle == nullptr"))
	FPrismKeySelectorLook Look;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismStateShape> Background;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismShape> Chip;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismShape> TimeoutFill;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> KeyText;

	/** Shows a single key's icon in place of its text, for keys that have one. Without this widget the text shows. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismIcon> KeyIcon;

	/** Holds the chips of a combo's Ctrl, Shift and Alt (Chip Per Key). Without this widget a combo stays on one chip. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> Modifiers;

private:
	/** The look's chip, high enough for an icon when the keys have some. */
	FPrismKeyHintLook GetChipLook() const;

	/** Leaves the waiting state: no more input taken, the key or the empty text back on the chip. */
	void StopListening();

	/** Ends the waiting with the key that was pressed, and reports it. */
	void AcceptCapturedKey();

	/** Puts the selected key, the waiting text or the combo being pressed on the chip. */
	void RefreshKeyText();

	void RefreshTimeoutFill();

	FPrismKeyCapture Capture;
	TSharedPtr<IInputProcessor> InputProcessor;
	bool bListening = false;
	float TimeLeft = 0.f;
	/** When this wait last sounded a refusal; negative: not yet. */
	double LastRefusedSoundTime = -1.0;
};
