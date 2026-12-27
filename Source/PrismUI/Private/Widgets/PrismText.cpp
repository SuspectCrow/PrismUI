#include "Widgets/PrismText.h"

#include "Core/PrismTheme.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PrismUIModule.h"
#include "Rendering/PrismGradientRamp.h"
#include "Rendering/PrismShapeDesc.h"
#include "Slate/SPrismTextBlock.h"
#include "Slate/SPrismTextShadow.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SInvalidationPanel.h"
#include "Widgets/SOverlay.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismText::UPrismText(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

TSharedRef<SWidget> UPrismText::RebuildWidget()
{
	// UTextBlock::RebuildWidget, with Prism's own text block: it tells a gradient material where the text's box is.
	SAssignNew(MyPrismTextBlock, SPrismTextBlock)
		.SimpleTextMode(bSimpleTextMode)
		.OnAllFontFacesFinishLoading(OnAllFontFacesFinishLoading.IsBound()
			? FSimpleDelegate::CreateUObject(this, &UPrismText::SlateHandleAllFontFacesFinishLoading) : FSimpleDelegate());
	MyTextBlock = MyPrismTextBlock;
	TSharedRef<SWidget> Widget = MyPrismTextBlock.ToSharedRef();
	if (bWrapWithInvalidationPanel && !IsDesignTime())
	{
		Widget = SNew(SInvalidationPanel)
			[
				Widget
			];
	}
	ThemeBinding.Bind(this);
	bReportedMissingShadowLayer = false;

	// The shadow layers exist only when there are shadow entries: plain text stays a bare text block. The designer
	// always gets them, so shadows can be tried out without rebuilding the preview. The inner layer is collapsed, and
	// costs no layout, while there are no inner shadows.
	if (GetEffectiveEffects().HasShadowEntries() || IsDesignTime())
	{
		SAssignNew(MyShadowBlock, SPrismTextShadow)
			.SimpleTextMode(bSimpleTextMode);
		MyInnerShadowBlock = PrismTextShadow::MakeInnerShadowLayer(bSimpleTextMode);
		Widget = SNew(SOverlay)
			+ SOverlay::Slot()
			[
				MyShadowBlock.ToSharedRef()
			]
			+ SOverlay::Slot()
			[
				Widget
			]
			+ SOverlay::Slot()
			[
				MyInnerShadowBlock.ToSharedRef()
			];
	}

	// The designer always gets the box, so the alignment can be tried out without rebuilding the preview.
	if (TextVerticalAlignment != VAlign_Fill || IsDesignTime())
	{
		return SAssignNew(MyAlignmentBox, SBox)
			.VAlign(TextVerticalAlignment)
			[
				Widget
			];
	}
	return Widget;
}

void UPrismText::SynchronizeProperties()
{
	// Resolve first, so the base class pushes the resolved font and colour to Slate in the same pass.
	ApplyTypography();
	Super::SynchronizeProperties();
	SyncMargin();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	if (MyAlignmentBox.IsValid())
	{
		MyAlignmentBox->SetVAlign(TextVerticalAlignment);
	}
	// Any property may have changed (the designer calls this after every edit); it is not called every frame.
	SyncShadowLayout();
}

void UPrismText::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyAlignmentBox.Reset();
	MyPrismTextBlock.Reset();
	MyShadowBlock.Reset();
	MyInnerShadowBlock.Reset();
}

