#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Styles/PrismLook.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"

class SPrismShape;
class UPrismTheme;

/**
 * A link inside a Prism Rich Text: its text on a Prism shape that shows hover, press and keyboard or gamepad focus.
 *
 * It is a widget of its own in the text, so Slate's navigation reaches it like any button and the gamepad's accept
 * clicks it (CommonUI sends that as a click at the focused widget). The price: a link does not break across lines.
 * Its look follows only while it changes state; at rest it has no timer.
 */
class PRISMUI_API SPrismRichTextLink : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismRichTextLink)
	{
	}
		SLATE_ARGUMENT(FText, Text)
		/** The text's style. Its colour is used while the look gives the link no content colour. */
		SLATE_ARGUMENT(FTextBlockStyle, TextStyle)
		SLATE_ARGUMENT(FPrismInteractiveLook, Look)
		/** The theme the look's tokens resolve in. */
		SLATE_ARGUMENT(TWeakObjectPtr<const UPrismTheme>, Theme)
		SLATE_EVENT(FSimpleDelegate, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** The states the look shows now. For tests and tools. */
	EPrismWidgetState GetStates() const;

	/** The shape behind the text. For tests and tools. */
	TSharedPtr<SPrismShape> GetShape() const { return Shape; }

	//~ SWidget
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual void OnFocusLost(const FFocusEvent& InFocusEvent) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override;

private:
	/** Moves the shape to the look of the current states. */
	void UpdateLook(bool bAnimate);
	void Click();

	TSharedPtr<SPrismShape> Shape;
	FPrismInteractiveLook Look;
	TWeakObjectPtr<const UPrismTheme> Theme;
	FSimpleDelegate OnClicked;

	bool bHovered = false;
	bool bMousePressed = false;
	bool bKeyPressed = false;
	/** Focus from the keyboard or a gamepad shows the ring; a mouse click does not take focus. */
	bool bFocused = false;
};
