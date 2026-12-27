#include "Slate/SPrismSliderFrame.h"

#include "Framework/Application/SlateApplication.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Layout/ArrangedChildren.h"
#include "Slate/SPrismSlider.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Text/STextBlock.h"

SPrismSliderFrame::SPrismSliderFrame()
	: Children(this)
{
}

void SPrismSliderFrame::Construct(const FArguments& InArgs)
{
	Slider = InArgs._Slider;
	OnGetEditText = InArgs._OnGetEditText;
	OnTextCommitted = InArgs._OnTextCommitted;
	SetCanTick(false);

	SAssignNew(Label, STextBlock)
		.Visibility(EVisibility::Collapsed);
	SAssignNew(Editor, SEditableText)
		.Visibility(EVisibility::Collapsed)
		.SelectAllTextWhenFocused(true)
		// Focus goes back to the slider on Enter; clearing it would also end the edit a second time.
		.ClearKeyboardFocusOnCommit(false)
		.RevertTextOnEscape(false)
		.OnIsTypedCharValid_Static(&SPrismSliderFrame::IsTypedCharValid)
		.OnTextCommitted(this, &SPrismSliderFrame::HandleTextCommitted)
		.OnKeyDownHandler(this, &SPrismSliderFrame::HandleEditorKeyDown);

	if (Slider.IsValid())
	{
		Children.Add(Slider.ToSharedRef());
	}
	Children.Add(Label.ToSharedRef());
	Children.Add(Editor.ToSharedRef());
	UpdateTextWidgets();
}

bool SPrismSliderFrame::HasValue() const
{
	return ValueLayout.Position != EPrismSliderValuePosition::None;
}

bool SPrismSliderFrame::FollowsThumb() const
{
	return ValueLayout.Position == EPrismSliderValuePosition::AboveThumb || ValueLayout.Position == EPrismSliderValuePosition::InsideThumb;
}

