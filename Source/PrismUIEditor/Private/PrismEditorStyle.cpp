#include "PrismEditorStyle.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Interfaces/IPluginManager.h"
#include "PrismClassIcons.h"
#include "Styling/AppStyle.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Styling/StyleColors.h"

namespace PrismEditorStylePrivate
{
	const FVector2f IconSize(16.f, 16.f);
	constexpr float ChipRadius = 11.f;
	constexpr float FieldRadius = 4.f;
	constexpr float SwatchRadius = 3.f;
	constexpr float OutlineAlpha = 0.18f;
	constexpr float BorderWidth = 1.f;
	const FName PickerRow(TEXT("Prism.PickerRow"));
	const FName BareSpinBox(TEXT("Prism.BareSpinBox"));
	const FName BareSlider(TEXT("Prism.BareSlider"));

	TSharedPtr<FSlateStyleSet> StyleSet;

	FLinearColor Srgb(uint8 R, uint8 G, uint8 B)
	{
		return FLinearColor::FromSRGBColor(FColor(R, G, B));
	}

	FSlateBrush* MakeBox(const FSlateColor& Fill, const FSlateColor& Border, float Radius)
	{
		return new FSlateRoundedBoxBrush(Fill, Radius, Border, BorderWidth);
	}
}

void PrismEditorStyle::Startup()
{
	using namespace PrismEditorStylePrivate;
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("PrismUI"));
	if (StyleSet.IsValid() || !ensure(Plugin.IsValid()))
	{
		return;
	}
	const FString Resources = Plugin->GetBaseDir() / TEXT("Resources");
	StyleSet = MakeShared<FSlateStyleSet>(TEXT("PrismUIEditorStyle"));
	StyleSet->Set(Mark, new FSlateVectorImageBrush(Resources / TEXT("PrismMark.svg"), IconSize));
	StyleSet->Set(Token, new FSlateVectorImageBrush(Resources / TEXT("PrismToken.svg"), IconSize));
	StyleSet->Set(TokenEmpty, new FSlateVectorImageBrush(Resources / TEXT("PrismTokenEmpty.svg"), IconSize));
	// Icons/Side.svg for Prism.Side, Icons/SizeFixed.Height.svg for Prism.SizeFixed.Height.
	const auto SetIcon = [&Resources](FName Name)
	{
		const FString File = Name.ToString().RightChop(FCString::Strlen(TEXT("Prism."))) + TEXT(".svg");
		StyleSet->Set(Name, new FSlateVectorImageBrush(Resources / TEXT("Icons") / File, IconSize));
	};
	for (const FName Name : { Side, Corner, Sides, Each, Ratio, Reverse, Rotate })
	{
		SetIcon(Name);
	}
	for (const FName Name : FillKinds)
	{
		SetIcon(Name);
	}
	for (const FName Name : StrokeSides)
	{
		SetIcon(Name);
	}
	for (const FName* Pair : { SizeFixed, SizeAuto, SizeMin, SizeMax })
	{
		SetIcon(Pair[0]);
		SetIcon(Pair[1]);
	}

	const FString Icons = Resources / TEXT("Icons");
	PrismClassIcons::Add(*StyleSet, Icons);
	// A base takes the icon of its best known child, and so do its other children that have none.
	for (const TCHAR* Name : { TEXT("Button"), TEXT("Shape") })
	{
		StyleSet->Set(FName(FString::Printf(TEXT("ClassIcon.Prism%sBase"), Name)), new FSlateVectorImageBrush(Icons / TEXT("Classes") / Name + TEXT(".svg"), IconSize));
	}

	const FLinearColor ChipFill = Srgb(0x2A, 0x25, 0x40);
	const FLinearColor AmberFill = Srgb(0x2E, 0x26, 0x12);
	const FLinearColor AmberBorder = Srgb(0x8A, 0x6A, 0x1C);
	StyleSet->Set(Chip, MakeBox(ChipFill, Srgb(0x5B, 0x4F, 0xA0), ChipRadius));
	StyleSet->Set(ChipHovered, MakeBox(Srgb(0x37, 0x30, 0x55), Purple, ChipRadius));
	StyleSet->Set(ChipMissing, MakeBox(AmberFill, AmberBorder, ChipRadius));
	StyleSet->Set(ChipMissingHovered, MakeBox(Srgb(0x40, 0x34, 0x17), Amber, ChipRadius));
	StyleSet->Set(Field, MakeBox(FStyleColors::Input, FStyleColors::InputOutline, FieldRadius));
	StyleSet->Set(ButtonOn, MakeBox(Srgb(0x3B, 0x33, 0x5E), Srgb(0x3B, 0x33, 0x5E), FieldRadius));
	StyleSet->Set(SwatchOutline, MakeBox(FLinearColor::Transparent, FLinearColor(1.f, 1.f, 1.f, OutlineAlpha), SwatchRadius));
	StyleSet->Set(CellActive, MakeBox(FLinearColor::Transparent, Purple, FieldRadius));
	StyleSet->Set(Dot, new FSlateRoundedBoxBrush(FLinearColor::White, IconSize));
	StyleSet->Set(RoundBox, new FSlateRoundedBoxBrush(FLinearColor::White, FieldRadius));
	StyleSet->Set(Solid, new FSlateColorBrush(FLinearColor::White));

	const FSlateColorBrush Chosen(Srgb(0x4A, 0x40, 0x78));
	const FSlateColorBrush Hovered(Srgb(0x38, 0x38, 0x38));
	const FSlateNoResource None;
	StyleSet->Set(PickerRow, FTableRowStyle(FAppStyle::Get().GetWidgetStyle<FTableRowStyle>("TableView.Row"))
		.SetEvenRowBackgroundBrush(None)
		.SetOddRowBackgroundBrush(None)
		.SetEvenRowBackgroundHoveredBrush(Hovered)
		.SetOddRowBackgroundHoveredBrush(Hovered)
		.SetSelectorFocusedBrush(None)
		.SetActiveBrush(Chosen)
		.SetActiveHoveredBrush(Chosen)
		.SetInactiveBrush(Chosen)
		.SetInactiveHoveredBrush(Chosen));
	StyleSet->Set(BareSpinBox, FSpinBoxStyle(FAppStyle::Get().GetWidgetStyle<FSpinBoxStyle>("NumericEntrySpinBox"))
		.SetBackgroundBrush(None)
		.SetHoveredBackgroundBrush(None)
		.SetActiveBackgroundBrush(None)
		.SetActiveFillBrush(None)
		.SetHoveredFillBrush(None)
		.SetInactiveFillBrush(None)
		.SetTextPadding(FMargin(0.f))
		.SetInsetPadding(FMargin(0.f)));
	StyleSet->Set(BareSlider, FSliderStyle(FAppStyle::Get().GetWidgetStyle<FSliderStyle>("Slider"))
		.SetNormalBarImage(None)
		.SetHoveredBarImage(None)
		.SetDisabledBarImage(None));
	FSlateStyleRegistry::RegisterSlateStyle(*StyleSet);
}