void UPrismText::ApplyTypography()
{
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismTextEffects& ActiveEffects = GetEffectiveEffects();

	FPrismResolvedTypography Resolved;
	const bool bHasStyle = ResolveActiveTypography(*Theme, Resolved);

	// Without a text style the widget's own font stays, less a material this text put there for an earlier effect. A
	// gradient takes the place of the effects' material.
	UMaterialInstanceDynamic* Gradient = UpdateGradientMaterial(Theme);
	UObject* LetterMaterial = Gradient ? static_cast<UObject*>(Gradient) : ActiveEffects.Material.Get();
	FSlateFontInfo NewFont = bHasStyle ? Resolved.Font : GetFont();
	if (NewFont.FontMaterial != nullptr && NewFont.FontMaterial == AppliedFontMaterial.Get())
	{
		NewFont.FontMaterial = nullptr;
	}
	if (LetterMaterial)
	{
		NewFont.FontMaterial = LetterMaterial;
	}
	AppliedFontMaterial = LetterMaterial;

	// Every setter below reaches Slate and invalidates layout, so call them only for what really changed.
	if (GetFont() != NewFont)
	{
		SetFont(NewFont);
	}
	if (bHasStyle)
	{
		if (!FMath::IsNearlyEqual(LineHeightPercentage, Resolved.LineHeightPercentage, 1.e-4f))
		{
			SetLineHeightPercentage(Resolved.LineHeightPercentage);
		}
		if (GetTextTransformPolicy() != Resolved.Transform)
		{
			SetTextTransformPolicy(Resolved.Transform);
		}
	}
	float NewLineOffset = 0.f;
	if (bHasStyle)
	{
		// The engine's own shadow, 1 px down by default, also adds room below the line, even while it is transparent.
		NewLineOffset = Resolved.HalfLeading + 0.5f * FMath::Max(static_cast<float>(GetShadowOffset().Y), 0.f) * Resolved.LineHeightPercentage;
	}
	if (!FMath::IsNearlyEqual(LineOffset, NewLineOffset, 1.e-3f))
	{
		LineOffset = NewLineOffset;
		SyncMargin();
	}

	FSlateColor NewColor = GetColorAndOpacity();
	// Slate multiplies the material by the text's colour: white shows the gradient as it is. A gradient that cannot be
	// drawn (no stops, no material) leaves the theme's colour.
	const EPrismTextColorMode ActiveColorMode = GetActiveColorMode(GetEffectiveColorMode(), Gradient != nullptr);
	// Theme without a text style has nothing of the theme to apply: the widget's own colour stays.
	if (DoesColorModeSetColor(ActiveColorMode, bHasStyle))
	{
		switch (ActiveColorMode)
		{
		case EPrismTextColorMode::Gradient:
			NewColor = FSlateColor(FLinearColor::White);
			break;
		case EPrismTextColorMode::Custom:
			NewColor = FSlateColor(GetEffectiveTextColor().Resolve(Theme));
			break;
		case EPrismTextColorMode::Inherit:
			NewColor = FSlateColor::UseForeground();
			break;
		default:
			NewColor = FSlateColor(Resolved.bHasColor ? Resolved.Color : Theme->GetColor(TEXT("Text.Primary"), FLinearColor::White));
			break;
		}
	}
	if (GetColorAndOpacity() != NewColor)
	{
		SetColorAndOpacity(NewColor);
	}

	TArray<FPrismResolvedTextShadow> Shadows;
	ActiveEffects.ResolveShadows(Theme, Shadows);
	if (MyShadowBlock.IsValid())
	{
		MyShadowBlock->SetShadows(Shadows);
		// The first inner shadow makes the inner layer's material, which goes into its font.
		SyncShadowFonts();
	}
	else if (ActiveEffects.HasShadowEntries() && MyTextBlock.IsValid() && !bReportedMissingShadowLayer)
	{
		bReportedMissingShadowLayer = true;
		UE_LOG(LogPrismUI, Warning, TEXT("[Text] Shadows Widget=%s Result=NoShadowLayer: built without shadow entries, so "
			"the shadows show once it is rebuilt. Give it a hidden shadow in the designer to switch shadows at run time."), *GetName());
	}
}

bool UPrismText::IsTypographyActive() const
{
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	FPrismResolvedTypography Resolved;
	return Theme && ResolveActiveTypography(*Theme, Resolved);
}

bool UPrismText::IsColorSetByPrism() const
{
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	if (!Theme)
	{
		return false;
	}
	FPrismResolvedTypography Resolved;
	return DoesColorModeSetColor(GetActiveColorMode(GetEffectiveColorMode(), CanDrawGradient(*Theme)), ResolveActiveTypography(*Theme, Resolved));
}

bool UPrismText::ResolveActiveTypography(const UPrismTheme& Theme, FPrismResolvedTypography& OutResolved) const
{
	const FName ActiveTypography = GetEffectiveTypography();
	return !ActiveTypography.IsNone() && Theme.ResolveTypography(ActiveTypography, OutResolved);
}

bool UPrismText::CanDrawGradient(const UPrismTheme& Theme) const
{
	FPrismPaint Paint;
	return GetEffectiveColorMode() == EPrismTextColorMode::Gradient && GetEffectiveTextGradient().Resolve(&Theme, Paint)
		&& (GradientMaterial || PrismGradientRamp::GetTextMaterial());
}

