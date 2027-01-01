#include "Slate/SPrismTextInput.h"

#include "Brushes/SlateColorBrush.h"
#include "Layout/WidgetPath.h"
#include "Slate/SPrismShape.h"
#include "Styling/CoreStyle.h"
#include "Styling/StyleDefaults.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/SMultiLineEditableText.h"
#include "Widgets/Text/STextBlock.h"

namespace PrismTextInputPrivate
{
	/** The multiplication sign: a cross that every Latin font has, so the clear button needs no icon asset. */
	const TCHAR* const ClearGlyphText = TEXT("\xD7");

	FText ClampLength(const FText& InText, int32 MaxLength)
	{
		if (MaxLength > 0)
		{
			const FString& String = InText.ToString();
			if (String.Len() > MaxLength)
			{
				return FText::FromString(String.Left(MaxLength));
			}
		}
		return InText;
	}
}

void SPrismTextInput::Construct(const FArguments& InArgs)
{
	OnTextChanged = InArgs._OnTextChanged;
	OnTextCommitted = InArgs._OnTextCommitted;
	OnInteractionChanged = InArgs._OnInteractionChanged;

	EditableStyle = FCoreStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText");
	// A plain box, so the selection is exactly the selection colour.
	EditableStyle.HighlightShape = FSlateColorBrush(FLinearColor::White);

	TSharedPtr<SWidget> Editable;
	if (InArgs._MultiLine)
	{
		Editable = SAssignNew(MultiLineText, SMultiLineEditableText)
			.TextStyle(&EditableStyle)
			.AutoWrapText(true)
			.OnTextChanged(this, &SPrismTextInput::HandleTextChanged)
			.OnTextCommitted(this, &SPrismTextInput::HandleTextCommitted);
	}
	else
	{
		Editable = SAssignNew(SingleLineText, SEditableText)
			.OnTextChanged(this, &SPrismTextInput::HandleTextChanged)
			.OnTextCommitted(this, &SPrismTextInput::HandleTextCommitted);
	}

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			SAssignNew(Frame, SPrismShape)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SAssignNew(LeadingIconBox, SBox)
					.Visibility(EVisibility::Collapsed)
					[
						SAssignNew(LeadingIconImage, SImage)
						.Image(&LeadingIcon)
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				[
					// No image: this border only places the text vertically and hands the caret its colour
					// (the engine draws the caret in the foreground colour).
					SAssignNew(TextArea, SBorder)
					.BorderImage(FStyleDefaults::GetNoBrush())
					.Padding(FMargin(0.f))
					.VAlign(VAlign_Center)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							SAssignNew(HintBlock, STextBlock)
							.Visibility(EVisibility::Collapsed)
						]
						+ SOverlay::Slot()
						[
							Editable.ToSharedRef()
						]
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SAssignNew(ClearButtonBox, SBox)
					.Visibility(EVisibility::Collapsed)
					[
						SNew(SButton)
						.ButtonStyle(FCoreStyle::Get(), "NoBorder")
						.ContentPadding(FMargin(0.f))
						// Keyboard and gamepad stay in the text; the button is for the pointer.
						.IsFocusable(false)
						.OnClicked(this, &SPrismTextInput::HandleClearClicked)
						[
							SAssignNew(ClearGlyph, STextBlock)
							.Text(FText::FromString(PrismTextInputPrivate::ClearGlyphText))
						]
					]
				]
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SAssignNew(ErrorBlock, STextBlock)
			.Visibility(EVisibility::Collapsed)
			.AutoWrapText(true)
		]
	];

	SetVisuals(Visuals);
}

TSharedPtr<SWidget> SPrismTextInput::GetEditableWidget() const
{
	if (MultiLineText.IsValid())
	{
		return MultiLineText;
	}
	return SingleLineText;
}

FText SPrismTextInput::GetText() const
{
	return MultiLineText.IsValid() ? MultiLineText->GetText() : SingleLineText->GetText();
}

void SPrismTextInput::SetText(const FText& InText)
{
	const FText Accepted = PrismTextInputPrivate::ClampLength(InText, MaxLength);
	{
		// Setting the text from code is not the user typing: OnTextChanged stays quiet.
		TGuardValue<bool> Guard(bSettingText, true);
		if (MultiLineText.IsValid())
		{
			MultiLineText->SetText(Accepted);
		}
		else
		{
			SingleLineText->SetText(Accepted);
		}
	}
	bHasText = !Accepted.IsEmpty();
	UpdateAdornments();
}

