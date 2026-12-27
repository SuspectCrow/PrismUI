#include "Gradient/SPrismGradientStopList.h"

#include "Framework/Application/SlateApplication.h"
#include "Framework/Commands/GenericCommands.h"
#include "Framework/Commands/UICommandList.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/PrismGradientModel.h"
#include "Gradient/PrismGradientStopField.h"
#include "Gradient/SPrismGradientStrip.h"
#include "InputCoreTypes.h"
#include "Layout/PrismRowParts.h"
#include "PrismEditorStyle.h"
#include "Styling/StyleColors.h"
#include "Tokens/PrismColorValue.h"
#include "Tokens/PrismTokenParts.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientStopListPrivate
{
	constexpr float NotificationSeconds = 3.f;
	constexpr float Gap = 6.f;
	/** Wide enough to click beside the boxes. */
	const FMargin RowPadding(14.f, 4.f);

	void Notify(const FText& Text, bool bSuccess)
	{
		FNotificationInfo Info(Text);
		Info.ExpireDuration = NotificationSeconds;
		if (const TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
		{
			Item->SetCompletionState(bSuccess ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
		}
	}

	/** One row: purple while selected. A click in one of its boxes selects it too. */
	class SRow : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SRow) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
			SLATE_EVENT(SPrismGradientStrip::FOnMenu, OnMenu)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientView>& InView, int32 InIndex)
		{
			View = InView;
			Index = InIndex;
			OnMenu = InArgs._OnMenu;
			ChildSlot
			[
				SNew(SBorder)
				.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::Solid))
				.BorderBackgroundColor(this, &SRow::GetColor)
				.Padding(RowPadding)
				[
					InArgs._Content.Widget
				]
			];
		}

		virtual FReply OnPreviewMouseButtonDown(const FGeometry&, const FPointerEvent& Event) override
		{
			if (!Event.IsShiftDown() && !Event.IsControlDown() && !View->Selection.Contains(Index))
			{
				View->Selection.Click(Index, false, false);
			}
			return FReply::Unhandled();
		}

		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event) override
		{
			if (Event.GetEffectingButton() != EKeys::LeftMouseButton)
			{
				return FReply::Unhandled();
			}
			View->Selection.Click(Index, Event.IsShiftDown(), Event.IsControlDown());
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			// Slate sends a quick second click only as a double click: without this it is lost.
			return OnMouseButtonDown(Geometry, Event);
		}

		virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event) override
		{
			if (Event.GetEffectingButton() != EKeys::RightMouseButton)
			{
				return FReply::Unhandled();
			}
			if (!View->Selection.Contains(Index))
			{
				View->Selection.Click(Index, false, false);
			}
			OnMenu.ExecuteIfBound(Event);
			return FReply::Handled();
		}

	private:
		FSlateColor GetColor() const
		{
			return View->Selection.Contains(Index) ? FSlateColor(PrismEditorStyle::SelectedRow) : IsHovered() ? FStyleColors::Hover : FStyleColors::Transparent;
		}

		TSharedPtr<FPrismGradientView> View;
		SPrismGradientStrip::FOnMenu OnMenu;
		int32 Index = INDEX_NONE;
	};
}

void SPrismGradientStopList::Construct(const FArguments&, const TSharedRef<FPrismGradientEditSession>& InSession)
{
	View = InSession->GetView();
	ChildSlot[SAssignNew(Rows, SVerticalBox)];
	Refresh();
}

TSharedPtr<FPrismGradientEditSession> SPrismGradientStopList::GetSession() const
{
	return View->Session.Pin();
}

bool SPrismGradientStopList::CanEdit() const
{
	const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
	return Session.IsValid() && Session->CanEdit();
}

bool SPrismGradientStopList::CanRemove(int32 Count) const
{
	return CanEdit() && Count < GetSession()->GetStops().Num();
}

bool SPrismGradientStopList::HasSelection() const
{
	return !View->Selection.Indices.IsEmpty();
}

void SPrismGradientStopList::Refresh()
{
	const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
	const int32 Count = Session.IsValid() ? Session->GetStops().Num() : 0;
	if (Count == RowCount)
	{
		return;
	}
	RowCount = Count;
	Rows->ClearChildren();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Rows->AddSlot().AutoHeight()[MakeRow(Index)];
	}
}