EPrismTextColorMode UPrismText::GetActiveColorMode(EPrismTextColorMode Mode, bool bGradientDrawn)
{
	if (Mode == EPrismTextColorMode::Gradient)
	{
		return bGradientDrawn ? EPrismTextColorMode::Gradient : EPrismTextColorMode::Theme;
	}
	return Mode;
}

UMaterialInstanceDynamic* UPrismText::UpdateGradientMaterial(const UPrismTheme* Theme)
{
	FPrismPaint Paint;
	UMaterialInstanceDynamic* Material = nullptr;
	if (GetEffectiveColorMode() == EPrismTextColorMode::Gradient && GetEffectiveTextGradient().Resolve(Theme, Paint))
	{
		if (!GradientMaterial)
		{
			if (UMaterialInterface* Parent = PrismGradientRamp::GetTextMaterial())
			{
				// Transient: it can reach the font property, and a saved widget must not point at it.
				GradientMaterial = UMaterialInstanceDynamic::Create(Parent, this);
				GradientMaterial->SetFlags(RF_Transient);
			}
		}
		if (GradientMaterial)
		{
			PrismGradientRamp::ApplyToTextMaterial(*GradientMaterial, Paint);
			Material = GradientMaterial;
		}
	}
	if (MyPrismTextBlock.IsValid())
	{
		MyPrismTextBlock->SetBoxMaterial(Material);
	}
	return Material;
}

void UPrismText::SyncShadowLayer()
{
	if (!MyShadowBlock.IsValid() || !MyInnerShadowBlock.IsValid())
	{
		return;
	}
	SyncShadowText();
	SyncShadowFonts();
	// The same layout as the text block, on both layers.
	const auto SyncLayout = [this](STextBlock& Layer)
	{
		Layer.SetOverflowPolicy(GetTextOverflowPolicy());
		SynchronizeTextLayoutProperties(Layer);
		Layer.SetMargin(MyTextBlock.IsValid() ? MyTextBlock->GetMargin() : Margin);
		// Set Auto Wrap Text, Set Text Transform Policy and Set Shadow Offset reach only the text block, so the layers
		// read them. Bound after the line above, which sets Auto Wrap Text to a fixed value.
		Layer.SetAutoWrapText(TAttribute<bool>::Create(TAttribute<bool>::FGetter::CreateUObject(this, &UPrismText::GetShadowAutoWrapText)));
		Layer.SetTransformPolicy(TAttribute<ETextTransformPolicy>::Create(
			TAttribute<ETextTransformPolicy>::FGetter::CreateUObject(this, &UPrismText::GetShadowTransformPolicy)));
		Layer.SetShadowOffset(TAttribute<FVector2D>::Create(
			TAttribute<FVector2D>::FGetter::CreateUObject(this, &UPrismText::GetShadowLayerEngineOffset)));
	};
	SyncLayout(*MyShadowBlock);
	SyncLayout(*MyInnerShadowBlock);
}

void UPrismText::SyncMargin()
{
	if (!MyTextBlock.IsValid())
	{
		return;
	}
	// A margin above and as much less below: the letters move, the text's size stays. With the engine's Apply Line Height
	// to Bottom Line off there is no room below the last line to share.
	const float Down = ApplyLineHeightToBottomLine ? LineOffset : 0.f;
	const FMargin SlateMargin(Margin.Left, Margin.Top + Down, Margin.Right, Margin.Bottom - Down);
	MyTextBlock->SetMargin(SlateMargin);
	if (MyShadowBlock.IsValid() && MyInnerShadowBlock.IsValid())
	{
		MyShadowBlock->SetMargin(SlateMargin);
		MyInnerShadowBlock->SetMargin(SlateMargin);
	}
}

void UPrismText::SyncShadowText()
{
	if (MyShadowBlock.IsValid() && MyInnerShadowBlock.IsValid())
	{
		// No copy, so localisation and culture changes reach every layer. The same text again changes nothing.
		MyShadowBlock->SetText(GetDisplayText());
		MyInnerShadowBlock->SetText(GetDisplayText());
	}
}

