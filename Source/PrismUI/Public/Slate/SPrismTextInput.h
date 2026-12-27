#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/SlateDelegates.h"
#include "Layout/Margin.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SBorder;
class SBox;
class SEditableText;
class SImage;
class SMultiLineEditableText;
class SPrismShape;
class STextBlock;

/** The parts of a text input's design that are not the frame, resolved to plain values. */
struct FPrismTextInputVisuals
{
	FSlateFontInfo TextFont;
	FLinearColor TextColor = FLinearColor::White;
	/** Multiplier on the font's own line height. Used by multi-line inputs. */
	float LineHeightPercentage = 1.f;

	FSlateFontInfo HintFont;
	FLinearColor HintColor = FLinearColor(1.f, 1.f, 1.f, 0.6f);

	FLinearColor CaretColor = FLinearColor::White;
	FLinearColor SelectionColor = FLinearColor(0.f, 0.4f, 1.f, 0.35f);

	FLinearColor IconColor = FLinearColor::White;
	float IconSize = 16.f;
	float IconSpacing = 8.f;

	FSlateFontInfo ErrorFont;
	FLinearColor ErrorColor = FLinearColor::Red;
	float ErrorSpacing = 4.f;

	FMargin Padding = FMargin(12.f, 8.f);
};

/**
 * A text input: a Prism shape as the frame, the engine's editable text inside it, and around that a hint with its own
 * style, an optional leading icon, an optional clear button and an error message under the frame.
 *
 * Typing, selection, clipboard, IME composition and the virtual keyboard are the engine's SEditableText (or
 * SMultiLineEditableText) untouched. This widget adds what those cannot do: text that sits where you want it in a
 * frame taller than a line, a hint that is not a faded copy of the text, and a frame drawn by the shape renderer.
 *
 * It does not pick the frame's look itself. It reports hover and focus (OnInteractionChanged) and the owner sets the
 * frame through GetFrame, the same way every other Prism control is driven.
 */
class PRISMUI_API SPrismTextInput : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismTextInput)
		: _MultiLine(false)
	{
	}
		/** Several lines with wrapping. Fixed for the life of the widget. */
		SLATE_ARGUMENT(bool, MultiLine)
		SLATE_EVENT(FOnTextChanged, OnTextChanged)
		SLATE_EVENT(FOnTextCommitted, OnTextCommitted)
		/** Hover or focus changed: the owner should update the frame. */
		SLATE_EVENT(FSimpleDelegate, OnInteractionChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Sets the text from code. OnTextChanged is for edits by the user and is not called. */
	void SetText(const FText& InText);
	FText GetText() const;
	void SetHintText(const FText& InHintText);

	void SetVisuals(const FPrismTextInputVisuals& InVisuals);
	void SetIsReadOnly(bool bInReadOnly);
	/** Shows dots instead of characters. Single-line inputs only. */
	void SetIsPassword(bool bInPassword);
	/** Longest text accepted, in characters. 0 is no limit. Typing, pasting and SetText are all cut to it. */
	void SetMaxLength(int32 InMaxLength);
	void SetJustification(ETextJustify::Type InJustification);
	/** Where the text sits when the frame is taller than the text. */
	void SetTextVerticalAlignment(EVerticalAlignment InAlignment);
	void SetShowClearButton(bool bInShow);
	/** An icon before the text (a magnifier for a search field). A brush that draws nothing hides it. */
	void SetLeadingIcon(const FSlateBrush& InBrush);
	/** A message under the frame. Empty hides it. */
	void SetErrorMessage(const FText& InMessage);

	bool IsMultiLine() const { return MultiLineText.IsValid(); }
	bool IsTextFocused() const { return bTextFocused; }
	bool IsHintVisible() const;
	bool IsClearButtonVisible() const;
	bool IsErrorMessageVisible() const;

	TSharedPtr<SPrismShape> GetFrame() const { return Frame; }
	/** The engine widget that does the editing. */
	TSharedPtr<SWidget> GetEditableWidget() const;

	//~ SWidget
	virtual bool SupportsKeyboardFocus() const override;
	virtual bool HasKeyboardFocus() const override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual void OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override;

private:
	void HandleTextChanged(const FText& InText);
	void HandleTextCommitted(const FText& InText, ETextCommit::Type CommitType);
	FReply HandleClearClicked();
	/** Shows or hides the hint and the clear button for the current text. */
	void UpdateAdornments();
	void ApplyEditableStyle();

	TSharedPtr<SPrismShape> Frame;
	TSharedPtr<SEditableText> SingleLineText;
	TSharedPtr<SMultiLineEditableText> MultiLineText;
	TSharedPtr<SBorder> TextArea;
	TSharedPtr<STextBlock> HintBlock;
	TSharedPtr<SBox> LeadingIconBox;
	TSharedPtr<SImage> LeadingIconImage;
	TSharedPtr<SBox> ClearButtonBox;
	TSharedPtr<STextBlock> ClearGlyph;
	TSharedPtr<STextBlock> ErrorBlock;

	FPrismTextInputVisuals Visuals;
	/** Font, colour and selection colour of the typed text, in the form the engine's editable text takes. */
	FTextBlockStyle EditableStyle;
	FSlateBrush LeadingIcon;

	FOnTextChanged OnTextChanged;
	FOnTextCommitted OnTextCommitted;
	FSimpleDelegate OnInteractionChanged;

	int32 MaxLength = 0;
	bool bReadOnly = false;
	bool bShowClearButton = false;
	bool bTextFocused = false;
	bool bHasText = false;
	bool bHasHint = false;
	/** True while this widget sets the text itself, so that change is not reported as an edit. */
	bool bSettingText = false;
};
