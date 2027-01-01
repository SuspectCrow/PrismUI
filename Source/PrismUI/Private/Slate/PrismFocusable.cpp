#include "Slate/PrismFocusable.h"

void PrismFocusable::Collect(const TSharedRef<SWidget>& Widget, TArray<TSharedRef<SWidget>>& OutWidgets)
{
	FChildren* Children = Widget->GetChildren();
	for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
	{
		const TSharedRef<SWidget> Child = Children->GetChildAt(Index);
		if (!Child->GetVisibility().IsVisible() || !Child->IsEnabled())
		{
			continue;
		}
		if (Child->SupportsKeyboardFocus())
		{
			OutWidgets.Add(Child);
			continue;
		}
		Collect(Child, OutWidgets);
	}
}
