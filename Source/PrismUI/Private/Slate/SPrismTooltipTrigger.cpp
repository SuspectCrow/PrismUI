#include "Slate/SPrismTooltipTrigger.h"

#include "Layout/WidgetPath.h"

void SPrismTooltipTrigger::Construct(const FArguments& InArgs)
{
	OnHoverChanged = InArgs._OnHoverChanged;
	OnFocusChanged = InArgs._OnFocusChanged;

	ChildSlot
	[
		InArgs._Content.Widget
	];
	SetCanTick(false);
}

void SPrismTooltipTrigger::SetContent(const TSharedRef<SWidget>& InContent)
{
	ChildSlot.AttachWidget(InContent);
}

void SPrismTooltipTrigger::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
	OnHoverChanged.ExecuteIfBound(true);
}

void SPrismTooltipTrigger::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseLeave(MouseEvent);
	OnHoverChanged.ExecuteIfBound(false);
}

void SPrismTooltipTrigger::OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent)
{
	SCompoundWidget::OnFocusChanging(PreviousFocusPath, NewWidgetPath, InFocusEvent);
	OnFocusChanged.ExecuteIfBound(NewWidgetPath.ContainsWidget(this), InFocusEvent.GetCause());
}
