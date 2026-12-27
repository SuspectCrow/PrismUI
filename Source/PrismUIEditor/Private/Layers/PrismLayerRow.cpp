#include "Layers/PrismLayerRow.h"

#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "IDetailPropertyRow.h"
#include "Layers/PrismLayerList.h"
#include "Layout/PrismOpenRows.h"
#include "Layout/PrismRowParts.h"
#include "PropertyHandle.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "PrismLayerRow"

namespace PrismLayerRowPrivate
{
	constexpr float HiddenOpacity = 0.4f;
	constexpr float Gap = 4.f;
	/** The same in fills, strokes and shadows. */
	const FName VisibleMember(TEXT("bVisible"));

	bool IsVisible(const IPropertyHandle& Visible)
	{
		bool bVisible = true;
		return Visible.GetValue(bVisible) != FPropertyAccess::Success || bVisible;
	}

	TSharedRef<SWidget> MakeEye(const TSharedRef<IPropertyHandle>& Visible)
	{
		return PrismRowParts::MakeIconButton(
			TAttribute<const FSlateBrush*>::CreateLambda([Visible]() { return FAppStyle::GetBrush(IsVisible(*Visible) ? "Icons.Visible" : "Icons.Hidden"); }),
			LOCTEXT("EyeTip", "Show or hide this layer"),
			[Visible]() { Visible->SetValue(!IsVisible(*Visible)); });
	}

	TSharedPtr<IPropertyHandleArray> GetArray(const IPropertyHandle& Layer)
	{
		const TSharedPtr<IPropertyHandle> Parent = Layer.GetParentHandle();
		return Parent.IsValid() ? Parent->AsArray() : nullptr;
	}
}

bool PrismLayerRow::IsLayer(const IPropertyHandle& Handle)
{
	return Handle.GetIndexInArray() != INDEX_NONE && PrismLayerRowPrivate::GetArray(Handle).IsValid();
}

void PrismLayerRow::Set(FDetailWidgetRow& Row, const TSharedRef<IPropertyHandle>& Handle, const TSharedPtr<IPropertyUtilities>& Utilities, const FText& Search,
	TFunction<TSharedRef<SWidget>()> MakeMain)
{
	using namespace PrismLayerRowPrivate;
	const FPrismOpenRow Open(Handle, Utilities);
	const auto Delete = [Handle]()
	{
		if (const TSharedPtr<IPropertyHandleArray> Array = GetArray(*Handle))
		{
			Array->DeleteItem(Handle->GetIndexInArray());
		}
	};
	const auto MakeLine = [Handle, Open, Delete, MakeMain = MoveTemp(MakeMain)]() -> TSharedRef<SWidget>
	{
		const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		TAttribute<FLinearColor> Tint = FLinearColor::White;
		if (const TSharedPtr<IPropertyHandle> Visible = Handle->GetChildHandle(VisibleMember))
		{
			Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)[MakeEye(Visible.ToSharedRef())];
			Tint = TAttribute<FLinearColor>::CreateLambda([Visible]() { return FLinearColor(1.f, 1.f, 1.f, IsVisible(*Visible) ? 1.f : HiddenOpacity); });
		}
		Line->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetNoBrush())
			.Padding(0.f)
			.ColorAndOpacity(Tint)
			[
				MakeMain()
			]
		];
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Gap, 0.f, 0.f, 0.f)
		[
			PrismRowParts::MakeIconButton(
				TAttribute<const FSlateBrush*>::CreateLambda([Open]() { return FAppStyle::GetBrush(Open.IsOpen() ? "Icons.ChevronDown" : "Icons.ChevronRight"); }),
				LOCTEXT("OpenTip", "The layer's other settings"), [Open]() { Open.Toggle(); }, [Open]() { return Open.IsOpen(); })
		];
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			PrismRowParts::MakeDeleteButton(LOCTEXT("DeleteTip", "Delete this layer"), Delete)
		];
		return Line;
	};

	const TSharedRef<SWidget> Content = SNew(SPrismLazy, MakeLine);
	FPrismLayerList::SetDragging(Row, Handle, Content);
	Row
	.FilterString(Search)
	.ShouldAutoExpand(true)
	.WholeRowContent()
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Center)
	[
		Content
	];
	Row.AddCustomContextMenuAction(FUIAction(FExecuteAction::CreateLambda([Handle]()
	{
		if (const TSharedPtr<IPropertyHandleArray> Array = GetArray(*Handle))
		{
			Array->DuplicateItem(Handle->GetIndexInArray());
		}
	})), LOCTEXT("Duplicate", "Duplicate Layer"), LOCTEXT("DuplicateTip", "Adds a copy of this layer"), FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Duplicate"));
	Row.AddCustomContextMenuAction(FUIAction(FExecuteAction::CreateLambda(Delete)),
		LOCTEXT("Delete", "Delete Layer"), FText::GetEmpty(), FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Delete"));
}

TFunction<bool()> PrismLayerRow::MakeIsShown(const TSharedRef<IPropertyHandle>& Handle, const TSharedPtr<IPropertyUtilities>& Utilities, IDetailChildrenBuilder& Builder)
{
	return [Open = FPrismOpenRow(Handle, Utilities), Search = FPrismPanelSearch(Builder)]() { return Open.IsOpen() || Search.IsActive(); };
}

void PrismLayerRow::AddList(IDetailChildrenBuilder& Builder, const TSharedRef<IPropertyHandle>& Array, const FPrismLayerListArgs& Args)
{
	const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[PrismRowParts::MakeTitle(Args.Title)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			PrismRowParts::MakeIconButton(FAppStyle::GetBrush("Icons.Plus"), LOCTEXT("AddTip", "Add a layer"), [Array, bOnTop = !Args.bLastOnTop]()
			{
				if (const TSharedPtr<IPropertyHandleArray> Layers = Array->AsArray())
				{
					// On top, whichever end of the array that is.
					uint32 Num = 0;
					Layers->GetNumElements(Num);
					if (bOnTop && Num > 0)
					{
						Layers->Insert(0);
					}
					else
					{
						Layers->AddItem();
					}
				}
			})
		];
	if (Args.End.IsValid())
	{
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center)[Args.End.ToSharedRef()];
	}
	if (Args.bLastOnTop && Array->AsArray().IsValid())
	{
		Builder.AddCustomBuilder(MakeShared<FPrismLayerList>(Array, Args.Title, Line));
		return;
	}
	IDetailPropertyRow& Row = Builder.AddProperty(Array);
	Row.ShouldAutoExpand(true);
	Row.CustomWidget(/*bShowChildren*/ true)
	.FilterString(Args.Title)
	.WholeRowContent()
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Center)
	[
		Line
	];
}

#undef LOCTEXT_NAMESPACE
