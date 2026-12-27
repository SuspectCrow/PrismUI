#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismSlider.generated.h"

class SPrismSlider;
class SPrismSliderFrame;
class UInputAction;
class UPrismTheme;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismSliderValueChangedEvent, float, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPrismSliderDragEvent);

/** The design of a slider: a track, the filled part of it, and a thumb with looks per state. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismSliderLook
{
	GENERATED_BODY()

	FPrismSliderLook();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slider")
	FPrismShapeAppearance Track;

	/** The part of the track between the start of the range and the thumb. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slider")
	FPrismShapeAppearance Fill;

	/** The fill of a disabled slider. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slider")
	FPrismShapeAppearance DisabledFill;

	/**
	 * Shows that the value is not the slider's Default Value: the fill becomes Changed Fill and the thumb takes its Selected
	 * state. For a settings screen, where the player looks for what they changed. A slider without a Step Size also stops at
	 * its Default Value when it is dragged or stepped past it, so the player can find it again.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slider")
	bool bShowChanged = false;

	/** The fill while the value is not the Default Value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slider", meta = (EditCondition = "bShowChanged", EditConditionHides))
	FPrismShapeAppearance ChangedFill;

	/**
	 * The thumb. Hovered, Pressed (while dragging), Focused and Disabled are the states it shows, and with Show Changed also
	 * Selected: the value is not the Default Value.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slider")
	FPrismInteractiveLook Thumb;

	/** Size of the track across the slider. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slider")
	FPrismScalar TrackThickness = FPrismScalar(4.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slider")
	FVector2D ThumbSize = FVector2D(16.0, 16.0);

	/** Where the value is shown. Its wording (decimals, format) is set on each slider, under Value Text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value Text")
	EPrismSliderValuePosition ValuePosition = EPrismSliderValuePosition::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName ValueTypography = TEXT("Body.Medium");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value Text")
	FPrismColor ValueColor = FPrismColor(FName(TEXT("Text.Primary")));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value Text")
	FPrismColor ValueDisabledColor = FPrismColor(FName(TEXT("Text.Disabled")));

	/** Between the value and the slider (or the thumb, Above Thumb). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value Text")
	FPrismScalar ValueGap = FPrismScalar(FName(TEXT("Spacing.2")), 8.f);

	/** Drawn behind the value while it is being typed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value Text")
	FPrismShapeAppearance ValueEditBox;

	/** How far the edit box reaches past the value on each side. It takes no room from the layout. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value Text")
	FPrismPadding ValueEditPadding = FPrismPadding(4.f);

	/**
	 * The player moves the value by a step (a slider without steps: by its Key Step), at most about 20 times a second.
	 * None is silent, for a volume slider that plays a sound of its own.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName StepSound = TEXT("Sound.Tick");

	/** The pointer moves onto the slider, or keys or a gamepad move focus to it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName HoverSound = TEXT("Sound.Hover");
};

UCLASS(BlueprintType)
class PRISMUI_API UPrismSliderStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismSliderLook Look;
};

/**
 * A slider with an independent track, fill and thumb.
 *
 * The value runs from Min Value to Max Value, optionally in steps. It is moved by dragging, by clicking on the track,
 * with the arrow keys and with the gamepad's directions. A Reset Action puts it back to Default Value.
 *
 * Accept (the gamepad's, or Enter) switches the value keys off and on: with them off, left and right navigate past the
 * slider. Focus arrives with them on. CommonUI sends the gamepad's accept as a click on the slider's centre; the
 * slider takes that click as accept, so the value does not jump to the middle.
 *
 * The look's Value Position shows the value. With Allow Text Entry on, Enter (instead of accept) or a click on the
 * value lets the user type it: Enter keeps it, Escape drops it, moving focus away keeps it. The gamepad does not type.
 */
