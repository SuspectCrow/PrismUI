#include "Widgets/PrismShapeBase.h"

#include "Core/PrismTheme.h"
#include "Core/PrismUISettings.h"
#include "Slate/SPrismShape.h"
#include "Widgets/SNullWidget.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismShapeBase::UPrismShapeBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsVariable = false;
	bPixelSnapping = GetDefault<UPrismUISettings>()->bPixelSnappingByDefault;
}

TSharedRef<SWidget> UPrismShapeBase::RebuildWidget()
{
	MyShape = SNew(SPrismShape);

	if (GetChildrenCount() > 0)
	{
		UWidget* Child = GetContentSlot()->Content;
		MyShape->SetContent(Child ? Child->TakeWidget() : SNullWidget::NullWidget);
	}

	ThemeBinding.Bind(this);
	return MyShape.ToSharedRef();
}

void UPrismShapeBase::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);

	if (!MyShape.IsValid())
	{
		return;
	}
	ApplyContentPadding();
	MyShape->SetHAlign(ContentHorizontalAlignment);
	MyShape->SetVAlign(ContentVerticalAlignment);
	MyShape->SetSizeConstraints(Size);
	MyShape->SetPixelSnapping(bPixelSnapping);
	ApplyAppearance(/*bAnimate*/ false);
}

void UPrismShapeBase::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyShape.Reset();
}

void UPrismShapeBase::OnSlotAdded(UPanelSlot* InSlot)
{
	if (MyShape.IsValid() && InSlot)
	{
		MyShape->SetContent(InSlot->Content ? InSlot->Content->TakeWidget() : SNullWidget::NullWidget);
	}
}

void UPrismShapeBase::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (MyShape.IsValid())
	{
		MyShape->SetContent(SNullWidget::NullWidget);
	}
}

void UPrismShapeBase::RefreshAppearance(bool bAnimate)
{
	if (MyShape.IsValid())
	{
		ApplyAppearance(bAnimate);
	}
}

void UPrismShapeBase::HandleThemeChanged()
{
	ApplyContentPadding();
	// A theme switch is not an interaction: the new colours appear at once.
	RefreshAppearance(/*bAnimate*/ false);
}

void UPrismShapeBase::SetContentPadding(FMargin InPadding)
{
	SetContentPadding(InPadding, FPrismSideTokens());
}

void UPrismShapeBase::SetContentPadding(const FMargin& InPadding, const FPrismSideTokens& InTokens)
{
	ContentPadding = InPadding;
	ContentPaddingTokens = InTokens;
	ApplyContentPadding();
}

void UPrismShapeBase::SetContentPaddingTokens(const FPrismSideTokens& InTokens)
{
	SetContentPadding(ContentPadding, InTokens);
}

void UPrismShapeBase::ApplyContentPadding()
{
	if (MyShape.IsValid())
	{
		MyShape->SetPadding(ContentPaddingTokens.Resolve(FPrismThemeRegistry::ResolveTheme(this), ContentPadding));
	}
}

void UPrismShapeBase::SetContentAlignment(EHorizontalAlignment InHorizontalAlignment, EVerticalAlignment InVerticalAlignment)
{
	ContentHorizontalAlignment = InHorizontalAlignment;
	ContentVerticalAlignment = InVerticalAlignment;
	if (MyShape.IsValid())
	{
		MyShape->SetHAlign(InHorizontalAlignment);
		MyShape->SetVAlign(InVerticalAlignment);
	}
}

void UPrismShapeBase::SetSizeConstraints(const FPrismSizeConstraints& InSize)
{
	Size = InSize;
	if (MyShape.IsValid())
	{
		MyShape->SetSizeConstraints(Size);
	}
}

void UPrismShapeBase::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		// Everything inside this widget resolves against the override too, so tell them all.
		FPrismThemeRegistry::BroadcastThemeChanged(this);
	}
}

#if WITH_EDITOR
const FText UPrismShapeBase::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
