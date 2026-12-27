#pragma once

#include "CoreMinimal.h"

class IDetailChildrenBuilder;
class IDetailsView;
class IPropertyHandle;
class IPropertyUtilities;

/**
 * Which rows a button at their end opened, until the editor closes. Not the panel's own memory of open rows: that one keeps
 * what a person opened before these rows existed, and opens it again whatever the button says. For the panel such a row is
 * always open (ShouldAutoExpand), and what is below it hides itself.
 */
class FPrismOpenRow
{
public:
	/** Part tells two buttons of one property apart. */
	FPrismOpenRow(const TSharedRef<IPropertyHandle>& InHandle, const TSharedPtr<IPropertyUtilities>& InUtilities, const TCHAR* Part = TEXT(""));

	bool IsOpen() const;
	void SetOpen(bool bOpen) const;
	void Toggle() const { SetOpen(!IsOpen()); }

	/** The property's class and path: what a row is remembered by. */
	static FString GetKey(const IPropertyHandle& Handle);

private:
	TSharedRef<IPropertyHandle> Handle;
	TWeakPtr<IPropertyUtilities> Utilities;
	FString Key;
};

/** Knows whether a person is searching in the panel: then rows that hide themselves have to be found. */
class FPrismPanelSearch
{
public:
	explicit FPrismPanelSearch(IDetailChildrenBuilder& Builder);

	bool IsActive() const;

private:
	TWeakPtr<IDetailsView> View;
};
