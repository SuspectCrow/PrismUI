#include "Widgets/PrismReveal.h"

#include "Components/PanelSlot.h"
#include "Core/PrismThemeRegistry.h"
#include "Slate/SPrismReveal.h"
#include "Widgets/SNullWidget.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismReveal::UPrismReveal(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetVisibilityInternal(ESlateVisibility::SelfHitTestInvisible);
}

TSharedRef<SWidget> UPrismReveal::RebuildWidget()
{
	MyReveal = SNew(SPrismReveal).Open(bOpen);
	if (UWidget* Child = GetContent())
	{
		MyReveal->SetContent(Child->TakeWidget());
	}
	ThemeBinding.Bind(this);
	return MyReveal.ToSharedRef();
}

void UPrismReveal::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (MyReveal.IsValid())
	{
		ApplyContentPadding();
		ApplyOpen(/*bAnimate*/ false);
	}
}

void UPrismReveal::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyReveal.Reset();
}

void UPrismReveal::OnSlotAdded(UPanelSlot* InSlot)
{
	if (MyReveal.IsValid() && InSlot)
	{
		MyReveal->SetContent(InSlot->Content ? InSlot->Content->TakeWidget() : SNullWidget::NullWidget);
	}
}

void UPrismReveal::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (MyReveal.IsValid())
	{
		MyReveal->SetContent(SNullWidget::NullWidget);
	}
}

void UPrismReveal::SetOpen(bool bInOpen, bool bAnimate)
{
	bOpen = bInOpen;
	ApplyOpen(bAnimate);
}

bool UPrismReveal::IsOpeningOrClosing() const
{
	return MyReveal.IsValid() && MyReveal->IsAnimating();
}

void UPrismReveal::SetContentPadding(const FMargin& InPadding)
{
	SetContentPadding(InPadding, FPrismSideTokens());
}

void UPrismReveal::SetContentPadding(const FMargin& InPadding, const FPrismSideTokens& InTokens)
{
	if (ContentPadding != InPadding || ContentPaddingTokens != InTokens)
	{
		ContentPadding = InPadding;
		ContentPaddingTokens = InTokens;
		ApplyContentPadding();
	}
}

void UPrismReveal::SetContentPaddingTokens(const FPrismSideTokens& InTokens)
{
	SetContentPadding(ContentPadding, InTokens);
}

void UPrismReveal::HandleThemeChanged()
{
	ApplyContentPadding();
}

void UPrismReveal::ApplyContentPadding()
{
	if (MyReveal.IsValid())
	{
		MyReveal->SetContentPadding(ContentPaddingTokens.Resolve(FPrismThemeRegistry::ResolveTheme(this), ContentPadding));
	}
}

void UPrismReveal::ApplyOpen(bool bAnimate)
{
	if (!MyReveal.IsValid())
	{
		return;
	}
	FPrismResolvedTransition Motion;
	if (bAnimate && !IsDesignTime() && MyReveal->HasBeenPainted())
	{
		Transition.Resolve(FPrismThemeRegistry::ResolveTheme(this), Motion);
	}
	MyReveal->SetOpen(bOpen || bOpenForDesigner, Motion);
}

#if WITH_EDITOR
const FText UPrismReveal::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}

void UPrismReveal::OnDescendantSelectedByDesigner(UWidget* DescendantWidget)
{
	bOpenForDesigner = true;
	ApplyOpen(/*bAnimate*/ false);
}

void UPrismReveal::OnDescendantDeselectedByDesigner(UWidget* DescendantWidget)
{
	bOpenForDesigner = false;
	ApplyOpen(/*bAnimate*/ false);
}
#endif

#undef LOCTEXT_NAMESPACE
