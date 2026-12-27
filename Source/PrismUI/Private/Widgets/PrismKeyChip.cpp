#include "Widgets/PrismKeyChip.h"

#include "Blueprint/WidgetTree.h"
#include "CommonInputSubsystem.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/LocalPlayer.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Framework/Commands/InputChord.h"
#include "Styles/PrismKeyGlyphs.h"
#include "Styles/PrismKeyHintStyle.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"

namespace PrismKeyChip::Private
{
	const UPrismKeyGlyphs& GetGlyphs(const UWidget& Owner)
	{
		return UPrismKeyGlyphs::Get(FPrismThemeRegistry::ResolveTheme(&Owner));
	}

	FName GetGamepadName(const UWidget& Owner)
	{
		const ULocalPlayer* Player = Owner.GetOwningLocalPlayer();
		const UCommonInputSubsystem* InputSubsystem = Player ? UCommonInputSubsystem::Get(Player) : nullptr;
		return InputSubsystem ? InputSubsystem->GetCurrentGamepadName() : NAME_None;
	}
}

UOverlay* PrismKeyChip::Build(UWidgetTree& WidgetTree, const FNames& Names, FParts& OutParts)
{
	UOverlay* Root = WidgetTree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), Names.Root);

	OutParts.Chip = WidgetTree.ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), Names.Chip);
	UOverlaySlot* ChipSlot = Root->AddChildToOverlay(OutParts.Chip);
	ChipSlot->SetHorizontalAlignment(HAlign_Fill);
	ChipSlot->SetVerticalAlignment(VAlign_Fill);

	// Under the strip: key icons are mostly solid, and a strip behind one would not be seen.
	OutParts.Icon = WidgetTree.ConstructWidget<UPrismIcon>(UPrismIcon::StaticClass(), Names.Icon);
	OutParts.Icon->SetVisibility(ESlateVisibility::Collapsed);
	UOverlaySlot* IconSlot = Root->AddChildToOverlay(OutParts.Icon);
	IconSlot->SetHorizontalAlignment(HAlign_Center);
	IconSlot->SetVerticalAlignment(VAlign_Center);

	OutParts.Fill = WidgetTree.ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), Names.Fill);
	UOverlaySlot* FillSlot = Root->AddChildToOverlay(OutParts.Fill);
	FillSlot->SetHorizontalAlignment(HAlign_Fill);
	FillSlot->SetVerticalAlignment(VAlign_Fill);
	// It grows from the left edge.
	OutParts.Fill->SetRenderTransformPivot(FVector2D(0.f, 0.5f));

	OutParts.Text = WidgetTree.ConstructWidget<UPrismText>(UPrismText::StaticClass(), Names.Text);
	OutParts.Text->SetJustification(ETextJustify::Center);
	UOverlaySlot* TextSlot = Root->AddChildToOverlay(OutParts.Text);
	TextSlot->SetHorizontalAlignment(HAlign_Center);
	TextSlot->SetVerticalAlignment(VAlign_Center);

	return Root;
}

UHorizontalBox* PrismKeyChip::BuildRow(UWidgetTree& WidgetTree, UOverlay& Chip, TObjectPtr<UHorizontalBox>& OutModifiers)
{
	UHorizontalBox* Row = WidgetTree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Keys"));
	OutModifiers = WidgetTree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Modifiers"));
	OutModifiers->SetVisibility(ESlateVisibility::Collapsed);
	Row->AddChildToHorizontalBox(OutModifiers)->SetVerticalAlignment(VAlign_Center);
	// The key's own chip takes the rest of the width, as it does alone.
	Row->AddChildToHorizontalBox(&Chip)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	return Row;
}