void PrismEditorStyle::Shutdown()
{
	using namespace PrismEditorStylePrivate;
	if (StyleSet.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet);
		StyleSet.Reset();
	}
}

const FSlateBrush* PrismEditorStyle::GetBrush(FName Name)
{
	using namespace PrismEditorStylePrivate;
	return StyleSet.IsValid() ? StyleSet->GetBrush(Name) : FAppStyle::GetNoBrush();
}

FSlateIcon PrismEditorStyle::GetIcon(FName Name)
{
	using namespace PrismEditorStylePrivate;
	return StyleSet.IsValid() ? FSlateIcon(StyleSet->GetStyleSetName(), Name) : FSlateIcon();
}

const FSpinBoxStyle& PrismEditorStyle::GetBareSpinBoxStyle()
{
	using namespace PrismEditorStylePrivate;
	return StyleSet.IsValid() ? StyleSet->GetWidgetStyle<FSpinBoxStyle>(BareSpinBox) : FAppStyle::Get().GetWidgetStyle<FSpinBoxStyle>("NumericEntrySpinBox");
}

const FSliderStyle& PrismEditorStyle::GetBareSliderStyle()
{
	using namespace PrismEditorStylePrivate;
	return StyleSet.IsValid() ? StyleSet->GetWidgetStyle<FSliderStyle>(BareSlider) : FAppStyle::Get().GetWidgetStyle<FSliderStyle>("Slider");
}

const FTableRowStyle& PrismEditorStyle::GetPickerRowStyle()
{
	using namespace PrismEditorStylePrivate;
	const ISlateStyle& Style = StyleSet.IsValid() ? static_cast<const ISlateStyle&>(*StyleSet) : FAppStyle::Get();
	return Style.GetWidgetStyle<FTableRowStyle>(StyleSet.IsValid() ? PickerRow : FName(TEXT("TableView.Row")));
}