TSharedRef<SWidget> SPrismGradientStopList::MakeRow(int32 Index)
{
	using namespace PrismGradientStopListPrivate;
	return SNew(SRow, View.ToSharedRef(), Index)
		.OnMenu(this, &SPrismGradientStopList::OpenMenu)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)[MakePosition(Index)]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[MakeColor(Index)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Gap, 0.f)[MakeOpacity(Index)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox)
				.IsEnabled(this, &SPrismGradientStopList::CanRemove, 1)
				[
					PrismRowParts::MakeDeleteButton(LOCTEXT("RemoveStopTip", "Removes this stop. A gradient keeps at least one stop."), [this, Index]() { RemoveStops({ Index }); })
				]
			]
		];
}

TSharedRef<SWidget> SPrismGradientStopList::MakePosition(int32 Index)
{
	const FText Description = LOCTEXT("MoveStop", "Move Gradient Stop");
	FPrismPercentBoxArgs Args;
	Args.bClamped = false;
	Args.Tooltip = LOCTEXT("PositionTip", "Where the stop sits: 0% is the start of the gradient, 100% the end. Below 0% or above 100% it lies outside the shape, which then shows only a part of the blend. Drag or type.");
	Args.Value = TAttribute<TOptional<float>>::CreateSPLambda(this, [this, Index]()
	{
		const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
		return Session.IsValid() && Session->GetStops().IsValidIndex(Index) ? Session->GetStops()[Index].Position : TOptional<float>();
	});
	Args.Begin = [View = View, Description]()
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->BeginDrag(Description);
		}
	};
	Args.End = [View = View]()
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->EndDrag();
		}
	};
	Args.Set = [View = View, Description, Index](float Position)
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->SetStop(Description, Index, [Position](FPrismGradientStop& Stop) { Stop.Position = Position; });
		}
	};
	return SNew(SBox).IsEnabled(this, &SPrismGradientStopList::CanEdit)[PrismColorValue::MakePercentBox(MoveTemp(Args))];
}

TSharedRef<SWidget> SPrismGradientStopList::MakeOpacity(int32 Index)
{
	const FText Description = LOCTEXT("ChangeOpacity", "Change Gradient Stop Opacity");
	FPrismPercentBoxArgs Args;
	Args.Tooltip = LOCTEXT("OpacityTip", "The stop's opacity: multiplies the alpha of its token or colour.");
	Args.Value = TAttribute<TOptional<float>>::CreateSPLambda(this, [this, Index]()
	{
		const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
		return Session.IsValid() && Session->GetStops().IsValidIndex(Index) ? Session->GetStops()[Index].Color.Opacity : TOptional<float>();
	});
	Args.Begin = [View = View, Description]()
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->BeginDrag(Description);
		}
	};
	Args.End = [View = View]()
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->EndDrag();
		}
	};
	Args.Set = [View = View, Description, Index](float Opacity)
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->SetStop(Description, Index, [Opacity](FPrismGradientStop& Stop) { Stop.Color.Opacity = Opacity; });
		}
	};
	return SNew(SBox).IsEnabled(this, &SPrismGradientStopList::CanEdit)[PrismColorValue::MakePercentBox(MoveTemp(Args))];
}

TSharedRef<SWidget> SPrismGradientStopList::MakeColor(int32 Index)
{
	const TSharedPtr<FPrismGradientStopField> Field = FPrismGradientStopField::Make(View.ToSharedRef(), Index);
	if (!Field.IsValid())
	{
		return SNullWidget::NullWidget;
	}
	FPrismColorBoxArgs Args;
	Args.Color = TAttribute<TOptional<FLinearColor>>::CreateSPLambda(this, [this, Index]()
	{
		const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
		return Session.IsValid() && Session->GetStops().IsValidIndex(Index)
			? Session->GetModel()->ResolveBase(Session->GetStops()[Index].Color) : TOptional<FLinearColor>();
	});
	Args.Set = [View = View, Index](const FLinearColor& Typed)
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			// RRGGBBAA says how opaque the stop is; RRGGBB leaves that as it is.
			Session->SetStop(LOCTEXT("PickColour", "Change Gradient Stop Colour"), Index, [&Typed](FPrismGradientStop& Stop)
			{
				Stop.Color = FPrismGradientModel::MakeStopColor(Typed, Typed.A < 1.f ? 1.f : Stop.Color.Opacity);
			});
		}
	};
	Args.Pick = [View = View, Index](const TSharedRef<SWidget>& Parent)
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->PickColor(Index, Parent);
		}
	};
	return PrismTokenParts::MakeRow(Field.ToSharedRef(), PrismColorValue::MakeColorBox(MoveTemp(Args)));
}

