#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomNodeBuilder.h"
#include "Widgets/Views/STableRow.h"

class FDetailWidgetRow;
class IPropertyHandle;
class IPropertyHandleArray;
class SWidget;

/**
 * An array of layers whose last element is drawn on top, with that one as the first row: what lies above another row in the
 * panel lies above it on the screen. Only the rows are turned round, the array is not.
 */
class FPrismLayerList : public IDetailCustomNodeBuilder
{
public:
	FPrismLayerList(const TSharedRef<IPropertyHandle>& InArray, const FText& InTitle, const TSharedRef<SWidget>& InHeader);
	virtual ~FPrismLayerList() override;

	/**
	 * Gives a layer's row the list's own dragging, if it is in such a list. The panel uses the handler of a row without
	 * columns only from here: one given to the property's row is ignored without a word, and the panel drags by its own rules.
	 */
	static void SetDragging(FDetailWidgetRow& Row, const TSharedRef<IPropertyHandle>& Layer, const TSharedRef<SWidget>& Line);

	/** Puts a layer above or below the row of another one of the same array. */
	static bool Move(const TSharedRef<IPropertyHandle>& Layer, const TSharedRef<IPropertyHandle>& Target, EItemDropZone Zone);
	static bool CanMove(const IPropertyHandle& Layer, const IPropertyHandle& Target, EItemDropZone Zone);

	//~ Begin IDetailCustomNodeBuilder
	virtual void SetOnRebuildChildren(FSimpleDelegate InOnRebuildChildren) override { OnRebuildChildren = InOnRebuildChildren; }
	virtual void GenerateHeaderRowContent(FDetailWidgetRow& NodeRow) override;
	virtual void GenerateChildContent(IDetailChildrenBuilder& ChildrenBuilder) override;
	virtual bool InitiallyCollapsed() const override { return false; }
	/** With a name the panel would start it closed, as it was never opened by hand. */
	virtual FName GetName() const override { return NAME_None; }
	virtual TSharedPtr<IPropertyHandle> GetPropertyHandle() const override { return Array; }
	//~ End IDetailCustomNodeBuilder

private:
	TSharedRef<IPropertyHandle> Array;
	TSharedPtr<IPropertyHandleArray> Layers;
	FText Title;
	TSharedRef<SWidget> Header;
	FSimpleDelegate OnRebuildChildren;
	FDelegateHandle NumChangedHandle;
};
