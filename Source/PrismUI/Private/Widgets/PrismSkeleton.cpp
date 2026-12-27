#include "Widgets/PrismSkeleton.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/PanelSlot.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTheme.h"
#include "Slate/SPrismSkeleton.h"
#include "Widgets/SNullWidget.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismSkeleton::UPrismSkeleton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetVisibilityInternal(ESlateVisibility::SelfHitTestInvisible);
}

const FPrismSkeletonLook& UPrismSkeleton::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

TSharedRef<SWidget> UPrismSkeleton::RebuildWidget()
{
	MySkeleton = SNew(SPrismSkeleton);
	if (GetChildrenCount() > 0)
	{
		UWidget* Child = GetContentSlot()->Content;
		MySkeleton->SetContent(Child ? Child->TakeWidget() : SNullWidget::NullWidget);
	}
	ThemeBinding.Bind(this);
	return MySkeleton.ToSharedRef();
}

void UPrismSkeleton::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	if (!MySkeleton.IsValid())
	{
		return;
	}
	ApplyLook();
	MySkeleton->SetMinSize(MinSize);
	MySkeleton->SetActive(bActive);
}

void UPrismSkeleton::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MySkeleton.Reset();
}

void UPrismSkeleton::OnSlotAdded(UPanelSlot* InSlot)
{
	if (MySkeleton.IsValid() && InSlot)
	{
		MySkeleton->SetContent(InSlot->Content ? InSlot->Content->TakeWidget() : SNullWidget::NullWidget);
	}
}

void UPrismSkeleton::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (MySkeleton.IsValid())
	{
		MySkeleton->SetContent(SNullWidget::NullWidget);
	}
}

void UPrismSkeleton::ApplyLook()
{
	if (!MySkeleton.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismSkeletonLook& Source = GetEffectiveLook();

	FPrismSkeletonParams Params;
	Params.Color = Source.Color.Resolve(Theme);
	Params.HighlightColor = Source.HighlightColor.Resolve(Theme);
	Params.CornerRadii = Source.CornerRadius.Resolve(Theme);
	Params.Shape = Shape;
	// The blocks themselves say that content is coming.
	Params.Motion = PrismMotion::IsReduced() ? EPrismSkeletonMotion::None : Source.Motion;
	Params.CycleTime = Source.CycleTime;
	Params.ShimmerWidth = Source.ShimmerWidth;
	MySkeleton->SetParams(Params);
}

void UPrismSkeleton::HandleThemeChanged()
{
	ApplyLook();
}

void UPrismSkeleton::SetActive(bool bInActive)
{
	bActive = bInActive;
	if (MySkeleton.IsValid())
	{
		MySkeleton->SetActive(bActive);
	}
}

void UPrismSkeleton::SetSkeletonsActive(UWidget* Root, bool bInActive)
{
	if (!IsValid(Root))
	{
		return;
	}
	const auto Visit = [bInActive](UWidget* Widget)
	{
		if (UPrismSkeleton* Skeleton = Cast<UPrismSkeleton>(Widget))
		{
			Skeleton->SetActive(bInActive);
		}
	};
	// A user widget's own tree, and the trees of user widgets placed in it.
	const auto VisitUserWidget = [&Visit](UUserWidget* UserWidget)
	{
		if (UserWidget->WidgetTree)
		{
			UserWidget->WidgetTree->ForEachWidgetAndDescendants(Visit);
		}
	};

	if (UUserWidget* UserRoot = Cast<UUserWidget>(Root))
	{
		VisitUserWidget(UserRoot);
		return;
	}
	// The engine's walk visits the children only, not the widget it starts from.
	Visit(Root);
	UWidgetTree::ForWidgetAndChildren(Root, [&Visit, &VisitUserWidget](UWidget* Widget)
	{
		Visit(Widget);
		if (UUserWidget* UserWidget = Cast<UUserWidget>(Widget))
		{
			VisitUserWidget(UserWidget);
		}
	});
}

void UPrismSkeleton::SetShape(EPrismSkeletonShape InShape)
{
	if (Shape != InShape)
	{
		Shape = InShape;
		ApplyLook();
	}
}

void UPrismSkeleton::SetMinSize(FVector2D InMinSize)
{
	MinSize = FVector2D::Max(InMinSize, FVector2D::ZeroVector);
	if (MySkeleton.IsValid())
	{
		MySkeleton->SetMinSize(MinSize);
	}
}

void UPrismSkeleton::SetStyle(UPrismSkeletonStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		ApplyLook();
	}
}

void UPrismSkeleton::SetLook(const FPrismSkeletonLook& InLook)
{
	Look = InLook;
	ApplyLook();
}

void UPrismSkeleton::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		ApplyLook();
	}
}

#if WITH_EDITOR
const FText UPrismSkeleton::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
