#pragma once

#include "CoreMinimal.h"
#include "CommonListView.h"
#include "Framework/Application/SlateApplication.h"
#include "SCommonTileView.h"
#include "Slate/SPrismScrollBar.h"
#include "Slate/SPrismScrollFrame.h"
#include "Widgets/SOverlay.h"

/** A key that goes to what is focused in a view, before the focused entry sees it. Returns whether the view used it. */
DECLARE_DELEGATE_RetVal_OneParam(bool, FPrismOnViewKey, const FKeyEvent&);

/**
 * One of CommonUI's table views (a list or a tile view) with a Prism scroll bar in place of the engine's. Built by
 * UListView's ConstructListView or UTileView's ConstructTileView, which fill in every other argument: this hands the
 * view the bar and wraps its rows in a Prism scroll frame (bar placement, edge strips, right stick).
 *
 * With an outside bar the engine leaves out pinned rows and its own edge shadow box; neither is used by Prism.
 * Scrolling with the stick keeps focus on a fully visible item (FindItemToFocusInView).
 */
template <typename ItemType, typename BaseView>
class TPrismTableView : public BaseView
{
public:
	using FArguments = typename BaseView::FArguments;

	void Construct(const FArguments& InArgs)
	{
		Bar = SNew(SPrismScrollBar).Orientation(InArgs._Orientation);
		FArguments WithBar = InArgs;
		WithBar._ExternalScrollbar = Bar;
		BaseView::Construct(WithBar);

		Frame = SNew(SPrismScrollFrame)
			.Content(this->ChildSlot.GetWidget())
			.ScrollBar(Bar)
			.OnScrollBy(FPrismOnScrollBy::CreateSP(this, &TPrismTableView::ScrollBySlateUnits));
		this->ChildSlot
		[
			Frame.ToSharedRef()
		];
	}

	/**
	 * Scrolls by an amount in Slate units (the view's own offset is in items). The next layout pass stops it at the end.
	 * The view follows at once, skipping the wheel's scroll animation: the stick is its own smoothing, and the speed
	 * stays exact, as on the Prism Scroll Box.
	 */
	void ScrollBySlateUnits(float Amount)
	{
		ScrollAtOnce(Amount);
		bStickScrolled = true;
	}

	/** The same, with the focus left where it is: for a pointer that scrolls. */
	void ScrollAtOnce(float Amount)
	{
		this->ScrollBy(this->GetCachedGeometry(), Amount, EAllowOverscroll::No);
		this->CurrentScrollOffset = this->DesiredScrollOffset;
	}

	/** Lays a widget over the rows, in the whole view. */
	void AddOverlay(const TSharedRef<SWidget>& Widget)
	{
		this->ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				Frame.ToSharedRef()
			]
			+ SOverlay::Slot()
			[
				Widget
			]
		];
	}

	int32 GetItemsPerLine() const { return FMath::Max(1, this->GetNumItemsPerLine()); }

	/** Moves the focus to an item, scrolling to it when needed. Navigation goes on from it. The selection stays. */
	void FocusItem(const ItemType& Item, int32 UserIndex)
	{
		this->SelectorItem = Item;
		this->RequestNavigateToItem(Item, UserIndex);
	}

	TSharedPtr<SPrismScrollBar> GetPrismScrollBar() const { return Bar; }
	TSharedPtr<SPrismScrollFrame> GetScrollFrame() const { return Frame; }

	/**
	 * The item focus moves to when the stick has scrolled the focused one out of full view: the nearest fully visible
	 * one (same column in a tile view), so focus never stays on a hidden row. Unset while the focused item (the view's
	 * SelectorItem) is fully visible, or when no item fits whole. Reads the layout the last Tick made.
	 */
	TOptional<int32> FindItemToFocusInView() const
	{
		if (!this->HasValidItemsSource())
		{
			return {};
		}
		const TArrayView<const ItemType> Items = this->GetItems();
		const int32 PerLine = FMath::Max(1, this->GetNumItemsPerLine());

		// The offset and the lines on screen (fractions included) of the last layout, in lines.
		const double FirstLine = this->LastGenerateResults.NewScrollOffset / PerLine;
		const double EndLine = FirstLine + this->LastGenerateResults.ExactNumLinesOnScreen;
		const int32 FirstFull = FMath::CeilToInt32(FirstLine - LineTolerance) * PerLine;
		const int32 LastFullLineStart = (FMath::FloorToInt32(EndLine + LineTolerance) - 1) * PerLine;
		const int32 LastFull = FMath::Min(LastFullLineStart + PerLine, Items.Num()) - 1;
		if (LastFull < FirstFull)
		{
			return {};
		}

		const int32 Focused = TListTypeTraits<ItemType>::IsPtrValid(this->SelectorItem)
			? Items.Find(TListTypeTraits<ItemType>::NullableItemTypeConvertToItemType(this->SelectorItem))
			: INDEX_NONE;
		if (Focused >= FirstFull && Focused <= LastFull)
		{
			return {};
		}

		// Off the end: the last whole line; off the start (or nothing focused yet): the first.
		const bool bFromEnd = Focused > LastFull;
		const int32 Column = Focused == INDEX_NONE ? 0 : Focused % PerLine;
		const int32 Target = FMath::Clamp((bFromEnd ? LastFullLineStart : FirstFull) + Column, FirstFull, LastFull);
		for (int32 Step = 0; Step <= LastFull - FirstFull; ++Step)
		{
			// From the target inward, skipping items that cannot take focus.
			const int32 Index = bFromEnd ? Target - Step : Target + Step;
			if (Index >= FirstFull && Index <= LastFull && TListTypeTraits<ItemType>::IsPtrValid(Items[Index])
				&& this->Private_IsItemSelectableOrNavigable(Items[Index]))
			{
				return Index;
			}
		}
		return {};
	}

	//~ SWidget
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
	{
		// The base lays the rows out for the new offset first.
		BaseView::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
		if (bStickScrolled)
		{
			bStickScrolled = false;
			KeepFocusInView();
		}
	}