void SPrismTextInput::SetHintText(const FText& InHintText)
{
	bHasHint = !InHintText.IsEmpty();
	HintBlock->SetText(InHintText);
	UpdateAdornments();
}

void SPrismTextInput::SetVisuals(const FPrismTextInputVisuals& InVisuals)
{
	Visuals = InVisuals;

	ApplyEditableStyle();
	TextArea->SetForegroundColor(FSlateColor(Visuals.CaretColor));

	HintBlock->SetFont(Visuals.HintFont);
	HintBlock->SetColorAndOpacity(FSlateColor(Visuals.HintColor));

	const bool bPaddedIcons = Visuals.IconSpacing > 0.f;
	// The space after the icon is inside the box: without it in the width, it would squeeze the icon.
	LeadingIconBox->SetWidthOverride(Visuals.IconSize + (bPaddedIcons ? Visuals.IconSpacing : 0.f));
	LeadingIconBox->SetHeightOverride(Visuals.IconSize);
	LeadingIconBox->SetPadding(FMargin(0.f, 0.f, bPaddedIcons ? Visuals.IconSpacing : 0.f, 0.f));
	LeadingIconImage->SetColorAndOpacity(FSlateColor(Visuals.IconColor));

	ClearButtonBox->SetPadding(FMargin(bPaddedIcons ? Visuals.IconSpacing : 0.f, 0.f, 0.f, 0.f));
	ClearGlyph->SetFont(Visuals.TextFont);
	ClearGlyph->SetColorAndOpacity(FSlateColor(Visuals.IconColor));

	ErrorBlock->SetFont(Visuals.ErrorFont);
	ErrorBlock->SetColorAndOpacity(FSlateColor(Visuals.ErrorColor));
	ErrorBlock->SetMargin(FMargin(0.f, Visuals.ErrorSpacing, 0.f, 0.f));

	Frame->SetPadding(Visuals.Padding);
}

void SPrismTextInput::ApplyEditableStyle()
{
	EditableStyle.Font = Visuals.TextFont;
	EditableStyle.ColorAndOpacity = FSlateColor(Visuals.TextColor);
	EditableStyle.SelectedBackgroundColor = FSlateColor(Visuals.SelectionColor);

	if (MultiLineText.IsValid())
	{
		MultiLineText->SetTextStyle(&EditableStyle);
		MultiLineText->SetLineHeightPercentage(Visuals.LineHeightPercentage);
	}
	else
	{
		SingleLineText->SetTextBlockStyle(&EditableStyle);
	}
}

void SPrismTextInput::SetIsReadOnly(bool bInReadOnly)
{
	bReadOnly = bInReadOnly;
	if (MultiLineText.IsValid())
	{
		MultiLineText->SetIsReadOnly(bReadOnly);
	}
	else
	{
		SingleLineText->SetIsReadOnly(bReadOnly);
	}
	UpdateAdornments();
}

void SPrismTextInput::SetIsPassword(bool bInPassword)
{
	if (SingleLineText.IsValid())
	{
		SingleLineText->SetIsPassword(bInPassword);
	}
}

void SPrismTextInput::SetMaxLength(int32 InMaxLength)
{
	MaxLength = FMath::Max(InMaxLength, 0);
	if (MaxLength > 0 && GetText().ToString().Len() > MaxLength)
	{
		SetText(GetText());
	}
}

void SPrismTextInput::SetJustification(ETextJustify::Type InJustification)
{
	HintBlock->SetJustification(InJustification);
	if (MultiLineText.IsValid())
	{
		MultiLineText->SetJustification(InJustification);
	}
	else
	{
		SingleLineText->SetJustification(InJustification);
	}
}

void SPrismTextInput::SetTextVerticalAlignment(EVerticalAlignment InAlignment)
{
	TextArea->SetVAlign(InAlignment);
}

void SPrismTextInput::SetShowClearButton(bool bInShow)
{
	bShowClearButton = bInShow;
	UpdateAdornments();
}

