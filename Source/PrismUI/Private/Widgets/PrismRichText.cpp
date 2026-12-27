#include "Widgets/PrismRichText.h"

#include "Core/PrismTheme.h"
#include "PrismUIModule.h"
#include "Slate/PrismRichTextTags.h"
#include "Styles/PrismBuiltInStyles.h"
#include "Widgets/Text/SRichTextBlock.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismRichText::UPrismRichText(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The engine's rich text is Self Hit Test Invisible: the text lets clicks through, its links (child widgets) take them.
	LinkLook = PrismBuiltInStyles::GetLinkLook();
}

void UPrismRichText::SetLinkLook(const FPrismInteractiveLook& InLook)
{
	LinkLook = InLook;
	if (MyRichTextBlock.IsValid())
	{
		MyRichTextBlock->Refresh();
	}
}

void UPrismRichText::HandleLinkClicked(FName LinkId)
{
	UE_LOG(LogPrismUI, Log, TEXT("[RichText] LinkClicked Widget=%s Id=%s"), *GetName(), *LinkId.ToString());
	OnLinkClicked.Broadcast(LinkId);
}

TSharedRef<SWidget> UPrismRichText::RebuildWidget()
{
	ThemeBinding.Bind(this);
	ReportedProblems.Reset();
	return Super::RebuildWidget();
}

void UPrismRichText::SynchronizeProperties()
{
	// After the base class: CommonUI sets its own default style there, and a typography replaces it.
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	ApplyTheme();
}

void UPrismRichText::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

void UPrismRichText::CreateDecorators(TArray<TSharedRef<ITextDecorator>>& OutDecorators)
{
	Super::CreateDecorators(OutDecorators);
	OutDecorators.Add(PrismRichTextTags::MakeLinkDecorator(*this));
	OutDecorators.Add(PrismRichTextTags::MakeIconDecorator(*this));
	// Last: it takes every tag the others did not.
	OutDecorators.Add(PrismRichTextTags::MakeStyleDecorator(*this));
}

void UPrismRichText::ApplyTheme()
{
	// Tags start from the default style, which exists once the Slate widget does; SynchronizeProperties comes then.
	if (!MyRichTextBlock.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	FPrismResolvedTypography Resolved;
	const FName ActiveTypography = GetEffectiveTypography();
	if (!ActiveTypography.IsNone() && Theme->ResolveTypography(ActiveTypography, Resolved))
	{
		FTextBlockStyle NewStyle = GetCurrentDefaultTextStyle();
		NewStyle.SetFont(Resolved.Font);
		switch (GetEffectiveColorMode())
		{
		case EPrismTextColorMode::Custom:
			NewStyle.SetColorAndOpacity(GetEffectiveTextColor().Resolve(Theme));
			break;
		case EPrismTextColorMode::Inherit:
			NewStyle.SetColorAndOpacity(FSlateColor::UseForeground());
			break;
		default:
			// Theme, and Gradient, which rich text does not draw.
			NewStyle.SetColorAndOpacity(Resolved.bHasColor ? Resolved.Color : Theme->GetColor(TEXT("Text.Primary"), FLinearColor::White));
			break;
		}
		if (!bAppliedPrismDefault)
		{
			bAppliedPrismDefault = true;
			bSavedOverrideDefaultStyle = bOverrideDefaultStyle;
			SavedDefaultTextStyleOverride = GetDefaultTextStyleOverride();
		}
		// The same way CommonUI applies its style class: as the override, so its <text> tag starts from it too.
		SetDefaultTextStyle(NewStyle);
		if (!FMath::IsNearlyEqual(LineHeightPercentage, Resolved.LineHeightPercentage, 1.e-4f))
		{
			SetLineHeightPercentage(Resolved.LineHeightPercentage);
		}
		if (GetTransformPolicy() != Resolved.Transform)
		{
			SetTextTransformPolicy(Resolved.Transform);
		}
	}
	else if (bAppliedPrismDefault)
	{
		// None (or a token the theme lacks): the widget's own default style comes back.
		bAppliedPrismDefault = false;
		SetDefaultTextStyle(SavedDefaultTextStyleOverride);
		if (!bSavedOverrideDefaultStyle)
		{
			ClearAllDefaultStyleOverrides();
		}
	}
	// 0 without a text style: Resolved was not filled.
	HalfLeading = Resolved.HalfLeading;
	SyncMargin();
	PrismDefaultStyle = GetCurrentDefaultTextStyle();
	// The tags read the theme while the layout is made: make it again.
	MyRichTextBlock->Refresh();
}

void UPrismRichText::SyncMargin()
{
	if (MyRichTextBlock.IsValid())
	{
		const float Down = ApplyLineHeightToBottomLine ? HalfLeading : 0.f;
		MyRichTextBlock->SetMargin(FMargin(Margin.Left, Margin.Top + Down, Margin.Right, Margin.Bottom - Down));
	}
}

void UPrismRichText::OnMarginChanged(const FMargin& InMargin)
{
	Super::OnMarginChanged(InMargin);
	SyncMargin();
}

void UPrismRichText::OnApplyLineHeightToBottomLineChanged(bool InApplyLineHeightToBottomLine)
{
	Super::OnApplyLineHeightToBottomLineChanged(InApplyLineHeightToBottomLine);
	SyncMargin();
}

bool UPrismRichText::IsTypographyActive() const
{
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	FPrismResolvedTypography Resolved;
	const FName ActiveTypography = GetEffectiveTypography();
	return Theme && !ActiveTypography.IsNone() && Theme->ResolveTypography(ActiveTypography, Resolved);
}

void UPrismRichText::ReportMarkupProblem(const FString& Problem) const
{
	bool bAlreadyReported = false;
	ReportedProblems.Add(Problem, &bAlreadyReported);
	if (!bAlreadyReported)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[RichText] Markup Widget=%s %s"), *GetName(), *Problem);
	}
}

void UPrismRichText::HandleThemeChanged()
{
	ApplyTheme();
}

void UPrismRichText::SetTypography(FName InTypography)
{
	if (Typography != InTypography)
	{
		Typography = InTypography;
		ApplyTheme();
	}
}

void UPrismRichText::SetColorMode(EPrismTextColorMode InColorMode)
{
	if (ColorMode != InColorMode)
	{
		ColorMode = InColorMode;
		ApplyTheme();
	}
}

void UPrismRichText::SetTextColor(const FPrismColor& InColor)
{
	TextColor = InColor;
	ColorMode = EPrismTextColorMode::Custom;
	ApplyTheme();
}

void UPrismRichText::SetTextStyle(UPrismTextStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		ApplyTheme();
	}
}

void UPrismRichText::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		ApplyTheme();
	}
}

#if WITH_EDITOR
const FText UPrismRichText::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