void SPrismGradientStopList::BindCommands(FUICommandList& Commands)
{
	// The selection is read when the key is pressed, not when it is bound.
	Commands.MapAction(FGenericCommands::Get().Copy, FExecuteAction::CreateSPLambda(this, [this]() { CopyStops(View->Selection.Indices); }));
	Commands.MapAction(FGenericCommands::Get().Paste, FExecuteAction::CreateSP(this, &SPrismGradientStopList::PasteStops, false),
		FCanExecuteAction::CreateSP(this, &SPrismGradientStopList::CanEdit));
	Commands.MapAction(FGenericCommands::Get().Duplicate, FExecuteAction::CreateSPLambda(this, [this]() { DuplicateStops(View->Selection.Indices); }),
		FCanExecuteAction::CreateSPLambda(this, [this]() { return CanEdit() && HasSelection(); }));
	Commands.MapAction(FGenericCommands::Get().Delete, FExecuteAction::CreateSPLambda(this, [this]() { RemoveStops(View->Selection.Indices); }),
		FCanExecuteAction::CreateSPLambda(this, [this]() { return HasSelection() && CanRemove(View->Selection.Indices.Num()); }));
}

void SPrismGradientStopList::OpenMenu(const FPointerEvent& Click)
{
	const TArray<int32> Selected = View->Selection.Indices;
	const int32 Count = Selected.Num();
	const FCanExecuteAction CanEditAction = FCanExecuteAction::CreateSP(this, &SPrismGradientStopList::CanEdit);
	FMenuBuilder Menu(true, nullptr);
	if (Count > 0)
	{
		Menu.AddMenuEntry(Count == 1 ? LOCTEXT("CopyStop", "Copy Stop") : FText::Format(LOCTEXT("CopyStops", "Copy {0} Stops"), Count),
			LOCTEXT("CopyStopTip", "Copies the selected stops to the clipboard, to paste into this or another gradient window (Ctrl+C)."), FSlateIcon(),
			FUIAction(FExecuteAction::CreateSP(this, &SPrismGradientStopList::CopyStops, Selected)));
	}
	Menu.AddMenuEntry(LOCTEXT("CopyAllStops", "Copy All Stops"),
		LOCTEXT("CopyAllStopsTip", "Copies every stop to the clipboard (Ctrl+C when no row is selected)."), FSlateIcon(),
		FUIAction(FExecuteAction::CreateSP(this, &SPrismGradientStopList::CopyStops, TArray<int32>())));
	Menu.AddMenuEntry(LOCTEXT("PasteStops", "Paste Stops"),
		LOCTEXT("PasteStopsTip", "Adds the copied stops to this gradient, at their own positions (Ctrl+V)."), FSlateIcon(),
		FUIAction(FExecuteAction::CreateSP(this, &SPrismGradientStopList::PasteStops, false), CanEditAction));
	Menu.AddMenuEntry(LOCTEXT("ReplaceStops", "Paste Stops in Place of All"),
		LOCTEXT("ReplaceStopsTip", "Removes this gradient's stops and puts the copied ones in their place."), FSlateIcon(),
		FUIAction(FExecuteAction::CreateSP(this, &SPrismGradientStopList::PasteStops, true), CanEditAction));
	if (Count > 0)
	{
		Menu.AddSeparator();
		Menu.AddMenuEntry(Count == 1 ? LOCTEXT("DuplicateStop", "Duplicate Stop") : FText::Format(LOCTEXT("DuplicateStops", "Duplicate {0} Stops"), Count),
			LOCTEXT("DuplicateStopsTip", "Adds a copy of each selected stop, halfway to the next one along the gradient (to the one before for the last stop) (Ctrl+D)."), FSlateIcon(),
			FUIAction(FExecuteAction::CreateSP(this, &SPrismGradientStopList::DuplicateStops, Selected), CanEditAction));
		Menu.AddMenuEntry(Count == 1 ? LOCTEXT("RemoveStopEntry", "Remove Stop") : FText::Format(LOCTEXT("RemoveStopsEntry", "Remove {0} Stops"), Count),
			LOCTEXT("RemoveStopsTip", "Removes the selected stops (Delete). A gradient keeps at least one stop."), FSlateIcon(),
			FUIAction(FExecuteAction::CreateSP(this, &SPrismGradientStopList::RemoveStops, Selected), FCanExecuteAction::CreateSP(this, &SPrismGradientStopList::CanRemove, Count)));
	}
	const FWidgetPath Path = Click.GetEventPath() ? *Click.GetEventPath() : FWidgetPath();
	FSlateApplication::Get().PushMenu(AsShared(), Path, Menu.MakeWidget(), Click.GetScreenSpacePosition(), FPopupTransitionEffect::ContextMenu);
}

