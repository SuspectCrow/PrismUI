#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/PrismThemeRegistry.h"
#include "Framework/Commands/InputChord.h"
#include "InputCoreTypes.h"
#include "Styles/PrismKeyHintStyle.h"
#include "PrismKeyHint.generated.h"

class UHorizontalBox;
class UInputAction;
enum class ECommonInputType : uint8;
class UPrismIcon;
class UPrismShape;
class UPrismText;

/** Where a Prism Key Hint takes its key from. */
UENUM(BlueprintType)
enum class EPrismKeyHintSource : uint8
{
	/** One key, always the same. */
	Key,
	/**
	 * The key the player's input settings map to an Input Action, for the device in use: it follows device changes and
	 * remapping. The designer has no player to ask, so there the chip shows the action's name, faded and in brackets.
	 */
	InputAction,
	/** A key with Ctrl, Shift or Alt, always the same, on a chip per key. */
	Combo
};

/**
 * A key on a chip: "Esc", "Enter", "A". Shows one key, or the key of an Input Action for the device the player is
 * using, and changes when they switch between keyboard and gamepad or remap the action. While a hold action is held,
 * a strip fills the chip as far as the hold has come. A key with an icon in the Prism Key Glyphs shows the icon in place
 * of the chip and its text.
 *
 * Use it as it is, or make a Blueprint from it: a Prism Shape "Background", a Prism Text "KeyText", a Prism Shape
 * "HoldFill" and a Prism Icon "KeyIcon" are driven by the look; each is optional. A new Blueprint starts with the ready layout.
 */
UCLASS(meta = (DisplayName = "Prism Key Hint"))
class PRISMUI_API UPrismKeyHint : public UUserWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	/** Shows one key, whatever device is in use. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Hint")
	void SetKey(FKey InKey);

	/** Shows the key mapped to an Input Action for the device in use. Null shows nothing. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Hint")
	void SetInputAction(UInputAction* InInputAction);

	/** Shows a key with its Ctrl, Shift and Alt, each on a chip of its own. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Hint")
	void SetCombo(FInputChord InCombo);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Hint")
	UInputAction* GetInputAction() const { return InputAction; }

	/** The key on the chip now; none when the action has no key for the device in use. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Hint")
	FKey GetDisplayedKey() const { return DisplayedKey; }

	/** The text on the chip now, or the name of the key whose icon shows. A combo's keys in one text ("Ctrl + F"). */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Hint")
	FText GetKeyText() const;

	/** How far a hold has come, 0 to 1. 0 hides the strip. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Hint")
	void SetHoldProgress(float InProgress);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Hint")
	float GetHoldProgress() const { return HoldProgress; }

	/** Uses a style asset for the hint's design. Null returns to the Look below. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Hint")
	void SetStyle(UPrismKeyHintStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Key Hint")
	void SetLook(const FPrismKeyHintLook& InLook);

	/** The look in use: the style asset's, or the widget's own. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Hint")
	const FPrismKeyHintLook& GetEffectiveLook() const;

	/** Works out the key again: for the device in use, from the player's current mappings. Called on every change of either. */
	void RefreshKey();

	UPrismShape* GetBackground() const { return Background; }
	UPrismText* GetKeyTextWidget() const { return KeyText; }
	UPrismShape* GetHoldFill() const { return HoldFill; }
	UPrismIcon* GetKeyIcon() const { return KeyIcon; }
	UHorizontalBox* GetModifiers() const { return Modifiers; }

	//~ UUserWidget
	virtual bool Initialize() override;

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	//~ IPrismThemedWidget
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ UUserWidget
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Builds the layout of a hint that has no Blueprint. */
	void BuildDefaultWidgetTree();

	void ApplyLook();
	void ApplyHoldProgress();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	EPrismKeyHintSource Source = EPrismKeyHintSource::Key;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Source == EPrismKeyHintSource::Key", EditConditionHides))
	FKey Key = EKeys::Enter;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Source == EPrismKeyHintSource::InputAction", EditConditionHides))
	TObjectPtr<UInputAction> InputAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Source == EPrismKeyHintSource::Combo", EditConditionHides))
	FInputChord Combo;

	/** The hint's design as an asset. When set, it replaces the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TObjectPtr<UPrismKeyHintStyle> Style;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr"))
	FPrismKeyHintLook Look;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismShape> Background;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> KeyText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismShape> HoldFill;

	/** Shows the key's icon, for keys that have one. Without this widget the text shows. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismIcon> KeyIcon;

	/** Holds the chips of a combo's Ctrl, Shift and Alt. Without this widget a combo is one text on the chip. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> Modifiers;

private:
	UFUNCTION()
	void HandleMappingsRebuilt();

	void HandleInputMethodChanged(ECommonInputType InputType);

	FKey DisplayedKey;
	float HoldProgress = 0.f;
	FDelegateHandle InputMethodChangedHandle;
	FPrismThemeBinding ThemeBinding;
};
