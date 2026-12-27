#include "Widgets/PrismBadge.h"

#include "Core/PrismTheme.h"
#include "Rendering/PrismShapeDesc.h"
#include "Slate/SPrismShape.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismBadge::UPrismBadge(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// A badge sits on something to click; it must not take the click.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

const FPrismBadgeLook& UPrismBadge::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

TSharedRef<SWidget> UPrismBadge::RebuildWidget()
{
	SAssignNew(MyBox, SBox)
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SAssignNew(MyShape, SPrismShape)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SAssignNew(MyText, STextBlock)
		]
	];
	ThemeBinding.Bind(this);
	return MyBox.ToSharedRef();
}

void UPrismBadge::SetVisibility(ESlateVisibility InVisibility)
{
	Super::SetVisibility(InVisibility);
	OwnVisibility = ConvertSerializedVisibilityToRuntime(InVisibility);
	ApplyCount();
}

void UPrismBadge::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (MyBox.IsValid())
	{
		// The engine has just put the Visibility property there.
		OwnVisibility = MyBox->GetVisibility();
	}
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	ApplyLook();
	ApplyCount();
}

void UPrismBadge::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyBox.Reset();
	MyShape.Reset();
	MyText.Reset();
}

void UPrismBadge::HandleThemeChanged()
{
	ApplyLook();
}

void UPrismBadge::ApplyLook()
{
	if (!MyShape.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismBadgeLook& Source = GetEffectiveLook();

	FPrismShapeDesc Desc;
	Source.Background.Resolve(Theme, Desc);
	MyShape->SetShape(Desc);

	FPrismSizeConstraints Limits;
	if (bShowAsDot)
	{
		Limits.bOverrideWidth = Limits.bOverrideHeight = true;
		Limits.Width = Limits.Height = FMath::Max(Source.DotSize.Resolve(Theme), 0.f);
	}
	else
	{
		Limits.bOverrideMinWidth = Limits.bOverrideMinHeight = true;
		Limits.MinWidth = Limits.MinHeight = FMath::Max(Source.MinSize.Resolve(Theme), 0.f);
	}
	MyShape->SetSizeConstraints(Limits);
	MyShape->SetPadding(bShowAsDot ? FMargin() : Source.PaddingTokens.Resolve(Theme, Source.Padding));

	// Without the text style's line height: Slate adds it below the line, which would lift the number off the middle.
	FPrismResolvedTypography Typography;
	if (!Theme->ResolveTypography(Source.Typography, Typography))
	{
		Typography.Font = FCoreStyle::GetDefaultFontStyle("Bold", 9);
	}
	MyText->SetFont(Typography.Font);
	MyText->SetColorAndOpacity(Source.TextColor.Resolve(Theme));
	MyText->SetVisibility(bShowAsDot ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
}

void UPrismBadge::ApplyCount()
{
	if (!MyShape.IsValid())
	{
		return;
	}
	MyText->SetText(Count > MaxCount ? FText::Format(LOCTEXT("BadgeOverMax", "{0}+"), FText::AsNumber(MaxCount)) : FText::AsNumber(Count));
	// The designer keeps showing it at 0: something to see and select.
	if (!IsDesignTime())
	{
		MyBox->SetVisibility(Count > 0 ? OwnVisibility : EVisibility::Collapsed);
	}
}

void UPrismBadge::SetCount(int32 InCount)
{
	InCount = FMath::Max(InCount, 0);
	if (Count != InCount)
	{
		Count = InCount;
		ApplyCount();
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::Count);
	}
}

void UPrismBadge::SetMaxCount(int32 InMaxCount)
{
	InMaxCount = FMath::Max(InMaxCount, 1);
	if (MaxCount != InMaxCount)
	{
		MaxCount = InMaxCount;
		ApplyCount();
	}
}

void UPrismBadge::SetShowAsDot(bool bInShowAsDot)
{
	if (bShowAsDot != bInShowAsDot)
	{
		bShowAsDot = bInShowAsDot;
		ApplyLook();
	}
}

void UPrismBadge::SetStyle(UPrismBadgeStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		ApplyLook();
	}
}

void UPrismBadge::SetLook(const FPrismBadgeLook& InLook)
{
	Look = InLook;
	ApplyLook();
}

void UPrismBadge::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		ApplyLook();
	}
}

#if WITH_EDITOR
const FText UPrismBadge::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
