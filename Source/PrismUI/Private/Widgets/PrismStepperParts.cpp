#include "Widgets/PrismStepperParts.h"

#include "Blueprint/WidgetTree.h"
#include "Core/PrismTheme.h"
#include "Slate/SPrismStepperPips.h"
#include "Styles/PrismStepperStyle.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismStepper.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismStepperPartsPrivate
{
	/** The arrow head is the indicator's chevron, which points down: a quarter turn makes it point sideways. */
	constexpr float QuarterTurn = 90.f;

	/** The look of the stepper a part belongs to. Its outer is the stepper, whichever tree the part came from. */
	const FPrismStepperLook& GetLookFor(const UWidget& Part)
	{
		static const FPrismStepperLook DefaultLook;
		const UPrismStepper* Stepper = Part.GetTypedOuter<UPrismStepper>();
		return Stepper ? Stepper->GetEffectiveLook() : DefaultLook;
	}
}

//~ UPrismStepperArrow

UPrismStepperArrow::UPrismStepperArrow(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The step it makes has the sound.
	Sounds.Click = NAME_None;
}

void UPrismStepperArrow::BuildDefaultWidgetTree()
{
	UPrismStateShape* NewBackground = WidgetTree->ConstructWidget<UPrismStateShape>(UPrismStateShape::StaticClass(), TEXT("Background"));
	UPrismIndicator* NewArrowHead = WidgetTree->ConstructWidget<UPrismIndicator>(UPrismIndicator::StaticClass(), TEXT("ArrowHead"));
	NewArrowHead->SetKind(EPrismIndicatorKind::Chevron);
	// No look of its own: the arrow head takes the content colour of the button around it, state by state.
	NewArrowHead->SetLook(FPrismInteractiveLook());
	NewBackground->SetContentAlignment(HAlign_Center, VAlign_Center);
	NewBackground->SetContent(NewArrowHead);

	WidgetTree->RootWidget = NewBackground;
	Background = NewBackground;
	ArrowHead = NewArrowHead;
}

bool UPrismStepperArrow::UsesForegroundColor() const
{
	return !PrismNativeTree::IsNativeClass(*this);
}

void UPrismStepperArrow::SetPointsRight(bool bInPointsRight)
{
	bPointsRight = bInPointsRight;
	RefreshStyle();
}

void UPrismStepperArrow::RefreshStyle()
{
	const FPrismStepperLook& Look = PrismStepperPartsPrivate::GetLookFor(*this);
	const auto SetSquare = [](UPrismStateShape& Shape, float Side)
	{
		FPrismSizeConstraints Constraints = Shape.GetSizeConstraints();
		Constraints.bOverrideWidth = true;
		Constraints.Width = Side;
		Constraints.bOverrideHeight = true;
		Constraints.Height = Side;
		Shape.SetSizeConstraints(Constraints);
	};
	if (Background)
	{
		Background->SetLook(Look.Arrow);
		SetSquare(*Background, Look.ArrowSize);
	}
	if (ArrowHead)
	{
		SetSquare(*ArrowHead, Look.ArrowHeadSize.Resolve(FPrismThemeRegistry::ResolveTheme(this)));
		ArrowHead->SetRenderTransformAngle(bPointsRight ? -PrismStepperPartsPrivate::QuarterTurn : PrismStepperPartsPrivate::QuarterTurn);
	}
}

void UPrismStepperArrow::ApplyStates(EPrismWidgetState States, bool bAnimate)
{
	// The designer shows preview states only; an arrow with nothing left on its side should look so there too.
	if (IsDesignTime() && !IsInteractionEnabled())
	{
		EnumAddFlags(States, EPrismWidgetState::Disabled);
	}
	if (Background)
	{
		Background->SetStateFlags(States, bAnimate);
	}
}

//~ UPrismStepperPips

UPrismStepperPips::UPrismStepperPips(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

TSharedRef<SWidget> UPrismStepperPips::RebuildWidget()
{
	MyPips = SNew(SPrismStepperPips);
	return MyPips.ToSharedRef();
}

void UPrismStepperPips::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (MyPips.IsValid())
	{
		MyPips->SetLook(PipSize, Spacing, Color, SelectedColor);
		MyPips->SetPosition(Count, Selected);
	}
}

void UPrismStepperPips::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyPips.Reset();
}

void UPrismStepperPips::SetPosition(int32 InCount, int32 InSelected)
{
	Count = InCount;
	Selected = InSelected;
	if (MyPips.IsValid())
	{
		MyPips->SetPosition(Count, Selected);
	}
}

void UPrismStepperPips::ApplyLook(const FPrismStepperLook& Look)
{
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	PipSize = Look.PipSize;
	Spacing = Look.PipSpacing;
	Color = Look.PipColor.Resolve(Theme);
	SelectedColor = Look.SelectedPipColor.Resolve(Theme);
	if (MyPips.IsValid())
	{
		MyPips->SetLook(PipSize, Spacing, Color, SelectedColor);
	}
}

#if WITH_EDITOR
const FText UPrismStepperPips::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