void SPrismGradientStopList::DuplicateStops(TArray<int32> Indices)
{
	if (const TSharedPtr<FPrismGradientEditSession> Session = GetSession())
	{
		const FText Description = Indices.Num() == 1 ? LOCTEXT("DuplicateStopStep", "Duplicate Gradient Stop") : LOCTEXT("DuplicateStopsStep", "Duplicate Gradient Stops");
		Session->Edit(Description, [&Indices](FPrismGradientEdit& Gradient)
		{
			// Each copy is right below its original, and the originals below that move down: the copies are selected.
			Indices.Sort();
			PrismGradientStopEdits::DuplicateEach(Gradient.Stops, Indices);
			Gradient.Selected.Reset();
			for (int32 Copy = 0; Copy < Indices.Num(); ++Copy)
			{
				Gradient.Selected.Add(Indices[Copy] + Copy + 1);
			}
		});
	}
}

void SPrismGradientStopList::RemoveStops(TArray<int32> Indices)
{
	if (const TSharedPtr<FPrismGradientEditSession> Session = GetSession())
	{
		Session->RemoveStops(Indices);
	}
}

void SPrismGradientStopList::CopyStops(TArray<int32> Indices)
{
	using namespace PrismGradientStopListPrivate;
	const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
	if (!Session.IsValid() || Session->GetStops().IsEmpty())
	{
		return;
	}
	const TArray<FPrismGradientStop>& Stops = Session->GetStops();
	TArray<FPrismGradientStop> Copied;
	if (Indices.IsEmpty())
	{
		Copied = Stops;
	}
	Indices.Sort();
	for (const int32 Index : Indices)
	{
		if (Stops.IsValidIndex(Index))
		{
			Copied.Add(Stops[Index]);
		}
	}
	if (Copied.IsEmpty())
	{
		return;
	}
	PrismGradientStopEdits::CopyToClipboard(Copied);
	Notify(Copied.Num() == 1 ? LOCTEXT("CopiedOne", "Copied 1 gradient stop.") : FText::Format(LOCTEXT("CopiedMany", "Copied {0} gradient stops."), Copied.Num()), true);
}

void SPrismGradientStopList::PasteStops(bool bReplace)
{
	using namespace PrismGradientStopListPrivate;
	const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
	if (!Session.IsValid() || !Session->CanEdit())
	{
		return;
	}
	TArray<FPrismGradientStop> Pasted;
	if (!PrismGradientStopEdits::ReadClipboard(Pasted))
	{
		Notify(LOCTEXT("NothingToPaste", "The clipboard holds no gradient stops. Copy them in a gradient window first."), false);
		return;
	}
	const FText Description = bReplace ? LOCTEXT("ReplaceStopsStep", "Paste Gradient Stops in Place of All") : LOCTEXT("PasteStopsStep", "Paste Gradient Stops");
	Session->Edit(Description, [&Pasted, bReplace](FPrismGradientEdit& Gradient)
	{
		if (bReplace)
		{
			Gradient.Stops.Reset();
		}
		Gradient.Selected.Reset();
		for (const FPrismGradientStop& Stop : Pasted)
		{
			Gradient.Selected.Add(Gradient.Stops.Add(Stop));
		}
	});
}

#undef LOCTEXT_NAMESPACE