void UPrismText::SyncShadowFonts()
{
	if (!MyShadowBlock.IsValid() || !MyInnerShadowBlock.IsValid())
	{
		return;
	}
	MyShadowBlock->SetFont(PrismTextShadow::MakeShadowFont(GetFont()));
	UMaterialInstanceDynamic* InnerMaterial = MyShadowBlock->GetInnerShadowMaterial();
	MyInnerShadowBlock->SetFont(PrismTextShadow::MakeInnerShadowFont(GetFont(), InnerMaterial));
	const bool bHasInner = InnerMaterial && MyShadowBlock->GetNumInnerPasses() > 0;
	MyInnerShadowBlock->SetVisibility(bHasInner ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
}

void UPrismText::SyncShadowLayout()
{
	SyncShadowLayer();
	// Justification, wrapping and line height move letters without the masks noticing.
	if (MyShadowBlock.IsValid())
	{
		MyShadowBlock->InvalidateMasks();
	}
}

void UPrismText::OnBindingChanged(const FName& Property)
{
	Super::OnBindingChanged(Property);
	SyncShadowLayout();
}

// Text, font and margin are part of what a mask is made from: setting the same value again (a Blueprint that sets
// the text every frame) leaves the masks as they are.
void UPrismText::OnTextChanged()
{
	Super::OnTextChanged();
	SyncShadowText();
}

void UPrismText::OnFontChanged()
{
	Super::OnFontChanged();
	SyncShadowFonts();
}

void UPrismText::OnMarginChanged(const FMargin& InMargin)
{
	Super::OnMarginChanged(InMargin);
	SyncMargin();
	SyncShadowLayer();
}

void UPrismText::OnShapedTextOptionsChanged(FShapedTextOptions InShapedTextOptions)
{
	Super::OnShapedTextOptionsChanged(InShapedTextOptions);
	SyncShadowLayout();
}

void UPrismText::OnJustificationChanged(ETextJustify::Type InJustification)
{
	Super::OnJustificationChanged(InJustification);
	SyncShadowLayout();
}

void UPrismText::OnWrappingPolicyChanged(ETextWrappingPolicy InWrappingPolicy)
{
	Super::OnWrappingPolicyChanged(InWrappingPolicy);
	SyncShadowLayout();
}

void UPrismText::OnAutoWrapTextChanged(bool InAutoWrapText)
{
	Super::OnAutoWrapTextChanged(InAutoWrapText);
	SyncShadowLayout();
}

void UPrismText::OnWrapTextAtChanged(float InWrapTextAt)
{
	Super::OnWrapTextAtChanged(InWrapTextAt);
	SyncShadowLayout();
}

void UPrismText::OnLineHeightPercentageChanged(float InLineHeightPercentage)
{
	Super::OnLineHeightPercentageChanged(InLineHeightPercentage);
	SyncShadowLayout();
}

void UPrismText::OnApplyLineHeightToBottomLineChanged(bool InApplyLineHeightToBottomLine)
{
	Super::OnApplyLineHeightToBottomLineChanged(InApplyLineHeightToBottomLine);
	SyncMargin();
	SyncShadowLayout();
}

void UPrismText::HandleThemeChanged()
{
	ApplyTypography();
}

void UPrismText::SetTypography(FName InTypography)
{
	if (Typography != InTypography)
	{
		Typography = InTypography;
		ApplyTypography();
	}
}

void UPrismText::SetColorMode(EPrismTextColorMode InColorMode)
{
	if (ColorMode != InColorMode)
	{
		ColorMode = InColorMode;
		ApplyTypography();
	}
}

void UPrismText::SetTextColor(const FPrismColor& InColor)
{
	TextColor = InColor;
	ColorMode = EPrismTextColorMode::Custom;
	ApplyTypography();
}

void UPrismText::SetTextColorToken(FName Token, float Opacity)
{
	SetTextColor(FPrismColor(Token, Opacity));
}

void UPrismText::SetTextColorValue(FLinearColor Color)
{
	SetTextColor(FPrismColor(Color));
}

void UPrismText::SetTextGradient(const FPrismGradient& InGradient)
{
	TextGradient = InGradient;
	ColorMode = EPrismTextColorMode::Gradient;
	ApplyTypography();
}

void UPrismText::SetStyle(UPrismTextStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		ApplyTypography();
	}
}

void UPrismText::SetEffects(const FPrismTextEffects& InEffects)
{
	Effects = InEffects;
	ApplyTypography();
}

void UPrismText::SetTextVerticalAlignment(EVerticalAlignment InAlignment)
{
	TextVerticalAlignment = InAlignment;
	if (MyAlignmentBox.IsValid())
	{
		MyAlignmentBox->SetVAlign(InAlignment);
	}
}

void UPrismText::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		ApplyTypography();
	}
}

#if WITH_EDITOR
const FText UPrismText::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
