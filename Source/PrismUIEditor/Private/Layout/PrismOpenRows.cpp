#include "Layout/PrismOpenRows.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "IDetailChildrenBuilder.h"
#include "IDetailsView.h"
#include "IPropertyUtilities.h"
#include "PropertyHandle.h"

namespace PrismOpenRowsPrivate
{
	TSet<FString> OpenRows;
}

FPrismOpenRow::FPrismOpenRow(const TSharedRef<IPropertyHandle>& InHandle, const TSharedPtr<IPropertyUtilities>& InUtilities, const TCHAR* Part)
	: Handle(InHandle)
	, Utilities(InUtilities)
	, Key(GetKey(*InHandle) + Part)
{
}

FString FPrismOpenRow::GetKey(const IPropertyHandle& Handle)
{
	const UClass* Class = Handle.GetOuterBaseClass();
	return (Class ? Class->GetName() : FString()) + TEXT(".") + Handle.GeneratePathToProperty();
}

bool FPrismOpenRow::IsOpen() const
{
	// An open row has the panel's arrow too, and Collapse All reaches it: what they close is closed.
	if (!Handle->IsExpanded())
	{
		PrismOpenRowsPrivate::OpenRows.Remove(Key);
	}
	return PrismOpenRowsPrivate::OpenRows.Contains(Key);
}

void FPrismOpenRow::SetOpen(bool bOpen) const
{
	if (!bOpen)
	{
		PrismOpenRowsPrivate::OpenRows.Remove(Key);
		return;
	}
	PrismOpenRowsPrivate::OpenRows.Add(Key);
	if (!Handle->IsExpanded())
	{
		// Closed by the arrow before: only a new row opens again.
		Handle->SetExpanded(true);
		if (const TSharedPtr<IPropertyUtilities> Panel = Utilities.Pin())
		{
			Panel->RequestForceRefresh();
		}
	}
}

FPrismPanelSearch::FPrismPanelSearch(IDetailChildrenBuilder& Builder)
	: View(Builder.GetParentCategory().GetParentLayout().GetDetailsViewSharedPtr())
{
}

bool FPrismPanelSearch::IsActive() const
{
	const TSharedPtr<IDetailsView> Panel = View.Pin();
	return Panel.IsValid() && Panel->HasActiveSearch();
}