void PrismKeyChip::ShowModifiers(UHorizontalBox& Row, TConstArrayView<FKey> Keys, const FPrismKeyHintLook& Look, const UWidget& Owner, bool bChipBehindIcon, const FSimpleDelegate& OnIconLoaded)
{
	const bool bSeparator = !Look.ChipSeparator.IsEmpty();
	const int32 PerKey = bSeparator ? 2 : 1;
	const bool bSameLayout = Row.GetChildrenCount() == Keys.Num() * PerKey && (Keys.IsEmpty() || Row.GetChildrenCount() < 2 || Row.GetChildAt(1)->IsA<UPrismText>() == bSeparator);
	if (!bSameLayout)
	{
		Row.ClearChildren();
		UWidgetTree* Tree = Row.GetTypedOuter<UWidgetTree>();
		for (int32 Index = 0; Tree && Index < Keys.Num(); ++Index)
		{
			FParts Unused;
			Row.AddChildToHorizontalBox(Build(*Tree, FNames(), Unused));
			if (bSeparator)
			{
				Row.AddChildToHorizontalBox(Tree->ConstructWidget<UPrismText>(UPrismText::StaticClass()));
			}
		}
	}
	Row.SetVisibility(Keys.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	for (int32 Index = 0; Index < Row.GetChildrenCount(); ++Index)
	{
		UWidget* Child = Row.GetChildAt(Index);
		UHorizontalBoxSlot* ChildSlot = CastChecked<UHorizontalBoxSlot>(Child->Slot);
		ChildSlot->SetPadding(FMargin(0.f, 0.f, Look.ChipSpacing, 0.f));
		ChildSlot->SetVerticalAlignment(VAlign_Center);
		if (UPrismText* Separator = Cast<UPrismText>(Child))
		{
			Separator->SetText(Look.ChipSeparator);
			Separator->SetTypography(Look.Typography);
			Separator->SetTextColor(Look.TextColor);
			continue;
		}
		// The parts in the order Build adds them.
		const UOverlay* Chip = CastChecked<UOverlay>(Child);
		const FParts Parts = { Cast<UPrismShape>(Chip->GetChildAt(0)), Cast<UPrismShape>(Chip->GetChildAt(2)), Cast<UPrismText>(Chip->GetChildAt(3)), Cast<UPrismIcon>(Chip->GetChildAt(1)) };
		const FKey& Key = Keys[Index / PerKey];
		ApplyLook(Look, Parts);
		SetFill(Parts.Fill, 0.f);
		const bool bIconShown = ShowKey(Parts, GetKeyLabel(Key, Owner), GetKeyIcon(Key, Owner, OnIconLoaded));
		Parts.Chip->SetVisibility(bIconShown && !bChipBehindIcon ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void PrismKeyChip::ApplyLook(const FPrismKeyHintLook& Look, const FParts& Parts)
{
	if (Parts.Chip)
	{
		Parts.Chip->SetAppearance(Look.Chip);
		FPrismSizeConstraints Size = Parts.Chip->GetSizeConstraints();
		Size.bOverrideMinWidth = Look.MinSize.X > 0.f;
		Size.MinWidth = Look.MinSize.X;
		Size.bOverrideMinHeight = Look.MinSize.Y > 0.f;
		Size.MinHeight = Look.MinSize.Y;
		Parts.Chip->SetSizeConstraints(Size);
	}
	if (Parts.Fill)
	{
		Parts.Fill->SetAppearance(Look.HoldFill);
	}
	if (Parts.Text)
	{
		Parts.Text->SetTypography(Look.Typography);
		Parts.Text->SetTextColor(Look.TextColor);
		if (UOverlaySlot* TextSlot = Cast<UOverlaySlot>(Parts.Text->Slot))
		{
			TextSlot->SetPadding(Look.PaddingTokens.Resolve(FPrismThemeRegistry::ResolveTheme(Parts.Text), Look.Padding));
		}
	}
	if (Parts.Icon)
	{
		Parts.Icon->SetSize(Look.IconSize);
		Parts.Icon->SetColor(Look.IconColor);
	}
}

bool PrismKeyChip::ShowKey(const FParts& Parts, const FText& Text, UObject* Icon)
{
	const bool bShowIcon = Parts.Icon && Icon;
	if (Parts.Icon)
	{
		Parts.Icon->SetAsset(Icon);
		Parts.Icon->SetVisibility(bShowIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Parts.Text)
	{
		Parts.Text->SetText(Text);
		if (Parts.Icon)
		{
			Parts.Text->SetVisibility(bShowIcon ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		}
	}
	return bShowIcon;
}

UObject* PrismKeyChip::GetKeyIcon(const FKey& Key, const UWidget& Owner, const FSimpleDelegate& OnLoaded)
{
	const TSoftObjectPtr<UObject> Icon = Private::GetGlyphs(Owner).GetKeyIcon(Key, Private::GetGamepadName(Owner));
	UObject* Loaded = Icon.Get();
	if (!Loaded && !Icon.IsNull() && UAssetManager::IsInitialized())
	{
		// The manager keeps the request until it is done; the widget that then shows the icon keeps the icon.
		UAssetManager::GetStreamableManager().RequestAsyncLoad(Icon.ToSoftObjectPath(), FStreamableDelegate::CreateLambda([Icon, OnLoaded]()
		{
			// Only when it arrived: a missing asset would otherwise be asked for again and again.
			if (Icon.IsValid())
			{
				OnLoaded.ExecuteIfBound();
			}
		}));
	}
	return Loaded;
}

void PrismKeyChip::SetFill(UPrismShape* Fill, float Amount)
{
	if (Fill)
	{
		Fill->SetVisibility(Amount > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		Fill->SetRenderScale(FVector2D(Amount, 1.f));
	}
}

FText PrismKeyChip::GetKeyLabel(const FKey& Key, const UWidget& Owner)
{
	return Private::GetGlyphs(Owner).GetKeyText(Key, Private::GetGamepadName(Owner));
}

TArray<FKey> PrismKeyChip::GetModifiers(const FInputChord& Chord)
{
	TArray<FKey> Result;
	if (Chord.bCtrl)
	{
		Result.Add(EKeys::LeftControl);
	}
	if (Chord.bShift)
	{
		Result.Add(EKeys::LeftShift);
	}
	if (Chord.bAlt)
	{
		Result.Add(EKeys::LeftAlt);
	}
	return Result;
}

FText PrismKeyChip::GetChordLabel(const FInputChord& Chord, const FText& Separator, const UWidget& Owner)
{
	TArray<FText> Parts;
	for (const FKey& Modifier : GetModifiers(Chord))
	{
		Parts.Add(GetKeyLabel(Modifier, Owner));
	}
	Parts.Add(Chord.Key.IsValid() ? GetKeyLabel(Chord.Key, Owner) : INVTEXT("..."));
	return FText::Join(Separator, Parts);
}