private:
	/** Below this share of a line, a line counts as whole: absorbs float error in the layout's line count. */
	static constexpr double LineTolerance = 0.01;

	/**
	 * Moves focus to FindItemToFocusInView's item when focus is in this view. Without it the row widget of an item
	 * scrolled away is reused for another item and keeps focus there, while navigation still starts from the old item;
	 * and CommonUI keeps the hidden gamepad cursor on the focused row, so the hover follows focus too. Selection does
	 * not change: moving focus never selects here.
	 */
	void KeepFocusInView()
	{
		TOptional<uint32> UserIndex;
		const TSharedRef<const SWidget> Self = this->AsShared();
		FSlateApplication::Get().ForEachUser([&UserIndex, &Self](FSlateUser& User)
		{
			if (!UserIndex.IsSet() && User.IsWidgetInFocusPath(Self))
			{
				UserIndex = User.GetUserIndex();
			}
		});
		if (!UserIndex.IsSet())
		{
			return;
		}
		if (const TOptional<int32> Index = FindItemToFocusInView())
		{
			FocusItem(this->GetItems()[Index.GetValue()], UserIndex.GetValue());
		}
	}

	TSharedPtr<SPrismScrollBar> Bar;
	TSharedPtr<SPrismScrollFrame> Frame;
	bool bStickScrolled = false;
};

/** CommonUI's list view with Prism's scroll bar and frame. */
template <typename ItemType>
class SPrismListView : public TPrismTableView<ItemType, SCommonListView<ItemType>>
{
};

/**
 * CommonUI's tile view with Prism's scroll bar and frame.
 *
 * CommonUI's tile view selects the first (or the selected) tile whenever navigation brings focus in, even with Select
 * Item On Navigation off; its list view honours that setting. With the setting off, this one enters the way the list
 * does: focus goes to the first tile and nothing is selected.
 */
template <typename ItemType>
class SPrismTileView : public TPrismTableView<ItemType, SCommonTileView<ItemType>>
{
public:
	void SetOnViewKey(const FPrismOnViewKey& InOnViewKey) { OnViewKey = InOnViewKey; }

	virtual FReply OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
	{
		if (OnViewKey.IsBound() && OnViewKey.Execute(InKeyEvent))
		{
			return FReply::Handled();
		}
		return SCommonTileView<ItemType>::OnPreviewKeyDown(MyGeometry, InKeyEvent);
	}

	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override
	{
		const bool bByNavigation = InFocusEvent.GetCause() == EFocusCause::Navigation || InFocusEvent.GetCause() == EFocusCause::SetDirectly;
		if (this->bSelectItemOnNavigation || this->bEnableProximateEntryNavigation || !bByNavigation)
		{
			return SCommonTileView<ItemType>::OnFocusReceived(MyGeometry, InFocusEvent);
		}

		// The list view's rule (SCommonListView::OnFocusReceived): the first tile while nothing is selected, the last
		// focused one with Return Focus To Selection, otherwise wherever the engine puts it.
		if (this->HasValidItemsSource() && this->GetItems().Num() > 0)
		{
			typename TListTypeTraits<ItemType>::NullableType Target = TListTypeTraits<ItemType>::MakeNullPtr();
			if (this->GetNumItemsSelected() == 0)
			{
				Target = this->GetItems()[0];
			}
			else if (this->bReturnFocusToSelection && TListTypeTraits<ItemType>::IsPtrValid(this->SelectorItem))
			{
				Target = this->SelectorItem;
			}
			if (TListTypeTraits<ItemType>::IsPtrValid(Target))
			{
				const ItemType Item = TListTypeTraits<ItemType>::NullableItemTypeConvertToItemType(Target);
				const TOptional<ItemType> FirstValid = this->Private_FindNextSelectableOrNavigable(Item);
				if (FirstValid.IsSet())
				{
					this->SelectorItem = FirstValid.GetValue();
					this->RequestNavigateToItem(FirstValid.GetValue(), InFocusEvent.GetUser());
				}
			}
		}
		return STileView<ItemType>::OnFocusReceived(MyGeometry, InFocusEvent);
	}

private:
	FPrismOnViewKey OnViewKey;
};
