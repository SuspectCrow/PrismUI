#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismTextInputStyle.h"
#include "Types/SlateEnums.h"
#include "PrismTextInput.generated.h"

class SPrismTextInput;
class UPrismTheme;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismTextInputChangedEvent, const FText&, Text);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPrismTextInputCommittedEvent, const FText&, Text, ETextCommit::Type, CommitMethod);

/**
 * A text input with a frame drawn by the Prism shape renderer.
 *
 * What it adds to the engine's Editable Text Box: the text can be placed vertically in a frame taller than a line,
 * the hint has a font and colour of its own, caret and selection colours are plain properties, and the frame reacts
 * to hover, focus, error and disabled with the same looks and animation as every other Prism control. A leading icon
 * and a clear button make a search field; Multi Line makes a text area.
 *
 * Editing itself (typing, selection, clipboard, IME, virtual keyboard) is the engine's and behaves as it does there.
 */
UCLASS(meta = (DisplayName = "Prism Text Input"))
class PRISMUI_API UPrismTextInput : public UWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismTextInput(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Text Input")
	FText GetText() const;

	/** Sets the text from code. On Text Changed is for edits by the user and does not fire. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text Input")
	void SetText(FText InText);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text Input")
	void SetHintText(FText InHintText);

	/** Turns the error look on or off and sets the message under the frame (empty shows the look alone). */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text Input")
	void SetError(bool bInHasError, FText InMessage);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Text Input")
	bool HasError() const { return bHasError; }

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text Input")
	void SetIsPassword(bool bInIsPassword);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text Input")
	void SetIsReadOnly(bool bInIsReadOnly);

	/** Longest text accepted, in characters. 0 is no limit. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text Input")
	void SetMaxLength(int32 InMaxLength);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text Input")
	void SetShowClearButton(bool bInShow);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text Input")
	void SetStyle(UPrismTextInputStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text Input")
	void SetLook(const FPrismTextInputLook& InLook);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	/** The states the frame currently shows. */
	EPrismWidgetState GetStateFlags() const;
	const FPrismTextInputLook& GetEffectiveLook() const;
	TSharedPtr<SPrismTextInput> GetSlateTextInput() const { return MyInput; }

	/** The user edited the text: typing, pasting, or the clear button. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Text Input")
	FPrismTextInputChangedEvent OnTextChanged;

	/** The user pressed Enter or the input lost focus. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Text Input")
	FPrismTextInputCommittedEvent OnTextCommitted;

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

	/** Resolves fonts, colours and measurements with the current theme and hands them to Slate. */
	void ApplyLook();

	/** Resolves the frame for the current states. bAnimate plays the look's transition. */
	void ApplyFrame(bool bAnimate);

	/** Stores a text and tells the bindings when it is a different one. */
	void StoreText(const FText& InText);

	void HandleSlateTextChanged(const FText& InText);
	void HandleSlateTextCommitted(const FText& InText, ETextCommit::Type CommitMethod);
	void HandleInteractionChanged();

	/** The text in the input. A view model can bind to it both ways: it changes with every key the user types. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, FieldNotify, Getter, Setter, BlueprintGetter = "GetText", BlueprintSetter = "SetText", Category = "Content")
	FText Text;

	/** Shown while the input is empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Content")
	FText HintText;

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismTextInputStyle> Style;

	/** This widget's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismTextInputLook Look;

	/** An icon before the text, tinted with the look's icon colour. A magnifier here makes a search field. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FSlateBrush LeadingIcon;

	/** A small cross at the end that empties the input. Shown only while there is text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bShowClearButton = false;

	/** Several lines with wrapping, like a text area. Enter then adds a line instead of committing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bMultiLine = false;

	/** Shows dots instead of characters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior", meta = (EditCondition = "!bMultiLine"))
	bool bIsPassword = false;

	/** The text can be selected and copied but not changed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bIsReadOnly = false;

	/** Longest text accepted, in characters. 0 is no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior", meta = (ClampMin = "0"))
	int32 MaxLength = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	TEnumAsByte<ETextJustify::Type> Justification = ETextJustify::Left;

	/** Where the text sits when the input is taller than the text, for example in a Fill slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	TEnumAsByte<EVerticalAlignment> TextVerticalAlignment = VAlign_Center;

	/** Size limits of the frame, so no Size Box is needed around the input. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	FPrismSizeConstraints Size;

	/** Shows the error look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Validation")
	bool bHasError = false;

	/** Shown under the frame while the input has an error. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Validation", meta = (EditCondition = "bHasError"))
	FText ErrorMessage;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	TSharedPtr<SPrismTextInput> MyInput;
	FPrismThemeBinding ThemeBinding;
};