void SPrismSliderFrame::SetValueLayout(const FPrismSliderValueLayout& InLayout)
{
	if (ValueLayout == InLayout)
	{
		return;
	}
	ValueLayout = InLayout;
	if (!HasValue() && bEditing)
	{
		EndEditInternal(/*bKeep*/ false, /*bFocusSlider*/ true);
	}
	UpdateTextWidgets();
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SPrismSliderFrame::SetValueText(const FText& InText)
{
	Label->SetText(InText);
	if (FollowsThumb())
	{
		// The thumb moved: the text that rides on it has to be placed again.
		Invalidate(EInvalidateWidgetReason::Layout);
	}
}

void SPrismSliderFrame::SetTextStyle(const FSlateFontInfo& InFont, const FLinearColor& InColor)
{
	Label->SetFont(InFont);
	Label->SetColorAndOpacity(InColor);
	Editor->SetFont(InFont);
	Editor->SetColorAndOpacity(InColor);
}

void SPrismSliderFrame::SetEditBoxShape(const FPrismShapeDesc& InShape)
{
	if (EditBoxPainter.SetShape(InShape))
	{
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismSliderFrame::SetTextEntryAllowed(bool bInAllowed)
{
	bTextEntryAllowed = bInAllowed;
	if (!bTextEntryAllowed && bEditing)
	{
		EndEditInternal(/*bKeep*/ false, /*bFocusSlider*/ true);
	}
}

void SPrismSliderFrame::UpdateTextWidgets()
{
	// Text beside the slider hugs it; text on or over the thumb is centred on it.
	ETextJustify::Type Justify = ETextJustify::Center;
	if (ValueLayout.Position == EPrismSliderValuePosition::Left)
	{
		Justify = ETextJustify::Right;
	}
	else if (ValueLayout.Position == EPrismSliderValuePosition::Right)
	{
		Justify = ETextJustify::Left;
	}
	Label->SetJustification(Justify);
	Editor->SetJustification(Justify);

	// A value on the thumb lets presses through, so the thumb can still be dragged.
	const EVisibility LabelVisibility = ValueLayout.Position == EPrismSliderValuePosition::InsideThumb ? EVisibility::HitTestInvisible : EVisibility::Visible;
	Label->SetVisibility(HasValue() && !bEditing ? LabelVisibility : EVisibility::Collapsed);
	Editor->SetVisibility(bEditing ? EVisibility::Visible : EVisibility::Collapsed);
}

bool SPrismSliderFrame::IsTypedCharValid(TCHAR Character)
{
	// Digits, a sign, and either decimal separator, whatever the culture writes.
	return FChar::IsDigit(Character) || Character == TEXT('-') || Character == TEXT('+') || Character == TEXT('.') || Character == TEXT(',')
		|| Character == FInternationalization::Get().GetCurrentCulture()->GetDecimalNumberFormattingRules().DecimalSeparatorCharacter;
}

bool SPrismSliderFrame::BeginEdit(int32 UserIndex, EFocusCause ReturnCause)
{
	if (!bTextEntryAllowed || bEditing || !HasValue() || !IsEnabled())
	{
		return false;
	}
	bEditing = true;
	EditUserIndex = UserIndex;
	EditReturnCause = ReturnCause;
	Editor->SetText(FText::FromString(OnGetEditText.IsBound() ? OnGetEditText.Execute() : FString()));
	UpdateTextWidgets();
	Invalidate(EInvalidateWidgetReason::Layout);
	FSlateApplication::Get().SetUserFocus(UserIndex, Editor, EFocusCause::SetDirectly);
	return true;
}

void SPrismSliderFrame::EndEdit(bool bKeep)
{
	EndEditInternal(bKeep, /*bFocusSlider*/ true);
}

void SPrismSliderFrame::EndEditInternal(bool bKeep, bool bFocusSlider)
{
	if (!bEditing)
	{
		return;
	}
	// First, so the focus change below, which commits the editor again, finds the edit over.
	bEditing = false;
	const FString Text = Editor->GetText().ToString();
	UpdateTextWidgets();
	Invalidate(EInvalidateWidgetReason::Layout);
	if (bFocusSlider && Slider.IsValid())
	{
		FSlateApplication::Get().SetUserFocus(EditUserIndex, Slider, EditReturnCause);
	}
	if (bKeep)
	{
		OnTextCommitted.ExecuteIfBound(Text);
	}
}

void SPrismSliderFrame::HandleTextCommitted(const FText& Text, ETextCommit::Type CommitType)
{
	switch (CommitType)
	{
	case ETextCommit::OnEnter:
		EndEditInternal(/*bKeep*/ true, /*bFocusSlider*/ true);
		break;
	case ETextCommit::OnCleared:
		EndEditInternal(/*bKeep*/ false, /*bFocusSlider*/ true);
		break;
	default:
		// Focus went elsewhere: keep what was typed and leave focus where the user put it.
		EndEditInternal(/*bKeep*/ true, /*bFocusSlider*/ false);
		break;
	}
}

FReply SPrismSliderFrame::HandleEditorKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	// Before the text box: it would spend the first Escape on clearing the selection. Taken here, Escape also never
	// reaches the screen's Back.
	if (KeyEvent.GetKey() == EKeys::Escape)
	{
		EndEditInternal(/*bKeep*/ false, /*bFocusSlider*/ true);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

void SPrismSliderFrame::ComputeRects(FVector2f FrameSize, FVector2f& OutSliderPosition, FVector2f& OutSliderSize, FVector2f& OutValuePosition) const
{
	const FVector2f Value = ValueLayout.Size;
	const float Gap = ValueLayout.Gap;
	const bool bVertical = Slider.IsValid() && Slider->GetLayout().Orientation == Orient_Vertical;
	const float Beside = Value.X + Gap;

	OutSliderPosition = FVector2f::ZeroVector;
	OutSliderSize = FrameSize;
	OutValuePosition = FVector2f::ZeroVector;
	switch (ValueLayout.Position)
	{
	case EPrismSliderValuePosition::Left:
		OutValuePosition = FVector2f(0.f, (FrameSize.Y - Value.Y) * 0.5f);
		OutSliderPosition = FVector2f(Beside, 0.f);
		OutSliderSize = FVector2f(FrameSize.X - Beside, FrameSize.Y);
		break;
	case EPrismSliderValuePosition::Right:
		OutSliderSize = FVector2f(FrameSize.X - Beside, FrameSize.Y);
		OutValuePosition = FVector2f(FrameSize.X - Value.X, (FrameSize.Y - Value.Y) * 0.5f);
		break;
	case EPrismSliderValuePosition::AboveThumb:
		if (bVertical)
		{
			OutSliderSize = FVector2f(FrameSize.X - Beside, FrameSize.Y);
		}
		else
		{
			OutSliderPosition = FVector2f(0.f, Value.Y + Gap);
			OutSliderSize = FVector2f(FrameSize.X, FrameSize.Y - Value.Y - Gap);
		}
		break;
	default:
		break;
	}
	OutSliderSize = FVector2f(FMath::Max(OutSliderSize.X, 0.f), FMath::Max(OutSliderSize.Y, 0.f));

	if (FollowsThumb() && Slider.IsValid())
	{
		const FVector2f Thumb = OutSliderPosition + SPrismSlider::ThumbCenterFromValue(Slider->GetLayout(), OutSliderSize, Slider->GetValue());
		if (ValueLayout.Position == EPrismSliderValuePosition::InsideThumb)
		{
			OutValuePosition = Thumb - Value * 0.5f;
		}
		else if (bVertical)
		{
			// Beside the thumb, kept inside the frame at the ends of the range.
			OutValuePosition = FVector2f(FrameSize.X - Value.X, FMath::Clamp(Thumb.Y - Value.Y * 0.5f, 0.f, FMath::Max(FrameSize.Y - Value.Y, 0.f)));
		}
		else
		{
			OutValuePosition = FVector2f(FMath::Clamp(Thumb.X - Value.X * 0.5f, 0.f, FMath::Max(FrameSize.X - Value.X, 0.f)), 0.f);
		}
	}
}

FVector2D SPrismSliderFrame::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	const FVector2f SliderSize = Slider.IsValid() ? FVector2f(Slider->GetDesiredSize()) : FVector2f::ZeroVector;
	const FVector2f Value = ValueLayout.Size;
	const float Gap = ValueLayout.Gap;
	const bool bVertical = Slider.IsValid() && Slider->GetLayout().Orientation == Orient_Vertical;
	switch (ValueLayout.Position)
	{
	case EPrismSliderValuePosition::Left:
	case EPrismSliderValuePosition::Right:
		return FVector2D(SliderSize.X + Gap + Value.X, FMath::Max(SliderSize.Y, Value.Y));
	case EPrismSliderValuePosition::AboveThumb:
		return bVertical ? FVector2D(SliderSize.X + Gap + Value.X, SliderSize.Y) : FVector2D(FMath::Max(SliderSize.X, Value.X), SliderSize.Y + Gap + Value.Y);
	default:
		return FVector2D(SliderSize);
	}
}

void SPrismSliderFrame::OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const
{
	FVector2f SliderPosition, SliderSize, ValuePosition;
	ComputeRects(AllottedGeometry.GetLocalSize(), SliderPosition, SliderSize, ValuePosition);
	if (Slider.IsValid() && ArrangedChildren.Accepts(Slider->GetVisibility()))
	{
		ArrangedChildren.AddWidget(Slider->GetVisibility(), AllottedGeometry.MakeChild(Slider.ToSharedRef(), SliderSize, FSlateLayoutTransform(SliderPosition)));
	}
	for (const TSharedPtr<SWidget>& Text : { StaticCastSharedPtr<SWidget>(Label), StaticCastSharedPtr<SWidget>(Editor) })
	{
		const EVisibility Visibility = Text->GetVisibility();
		if (ArrangedChildren.Accepts(Visibility))
		{
			ArrangedChildren.AddWidget(Visibility, AllottedGeometry.MakeChild(Text.ToSharedRef(), ValueLayout.Size, FSlateLayoutTransform(ValuePosition)));
		}
	}
}

int32 SPrismSliderFrame::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	FArrangedChildren Arranged(EVisibility::Visible);
	ArrangeChildren(AllottedGeometry, Arranged);
	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const FPaintArgs NewArgs = Args.WithNewParent(this);

	int32 MaxLayer = LayerId;
	for (int32 Index = 0; Index < Arranged.Num(); ++Index)
	{
		const FArrangedWidget& Child = Arranged[Index];
		if (Child.Widget == Editor)
		{
			// The edit box goes over the slider (a thumb, for a value on it) and under the text.
			const FMargin& Padding = ValueLayout.EditPadding;
			const FVector2f BoxSize = ValueLayout.Size + FVector2f(Padding.Left + Padding.Right, Padding.Top + Padding.Bottom);
			const FGeometry BoxGeometry = Child.Geometry.MakeChild(BoxSize, FSlateLayoutTransform(FVector2f(-Padding.Left, -Padding.Top)));
			MaxLayer = EditBoxPainter.Paint(OutDrawElements, MaxLayer + 1, BoxGeometry, InWidgetStyle.GetColorAndOpacityTint(), ESlateDrawEffect::None);
		}
		MaxLayer = FMath::Max(MaxLayer, Child.Widget->Paint(NewArgs, Child.Geometry, MyCullingRect, OutDrawElements, MaxLayer + 1, InWidgetStyle, bEnabled));
	}
	return MaxLayer;
}

FReply SPrismSliderFrame::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// The slider takes presses on itself, and a value on the thumb lets them through to it: what comes here is a press
	// on the value or on the gap beside it.
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	FVector2f SliderPosition, SliderSize, ValuePosition;
	ComputeRects(MyGeometry.GetLocalSize(), SliderPosition, SliderSize, ValuePosition);
	const FVector2f Local = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	const bool bOnValue = Local.X >= ValuePosition.X && Local.Y >= ValuePosition.Y
		&& Local.X <= ValuePosition.X + ValueLayout.Size.X && Local.Y <= ValuePosition.Y + ValueLayout.Size.Y;
	if (bOnValue && BeginEdit(MouseEvent.GetUserIndex(), EFocusCause::Mouse))
	{
		return FReply::Handled().SetUserFocus(Editor.ToSharedRef(), EFocusCause::Mouse);
	}
	return FReply::Unhandled();
}

FReply SPrismSliderFrame::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	FReply Reply = FReply::Handled();
	if (Slider.IsValid() && InFocusEvent.GetCause() != EFocusCause::Cleared)
	{
		Reply.SetUserFocus(Slider.ToSharedRef(), InFocusEvent.GetCause());
	}
	return Reply;
}

bool SPrismSliderFrame::HasKeyboardFocus() const
{
	// Focus is forwarded to the slider, or is in the value being typed: those are the widgets to ask.
	return SPanel::HasKeyboardFocus() || (Slider.IsValid() && Slider->HasKeyboardFocus()) || (bEditing && Editor->HasKeyboardFocus());
}