UCLASS(meta = (DisplayName = "Prism Slider"))
class PRISMUI_API UPrismSlider : public UWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismSlider(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Slider")
	float GetValue() const { return Value; }

	/** Sets the value from code, clamped to the range and snapped to the step. On Value Changed does not fire. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Slider")
	void SetValue(float InValue);

	/** The value as a share of the range, 0 to 1. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Slider")
	float GetNormalizedValue() const;

	/** The value as the slider shows it: times Value Multiplier, with Value Decimals, inside Value Format. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Slider")
	FText GetValueText() const;

	/** Puts the value back to Default Value, as the user would: On Value Changed fires when the value changes. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Slider")
	void ResetToDefault();

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Slider")
	void SetRange(float InMinValue, float InMaxValue);

	/** The distance between allowed values. 0 allows every value. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Slider")
	void SetStepSize(float InStepSize);

	/** The value Reset To Default and the Reset Action go back to. The value itself stays as it is. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Slider")
	void SetDefaultValue(float InDefaultValue);

	/** Whether the value is another one than Default Value. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Slider")
	bool IsChangedFromDefault() const;

	/** How the value is written: shown number = value x Multiplier, with these decimals, inside Format ("{Value}%"). */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Slider")
	void SetValueTextFormat(const FText& Format, float Multiplier = 1.f, int32 Decimals = 2);

	/** Sets Back Ends Adjusting. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Slider")
	void SetBackEndsAdjusting(bool bInBackEndsAdjusting);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Slider")
	void SetStyle(UPrismSliderStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Slider")
	void SetLook(const FPrismSliderLook& InLook);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	/** The states the thumb currently shows. */
	EPrismWidgetState GetStateFlags() const;
	const FPrismSliderLook& GetEffectiveLook() const;
	TSharedPtr<SPrismSlider> GetSlateSlider() const { return MySlider; }
	TSharedPtr<SPrismSliderFrame> GetSlateFrame() const { return MyFrame; }

	/** The user moved the value: a drag, a click on the track, a key or the gamepad. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Slider")
	FPrismSliderValueChangedEvent OnValueChanged;

	/** The user pressed the slider. Apply expensive changes on Drag Ended instead of on every value. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Slider")
	FPrismSliderDragEvent OnDragStarted;

	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Slider")
	FPrismSliderDragEvent OnDragEnded;

	//~ UWidget
	virtual void SetIsEnabled(bool bInIsEnabled) override;
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ IPrismThemedWidget
	virtual UPrismTheme* GetThemeOverride() const override { return ThemeOverride; }
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Resolves track, fill and measurements with the current theme and hands them to Slate. */
	void ApplyLook();

	/** The track's filled part: disabled, changed from the default, or plain. */
	void ApplyFill();

	/** Shows whether the value is the default one, when the look does and it is not on the screen already. */
	void RefreshChanged();
	/** Lets the player find the default again on a slider that shows whether it has it. */
	void ApplyNotch();

	/** Resolves the thumb for the current states. bAnimate plays the look's transition. */
	void ApplyThumb(bool bAnimate);

	/** Pushes range, step and a value to Slate, which works from 0 to 1, and stores the value as Slate took it. */
	void PushValue(float InValue);

	/** Stores and shows a value, and tells the bindings when it is a different one. */
	void StoreValue(float InValue);

	/** Resolves the value text's look and the room the widest value needs, and hands them to Slate. */
	void ApplyValueText();

	/** A value times the multiplier, with the decimals: what the user reads and types, without the format around it. */
	FText FormatNumber(float InValue) const;
	FText FormatValue(float InValue) const;
	FString HandleGetEditText() const;
	void HandleValueTextCommitted(const FString& Text);

	void HandleSlateValueChanged(float InNormalizedValue);
	bool HandleIsAcceptPress() const;
	bool HandleOwnerKeyDown(const FKeyEvent& InKeyEvent);
	void HandleDragStarted();
	void HandleDragEnded();
	void HandleInteractionChanged();

	/** Plays the look's step sound when the value has gone a step further than where it last sounded. */
	void PlayStepSound();

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismSliderStyle> Style;

	/** This widget's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismSliderLook Look;

	/** Between Min Value and Max Value. A view model can bind to it both ways. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, FieldNotify, Getter, Setter, BlueprintGetter = "GetValue", BlueprintSetter = "SetValue", Category = "Value")
	float Value = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value")
	float MinValue = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value")
	float MaxValue = 1.f;

	/** The distance between allowed values. 0 allows every value. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value", meta = (ClampMin = "0"))
	float StepSize = 0.f;

	/** The value Reset To Default and the Reset Action go back to, and the one Show Changed compares with. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value")
	float DefaultValue = 0.f;

	/**
	 * While the slider has focus, this action puts the value back to Default Value; for example the gamepad's left
	 * face button. Its keys are the ones the player's Enhanced Input mapping contexts give it. Empty: no reset key.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value")
	TObjectPtr<UInputAction> ResetAction;

	/** How far one key or gamepad press moves a slider that has no step, as a share of the range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value", AdvancedDisplay, meta = (ClampMin = "0.001", ClampMax = "1"))
	float KeyStep = 0.05f;

	/**
	 * Back (Escape, the gamepad's right face button) first switches the value keys off, so left and right can move on to
	 * a widget beside the slider, and reaches the screen on the next press. Turn it off where nothing is beside the
	 * slider, as in a column of settings: the screen then gets Back at once.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value", AdvancedDisplay)
	bool bBackEndsAdjusting = true;

	/** Lets the user type the value: Enter while the slider has focus, or a click on the value. Needs a Value Position. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value Text")
	bool bAllowTextEntry = false;

	/** Digits after the decimal point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value Text", meta = (ClampMin = "0", ClampMax = "6"))
	int32 ValueDecimals = 2;

	/** Shown value = value x this: 100 shows a 0..1 slider as 0..100. Typed values are divided back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value Text", meta = (UIMin = "0.001"))
	float ValueMultiplier = 1.f;

	/** The text around the number, which stands in as {Value}: "{Value}%", "{Value} dB". Empty shows the number alone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value Text")
	FText ValueFormat = INVTEXT("{Value}");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	TEnumAsByte<EOrientation> Orientation = Orient_Horizontal;

	/** The length the slider asks for along its axis. A Fill slot stretches it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "0"))
	float Length = 200.f;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	/** The value, 0 to 1, the next step's sound is measured from, and when the last one played. */
	float SoundedValue = 0.f;
	double LastStepSoundTime = 0.0;
	/** Whether the slider is drawn as changed from its default. */
	bool bShownChanged = false;
	/** Whether the pointer or visible focus is on the slider, to hear it arrive. */
	bool bPointedAt = false;

	TSharedPtr<SPrismSlider> MySlider;
	TSharedPtr<SPrismSliderFrame> MyFrame;
	FPrismThemeBinding ThemeBinding;
};
