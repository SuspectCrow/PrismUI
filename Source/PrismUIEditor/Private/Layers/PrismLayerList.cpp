#include "Layers/PrismLayerList.h"

#include "DetailWidgetRow.h"
#include "DragAndDrop/DecoratedDragDropOp.h"
#include "IDetailChildrenBuilder.h"
#include "IDetailDragDropHandler.h"
#include "IDetailPropertyRow.h"
#include "PropertyHandle.h"
#include "ScopedTransaction.h"

#define LOCTEXT_NAMESPACE "PrismLayerList"

namespace PrismLayerListPrivate
{
	/** On the layers of such a list, for the row they get later. */
	const FName LastOnTopMark(TEXT("PrismLastOnTop"));

	class FLayerDragOp : public FDecoratedDragDropOp
	{
	public:
		DRAG_DROP_OPERATOR_TYPE(FPrismLayerDragOp, FDecoratedDragDropOp)

		explicit FLayerDragOp(const TSharedRef<IPropertyHandle>& InLayer)
			: Layer(InLayer)
		{
		}

		/** Not in the constructor: what is shown beside the mouse holds on to this object, which has to exist first. */
		void Init(const FText& Title)
		{
			MouseCursor = EMouseCursor::GrabHandClosed;
			CurrentHoverText = Title;
			SetupDefaults();
			Construct();
		}

		TSharedRef<IPropertyHandle> Layer;
	};

	/** The panel's own dragging takes a lower row for a later element, which is the other way round here. */
	class FLayerDragHandler : public IDetailDragDropHandler
	{
	public:
		FLayerDragHandler(const TSharedRef<IPropertyHandle>& InLayer, const TSharedRef<SWidget>& InLine)
			: Layer(InLayer)
			, Line(InLine)
		{
		}

		virtual TSharedPtr<FDragDropOperation> CreateDragDropOperation() const override
		{
			const TSharedPtr<IPropertyHandle> Array = Layer->GetParentHandle();
			const TSharedRef<FLayerDragOp> Operation = MakeShared<FLayerDragOp>(Layer);
			Operation->Init(Array.IsValid() ? Array->GetPropertyDisplayName() : FText::GetEmpty());
			return Operation;
		}

		virtual bool AcceptDrop(const FDragDropEvent& Event, EItemDropZone Zone) const override
		{
			const TSharedPtr<FLayerDragOp> Operation = Event.GetOperationAs<FLayerDragOp>();
			return Operation.IsValid() && FPrismLayerList::Move(Operation->Layer, Layer, Zone);
		}

		virtual TOptional<EItemDropZone> CanAcceptDrop(const FDragDropEvent& Event, EItemDropZone Zone) const override
		{
			const TSharedPtr<FLayerDragOp> Operation = Event.GetOperationAs<FLayerDragOp>();
			const TSharedPtr<SWidget> Widget = Line.Pin();
			if (!Operation.IsValid() || !Widget.IsValid())
			{
				return TOptional<EItemDropZone>();
			}
			// The zone given here has a middle part. A layer goes above or below, so the row's middle divides the two.
			const FGeometry& Geometry = Widget->GetTickSpaceGeometry();
			const EItemDropZone Half = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()).Y < Geometry.GetLocalSize().Y * 0.5f
				? EItemDropZone::AboveItem : EItemDropZone::BelowItem;
			return FPrismLayerList::CanMove(*Operation->Layer, *Layer, Half) ? Half : TOptional<EItemDropZone>();
		}

	private:
		TSharedRef<IPropertyHandle> Layer;
		TWeakPtr<SWidget> Line;
	};

	/** Where in the array a layer goes: above in the panel is after in the array. */
	int32 GetNewIndex(int32 From, int32 Target, EItemDropZone Zone)
	{
		const int32 Before = Zone == EItemDropZone::AboveItem ? Target + 1 : Target;
		// Taking it out moves everything after it one back.
		return From < Before ? Before - 1 : Before;
	}
}

FPrismLayerList::FPrismLayerList(const TSharedRef<IPropertyHandle>& InArray, const FText& InTitle, const TSharedRef<SWidget>& InHeader)
	: Array(InArray)
	, Layers(InArray->AsArray())
	, Title(InTitle)
	, Header(InHeader)
{
	check(Layers.IsValid());
	NumChangedHandle = Layers->SetOnNumElementsChanged(FSimpleDelegate::CreateLambda([this]() { OnRebuildChildren.ExecuteIfBound(); }));
}

FPrismLayerList::~FPrismLayerList()
{
	Layers->UnregisterOnNumElementsChanged(NumChangedHandle);
}

void FPrismLayerList::GenerateHeaderRowContent(FDetailWidgetRow& NodeRow)
{
	FUIAction Copy, Paste;
	Array->CreateDefaultPropertyCopyPasteActions(Copy, Paste);
	NodeRow
	.FilterString(Title)
	.PropertyHandleList({ Array })
	.CopyAction(Copy)
	.PasteAction(Paste)
	.WholeRowContent()
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Center)
	[
		Header
	];
}

void FPrismLayerList::GenerateChildContent(IDetailChildrenBuilder& ChildrenBuilder)
{
	uint32 Num = 0;
	Layers->GetNumElements(Num);
	for (int32 Index = static_cast<int32>(Num) - 1; Index >= 0; --Index)
	{
		const TSharedRef<IPropertyHandle> Layer = Layers->GetElement(Index);
		Layer->SetInstanceMetaData(PrismLayerListPrivate::LastOnTopMark, FString());
		ChildrenBuilder.AddProperty(Layer);
	}
}

void FPrismLayerList::SetDragging(FDetailWidgetRow& Row, const TSharedRef<IPropertyHandle>& Layer, const TSharedRef<SWidget>& Line)
{
	if (Layer->GetInstanceMetaData(PrismLayerListPrivate::LastOnTopMark))
	{
		Row.DragDropHandler(MakeShared<PrismLayerListPrivate::FLayerDragHandler>(Layer, Line));
	}
}

bool FPrismLayerList::CanMove(const IPropertyHandle& Layer, const IPropertyHandle& Target, EItemDropZone Zone)
{
	const TSharedPtr<IPropertyHandle> From = Layer.GetParentHandle();
	const TSharedPtr<IPropertyHandle> To = Target.GetParentHandle();
	if (!From.IsValid() || !To.IsValid() || !From->IsSamePropertyNode(To) || From->IsEditConst())
	{
		return false;
	}
	const int32 Index = Layer.GetIndexInArray();
	return Index != PrismLayerListPrivate::GetNewIndex(Index, Target.GetIndexInArray(), Zone);
}

bool FPrismLayerList::Move(const TSharedRef<IPropertyHandle>& Layer, const TSharedRef<IPropertyHandle>& Target, EItemDropZone Zone)
{
	if (!CanMove(*Layer, *Target, Zone))
	{
		return false;
	}
	const TSharedRef<IPropertyHandle> Parent = Layer->GetParentHandle().ToSharedRef();
	const int32 Index = Layer->GetIndexInArray();
	const int32 NewIndex = PrismLayerListPrivate::GetNewIndex(Index, Target->GetIndexInArray(), Zone);
	// The steps of the panel's own dragging.
	const FScopedTransaction Transaction(LOCTEXT("MoveLayer", "Move Layer"));
	Parent->NotifyPreChange();
	Parent->AsArray()->MoveElementTo(Index, NewIndex);
	Parent->NotifyPostChange(EPropertyChangeType::ArrayMove);
	Parent->NotifyFinishedChangingProperties();
	return true;
}

#undef LOCTEXT_NAMESPACE