void SPrismTextInput::SetLeadingIcon(const FSlateBrush& InBrush)
{
	LeadingIcon = InBrush;
	const bool bDrawsSomething = LeadingIcon.DrawAs != ESlateBrushDrawType::NoDrawType && LeadingIcon.GetResourceObject() != nullptr;
	LeadingIconBox->SetVisibility(bDrawsSomething ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	LeadingIconImage->Invalidate(EInvalidateWidgetReason::Paint);
}

void SPrismTextInput::SetErrorMessage(const FText& InMessage)
{
	ErrorBlock->SetText(InMessage);
	ErrorBlock->SetVisibility(InMessage.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
}

bool SPrismTextInput::IsHintVisible() const
{
	return bHasHint && !bHasText;
}

bool SPrismTextInput::IsClearButtonVisible() const
{
	return bShowClearButton && bHasText && !bReadOnly;
}

bool SPrismTextInput::IsErrorMessageVisible() const
{
	return ErrorBlock->GetVisibility() != EVisibility::Collapsed;
}

void SPrismTextInput::UpdateAdornments()
{
	HintBlock->SetVisibility(IsHintVisible() ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	ClearButtonBox->SetVisibility(IsClearButtonVisible() ? EVisibility::Visible : EVisibility::Collapsed);
}

void SPrismTextInput::HandleTextChanged(const FText& InText)
{
	if (bSettingText)
	{
		return;
	}

	const FText Accepted = PrismTextInputPrivate::ClampLength(InText, MaxLength);
	if (!Accepted.IdenticalTo(InText))
	{
		// Covers typing, pasting and IME alike: whatever made the text too long, it is cut back here.
		SetText(Accepted);
	}
	bHasText = !Accepted.IsEmpty();
	UpdateAdornments();
	OnTextChanged.ExecuteIfBound(Accepted);
}

void SPrismTextInput::HandleTextCommitted(const FText& InText, ETextCommit::Type CommitType)
{
	OnTextCommitted.ExecuteIfBound(InText, CommitType);
}

FReply SPrismTextInput::HandleClearClicked()
{
	SetText(FText::GetEmpty());
	// The user cleared it, so listeners hear about it like any other edit.
	OnTextChanged.ExecuteIfBound(FText::GetEmpty());
	return FReply::Handled().SetUserFocus(GetEditableWidget().ToSharedRef(), EFocusCause::SetDirectly);
}

bool SPrismTextInput::SupportsKeyboardFocus() const
{
	return GetEditableWidget()->SupportsKeyboardFocus();
}

bool SPrismTextInput::HasKeyboardFocus() const
{
	// Focus is forwarded to the editable text, so that is the widget to ask.
	return SCompoundWidget::HasKeyboardFocus() || GetEditableWidget()->HasKeyboardFocus();
}

FReply SPrismTextInput::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	FReply Reply = FReply::Handled();
	if (InFocusEvent.GetCause() != EFocusCause::Cleared)
	{
		Reply.SetUserFocus(GetEditableWidget().ToSharedRef(), InFocusEvent.GetCause());
	}
	return Reply;
}

void SPrismTextInput::OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent)
{
	SCompoundWidget::OnFocusChanging(PreviousFocusPath, NewWidgetPath, InFocusEvent);

	const TSharedPtr<SWidget> Editable = GetEditableWidget();
	const bool bNowFocused = Editable.IsValid() && NewWidgetPath.ContainsWidget(Editable.Get());
	if (bTextFocused != bNowFocused)
	{
		bTextFocused = bNowFocused;
		OnInteractionChanged.ExecuteIfBound();
	}
}

FReply SPrismTextInput::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// A click on the frame's padding, beside the text, still means "type here".
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		return FReply::Handled().SetUserFocus(GetEditableWidget().ToSharedRef(), EFocusCause::Mouse);
	}
	return FReply::Unhandled();
}

void SPrismTextInput::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
	OnInteractionChanged.ExecuteIfBound();
}

void SPrismTextInput::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseLeave(MouseEvent);
	OnInteractionChanged.ExecuteIfBound();
}

FCursorReply SPrismTextInput::OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const
{
	return FCursorReply::Cursor(EMouseCursor::TextEditBeam);
}
