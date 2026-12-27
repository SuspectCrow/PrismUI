#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Layout/Children.h"
#include "Rendering/PrismShapePainter.h"
#include "Widgets/SPanel.h"

class SEditableText;
class SPrismSlider;
class STextBlock;

DECLARE_DELEGATE_RetVal(FString, FOnPrismSliderGetEditText);
DECLARE_DELEGATE_OneParam(FOnPrismSliderTextCommitted, const FString&);

/** Where a slider's value text goes and how much room it takes, resolved to plain values. */
struct FPrismSliderValueLayout
{
	EPrismSliderValuePosition Position = EPrismSliderValuePosition::None;
	/** Between the value and the slider. */
	float Gap = 8.f;
	/** Room for the widest value the range can show, so the slider does not move as the digits change. */
	FVector2f Size = FVector2f::ZeroVector;
	/** How far the edit box reaches past the value's room on each side. */
	FMargin EditPadding = FMargin(0.f);

	bool operator==(const FPrismSliderValueLayout& Other) const
	{
		return Position == Other.Position && Gap == Other.Gap && Size == Other.Size && EditPadding == Other.EditPadding;
	}
};

/**
 * A Prism Slider with its value text: the slider, the text beside it or on its thumb, and the box the value is typed
 * into when text entry is on.
 *
 * Text entry starts with Enter while the slider has focus (the owner asks for it) or with a click on the value. Enter
 * keeps what was typed and gives focus back to the slider, Escape drops it, and moving focus elsewhere keeps it.
 */
class SPrismSliderFrame : public SPanel
{
public:
	SLATE_BEGIN_ARGS(SPrismSliderFrame)
	{
	}
		SLATE_ARGUMENT(TSharedPtr<SPrismSlider>, Slider)
		/** The text to start typing from: the value, without the format around it. */
		SLATE_EVENT(FOnPrismSliderGetEditText, OnGetEditText)
		/** What was typed, when it is kept. */
		SLATE_EVENT(FOnPrismSliderTextCommitted, OnTextCommitted)
	SLATE_END_ARGS()

	SPrismSliderFrame();
	void Construct(const FArguments& InArgs);

	void SetValueLayout(const FPrismSliderValueLayout& InLayout);
	const FPrismSliderValueLayout& GetValueLayout() const { return ValueLayout; }
	void SetValueText(const FText& InText);
	void SetTextStyle(const FSlateFontInfo& InFont, const FLinearColor& InColor);
	void SetEditBoxShape(const FPrismShapeDesc& InShape);
	void SetTextEntryAllowed(bool bInAllowed);

	/**
	 * Starts typing for that user. False when text entry is off, there is no value text, or it is already going.
	 * ReturnCause is the focus cause the slider gets back when typing ends: Mouse when it began with a click, so the
	 * focus ring stays hidden; Navigation when it began from the keyboard, so the ring shows where focus is.
	 */
	bool BeginEdit(int32 UserIndex, EFocusCause ReturnCause);
	/** Ends typing; bKeep hands the text to the owner. Focus goes back to the slider. */
	void EndEdit(bool bKeep);
	bool IsEditing() const { return bEditing; }

	/** Where the slider and the value go in a frame of that size (local space). */
	void ComputeRects(FVector2f FrameSize, FVector2f& OutSliderPosition, FVector2f& OutSliderSize, FVector2f& OutValuePosition) const;

	/** For tests and tools. */
	TSharedPtr<STextBlock> GetLabel() const { return Label; }
	TSharedPtr<SEditableText> GetEditor() const { return Editor; }
	static bool IsTypedCharValid(TCHAR Character);

	//~ SWidget
	virtual void OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const override;
	virtual FChildren* GetChildren() override { return &Children; }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	/** Focus given to the frame (UMG and CommonUI give it to the widget's root) goes on to the slider. */
	virtual bool SupportsKeyboardFocus() const override { return Slider.IsValid(); }
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual bool HasKeyboardFocus() const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	bool HasValue() const;
	/** The value sits on the thumb and moves with it. */
	bool FollowsThumb() const;
	void UpdateTextWidgets();
	void EndEditInternal(bool bKeep, bool bFocusSlider);
	void HandleTextCommitted(const FText& Text, ETextCommit::Type CommitType);
	FReply HandleEditorKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent);

	TSlotlessChildren<SWidget> Children;
	TSharedPtr<SPrismSlider> Slider;
	TSharedPtr<STextBlock> Label;
	TSharedPtr<SEditableText> Editor;
	FPrismShapePainter EditBoxPainter;

	FPrismSliderValueLayout ValueLayout;
	bool bTextEntryAllowed = false;
	bool bEditing = false;
	int32 EditUserIndex = 0;
	EFocusCause EditReturnCause = EFocusCause::SetDirectly;

	FOnPrismSliderGetEditText OnGetEditText;
	FOnPrismSliderTextCommitted OnTextCommitted;
};
