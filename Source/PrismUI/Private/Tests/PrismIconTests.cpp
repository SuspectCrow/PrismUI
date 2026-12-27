// Prism Icon, the icons of a Prism Button and the icons of keys.

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBoxSlot.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Core/PrismUISettings.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Misc/PackageName.h"
#include "Slate/SPrismIcon.h"
#include "Slate/SPrismShape.h"
#include "Styles/PrismKeyGlyphs.h"
#include "Styles/PrismStyleAsset.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismKeyHint.h"
#include "Widgets/PrismKeySelector.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismSpinner.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismIconTestsPrivate
{
	UWorld* FindAnyWorld()
	{
		if (GEngine)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.World())
				{
					return Context.World();
				}
			}
		}
		return nullptr;
	}

	/** Puts a theme in Project Settings for a test, and the setting back after it. */
	struct FScopedDefaultTheme
	{
		explicit FScopedDefaultTheme(UPrismTheme* Theme)
		{
			UPrismUISettings* Settings = GetMutableDefault<UPrismUISettings>();
			Before = Settings->DefaultTheme;
			Settings->DefaultTheme = Theme;
			FPrismThemeRegistry::BroadcastThemeChanged();
		}
		~FScopedDefaultTheme()
		{
			GetMutableDefault<UPrismUISettings>()->DefaultTheme = Before;
			FPrismThemeRegistry::BroadcastThemeChanged();
		}
		TSoftObjectPtr<UPrismTheme> Before;
	};

	struct FScopedKeyGlyphs
	{
		explicit FScopedKeyGlyphs(UPrismKeyGlyphs* Glyphs)
		{
			UPrismUISettings* Settings = GetMutableDefault<UPrismUISettings>();
			Before = Settings->KeyGlyphs;
			Settings->KeyGlyphs = Glyphs;
		}
		~FScopedKeyGlyphs() { GetMutableDefault<UPrismUISettings>()->KeyGlyphs = Before; }
		TSoftObjectPtr<UPrismKeyGlyphs> Before;
	};

	/** A child of the built-in theme with a 2:1 texture, Coin, a square one, Arrow, and Icon.Md set to 22. */
	UPrismTheme* MakeIconTheme(UTexture2D* Coin, UTexture2D* Arrow)
	{
		UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
		Theme->Parent = UPrismTheme::GetBuiltInTheme();
		Theme->Icons.Add(TEXT("Coin"), TSoftObjectPtr<UObject>(Coin));
		Theme->Icons.Add(TEXT("Arrow"), TSoftObjectPtr<UObject>(Arrow));
		Theme->Numbers.Add(TEXT("Icon.Md"), 22.f);
		return Theme;
	}

	FVector2D DesiredSize(UWidget& Widget)
	{
		const TSharedRef<SWidget> Slate = Widget.TakeWidget();
		Slate->SlatePrepass(1.f);
		return Slate->GetDesiredSize();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismIconTest, "PrismUI.Widgets.Icon", PrismTests::Flags)
bool FPrismIconTest::RunTest(const FString& Parameters)
{
	using namespace PrismIconTestsPrivate;

	TStrongObjectPtr<UTexture2D> Coin(UTexture2D::CreateTransient(32, 16));
	TStrongObjectPtr<UTexture2D> Arrow(UTexture2D::CreateTransient(16, 16));
	TStrongObjectPtr<UPrismTheme> Theme(MakeIconTheme(Coin.Get(), Arrow.Get()));
	const FScopedDefaultTheme Scope(Theme.Get());
	TestTrue(TEXT("The picker lists the theme's icons"), UPrismThemeLibrary::GetIconTokenOptions().Contains(FName(TEXT("Coin"))));
#if WITH_EDITOR
	{
		// One of the project's other themes, which the default one knows nothing of.
		UPackage* Package = CreatePackage(TEXT("/Temp/PrismIconOptions/UI_OtherTheme"));
		UPrismTheme* Other = NewObject<UPrismTheme>(Package, TEXT("UI_OtherTheme"), RF_Public | RF_Standalone);
		Other->Icons.Add(TEXT("OnlyThere"), Coin.Get());
		FAssetRegistryModule::AssetCreated(Other);
		const TArray<FName> Options = UPrismThemeLibrary::GetIconTokenOptions();
		TestTrue(TEXT("...and those of the project's other themes, after None"), Options.Contains(FName(TEXT("OnlyThere"))) && Options.Contains(FName(TEXT("Coin"))) && Options[0].IsNone());
		FAssetRegistryModule::AssetDeleted(Other);
		Other->ClearFlags(RF_Public | RF_Standalone);
		Package->SetDirtyFlag(false);
		Other->MarkAsGarbage();
	}
#endif

	TStrongObjectPtr<UPrismIcon> Icon(NewObject<UPrismIcon>(GetTransientPackage()));
	TestTrue(TEXT("No icon: no room"), DesiredSize(*Icon).IsNearlyZero());
	Icon->SetIcon(TEXT("Coin"));
	const TSharedPtr<SPrismIcon> Slate = Icon->GetSlateIcon();
	if (!TestTrue(TEXT("The icon has its Slate widget"), Slate.IsValid()))
	{
		return false;
	}
	TestTrue(TEXT("It draws the theme's texture"), Slate->GetResource() == Coin.Get() && !Slate->DrawsCheckerboard());
	TestTrue(TEXT("...as tall as Icon.Md of that theme, as wide as the texture's aspect"), DesiredSize(*Icon).Equals(FVector2D(44.f, 22.f), 0.01f));
	Icon->SetSize(FPrismScalar(30.f));
	TestTrue(TEXT("...or a size in pixels"), DesiredSize(*Icon).Equals(FVector2D(60.f, 30.f), 0.01f));
	TestEqual(TEXT("It is not something to click"), Icon->GetVisibility(), ESlateVisibility::HitTestInvisible);

	// Colour: the content's by default, then its own.
	const FLinearColor Content(0.2f, 0.4f, 0.6f, 1.f);
	TestTrue(TEXT("It takes the colour of the content around it"), Slate->GetDrawnTint(Content).Equals(Content));
	Icon->SetColor(FPrismColor(FName(TEXT("Error"))));
	TestTrue(TEXT("...or a colour token"), PrismTests::NearlyEqual(Slate->GetDrawnTint(Content), Theme->GetColor(TEXT("Error"))));
	Icon->SetColor(FPrismColor());
	TestTrue(TEXT("...or white, its own colours"), Slate->GetDrawnTint(Content).Equals(FLinearColor::White));
	Icon->SetUseContentColor(true);
	TestTrue(TEXT("...and the content's again"), Slate->GetDrawnTint(Content).Equals(Content));

	// The theme changes: the icon follows.
	Theme->Icons.Add(TEXT("Coin"), TSoftObjectPtr<UObject>(Arrow.Get()));
	FPrismThemeRegistry::BroadcastThemeChanged();
	TestTrue(TEXT("A theme change changes the icon"), Slate->GetResource() == Arrow.Get() && DesiredSize(*Icon).Equals(FVector2D(30.f, 30.f), 0.01f));

	// Mistakes: the checkerboard at the size asked for, and one warning, not one per theme change.
	AddExpectedMessage(TEXT("Id=Nope Result=UnknownIcon Theme=") + Theme->GetName(), EAutomationExpectedMessageFlags::Contains, 1, false);
	Icon->SetIcon(TEXT("Nope"));
	FPrismThemeRegistry::BroadcastThemeChanged();
	TestTrue(TEXT("An unknown icon: the checkerboard, at the icon's size"), Slate->DrawsCheckerboard() && DesiredSize(*Icon).Equals(FVector2D(30.f, 30.f), 0.01f));
	Theme->Icons.Add(TEXT("Nope"), TSoftObjectPtr<UObject>(Coin.Get()));
	FPrismThemeRegistry::BroadcastThemeChanged();
	TestTrue(TEXT("...and the icon once the theme has it"), Slate->GetResource() == Coin.Get() && !Slate->DrawsCheckerboard());
	AddExpectedMessage(TEXT("Id=Surface Asset=.*Result=NotUIMaterial"), EAutomationExpectedMessageFlags::Contains, 1);
	Theme->Icons.Add(TEXT("Surface"), TSoftObjectPtr<UObject>(UMaterial::GetDefaultMaterial(MD_Surface)));
	Icon->SetIcon(TEXT("Surface"));
	TestTrue(TEXT("A surface material: the checkerboard"), Slate->DrawsCheckerboard());

	// An asset of its own, as a key's icon is, in place of the theme's.
	Icon->SetAsset(Arrow.Get());
	TestTrue(TEXT("An asset shows in place of the name"), Slate->GetResource() == Arrow.Get() && !Slate->DrawsCheckerboard());
	Icon->SetIcon(NAME_None);
	Icon->SetAsset(nullptr);
	TestTrue(TEXT("Neither: nothing, and no room"), Slate->GetResource() == nullptr && !Slate->DrawsCheckerboard() && DesiredSize(*Icon).IsNearlyZero());

#if WITH_EDITOR
	TStrongObjectPtr<UPrismIcon> Designed(NewObject<UPrismIcon>(GetTransientPackage()));
	Designed->SetDesignerFlags(EWidgetDesignFlags::Designing);
	TestTrue(TEXT("In the designer an icon with no name can be seen"), DesiredSize(*Designed).Equals(FVector2D(22.f, 22.f), 0.01f) && Designed->GetSlateIcon()->DrawsCheckerboard());
#endif
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismButtonIconsTest, "PrismUI.Widgets.ButtonIcons", PrismTests::Flags)
bool FPrismButtonIconsTest::RunTest(const FString& Parameters)
{
	using namespace PrismIconTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the button in"), World))
	{
		return false;
	}
	TStrongObjectPtr<UTexture2D> Coin(UTexture2D::CreateTransient(32, 16));
	TStrongObjectPtr<UTexture2D> Arrow(UTexture2D::CreateTransient(16, 16));
	TStrongObjectPtr<UPrismTheme> Theme(MakeIconTheme(Coin.Get(), Arrow.Get()));
	const FScopedDefaultTheme Scope(Theme.Get());

	TStrongObjectPtr<UPrismButton> Button(CreateWidget<UPrismButton>(World, UPrismButton::StaticClass()));
	// Held: a user widget lets go of its Slate widgets, its parts' too, when nobody holds them.
	const TSharedRef<SWidget> Held = Button->TakeWidget();
	UPrismIcon* Leading = Button->GetLeadingIcon();
	UPrismIcon* Trailing = Button->GetTrailingIcon();
	UPrismText* Label = Button->GetLabel();
	if (!TestTrue(TEXT("A button without a Blueprint has both icon widgets"), Leading && Trailing && Label))
	{
		return false;
	}
	const float Plain = DesiredSize(*Button).X;
	TestTrue(TEXT("No icons: neither takes room"), Leading->GetVisibility() == ESlateVisibility::Collapsed && Trailing->GetVisibility() == ESlateVisibility::Collapsed);

	Button->SetLeadingIconName(TEXT("Arrow"));
	TestEqual(TEXT("A leading icon: as wide as the icon and the space to the label more"), static_cast<float>(DesiredSize(*Button).X), Plain + 22.f + 8.f, 0.01f);
	TestTrue(TEXT("...the theme's"), Leading->GetSlateIcon()->GetResource() == Arrow.Get());
	Button->SetTrailingIconName(TEXT("Coin"));
	TestEqual(TEXT("A trailing one too, by its own width"), static_cast<float>(DesiredSize(*Button).X), Plain + 22.f + 8.f + 44.f + 8.f, 0.01f);
	const UPanelWidget* Row = Label->GetParent();
	TestTrue(TEXT("In order: icon, label, icon"), Row && Row->GetChildIndex(Leading) < Row->GetChildIndex(Label) && Row->GetChildIndex(Label) < Row->GetChildIndex(Trailing));

	// The colour is the label's, in each state: both take the foreground the background shape gives its content.
	const FLinearColor Content = Button->GetBackground()->GetSlateShape()->GetTargetVisualState().ContentColor;
	TestTrue(TEXT("The icon has the button's content colour"), Leading->GetSlateIcon()->GetDrawnTint(Content).Equals(Content));

	Button->SetControlSize(EPrismControlSize::Small);
	TestEqual(TEXT("A small button has small icons"), static_cast<float>(DesiredSize(*Leading).Y), Theme->GetNumber(TEXT("Icon.Sm")));
	Button->SetControlSize(EPrismControlSize::Large);
	TestEqual(TEXT("...a large one large icons"), static_cast<float>(DesiredSize(*Leading).Y), Theme->GetNumber(TEXT("Icon.Lg")));
	TStrongObjectPtr<UPrismButtonStyle> Style(NewObject<UPrismButtonStyle>(GetTransientPackage()));
	Style->IconSize = FPrismScalar(13.f);
	Style->IconSpacing = FPrismScalar(3.f);
	Button->SetPrismStyle(Style.Get());
	TestTrue(TEXT("A style asset sets the size and the space"), FMath::IsNearlyEqual(DesiredSize(*Leading).Y, 13.0)
		&& Cast<UHorizontalBoxSlot>(Leading->Slot)->GetPadding() == FMargin(0.f, 0.f, 3.f, 0.f));
	Button->SetPrismStyle(nullptr);
	Button->SetControlSize(EPrismControlSize::Medium);

	// Only an icon: no gap where the label would be.
	Button->SetTrailingIconName(NAME_None);
	Button->SetLabelText(FText::GetEmpty());
	TestTrue(TEXT("Without a label the icon has no space beside it"), Cast<UHorizontalBoxSlot>(Leading->Slot)->GetPadding() == FMargin(0.f));
	TestEqual(TEXT("...so the button is its padding and the icon"), static_cast<float>(DesiredSize(*Button).X), 16.f + 22.f + 16.f, 0.01f);
	Button->SetLabelText(FText::FromString(TEXT("Buy")));
	TestTrue(TEXT("...and has it again with one"), Cast<UHorizontalBoxSlot>(Leading->Slot)->GetPadding() == FMargin(0.f, 0.f, 8.f, 0.f));

	// Loading, Replace: icons make way with the label, and the button keeps its size.
	const FVector2D Resting = DesiredSize(*Button);
	Button->SetIsLoading(true);
	Button->AdvanceLoadingTime(0.2f);
	TestTrue(TEXT("Loading: the icon turns transparent with the label"), Leading->GetRenderOpacity() == 0.f && Label->GetRenderOpacity() == 0.f && Button->GetSpinner()->IsActive());
	TestTrue(TEXT("...and the size stays"), DesiredSize(*Button).Equals(Resting, 0.01f));
	Button->SetIsLoading(false);
	Button->AdvanceLoadingTime(0.5f);
	TestTrue(TEXT("Done: both are back"), Leading->GetRenderOpacity() == 1.f && Label->GetRenderOpacity() == 1.f);
	Button->SetBusyMode(EPrismButtonBusyMode::Beside);
	Button->SetTrailingIconName(TEXT("Arrow"));
	TestTrue(TEXT("Beside: the dots come after the trailing icon"), Row->GetChildIndex(Button->GetSpinner()) > Row->GetChildIndex(Trailing));

	static_cast<UWidget*>(Button.Get())->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismKeyIconsTest, "PrismUI.Widgets.KeyIcons", PrismTests::Flags)
bool FPrismKeyIconsTest::RunTest(const FString& Parameters)
{
	using namespace PrismIconTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}
	// The project's own asset, when it names one: every icon in it exists.
	if (!GetDefault<UPrismUISettings>()->KeyGlyphs.IsNull())
	{
		const UPrismKeyGlyphs& Project = UPrismKeyGlyphs::Get();
		TestTrue(TEXT("The project's key glyphs load"), &Project != GetDefault<UPrismKeyGlyphs>());
		for (const TMap<FKey, FPrismKeyGlyph>* Keys : { &Project.KeyboardAndMouse, &Project.Gamepad })
		{
			for (const TPair<FKey, FPrismKeyGlyph>& Pair : *Keys)
			{
				TestTrue(FString::Printf(TEXT("The icon of %s exists"), *Pair.Key.ToString()),
					Pair.Value.Icon.IsNull() || FPackageName::DoesPackageExist(Pair.Value.Icon.GetLongPackageName()));
			}
		}
	}

	TStrongObjectPtr<UTexture2D> KeyF(UTexture2D::CreateTransient(16, 16));
	TStrongObjectPtr<UTexture2D> PadA(UTexture2D::CreateTransient(16, 16));
	TStrongObjectPtr<UPrismKeyGlyphs> Glyphs(NewObject<UPrismKeyGlyphs>(GetTransientPackage()));
	Glyphs->KeyboardAndMouse.FindOrAdd(EKeys::F).Icon = KeyF.Get();
	Glyphs->Gamepad.FindOrAdd(EKeys::Gamepad_FaceButton_Bottom).Icon = PadA.Get();
	const FScopedKeyGlyphs Scope(Glyphs.Get());

	// The icon comes from the same entry as the name: a family that names a key never shows another pad's picture.
	TestTrue(TEXT("A key's icon"), Glyphs->GetKeyIcon(EKeys::F, NAME_None).Get() == KeyF.Get());
	TestTrue(TEXT("A key without one"), Glyphs->GetKeyIcon(EKeys::Escape, NAME_None).IsNull() && Glyphs->GetKeyIcon(EKeys::G, NAME_None).IsNull());
	TestTrue(TEXT("Any pad: the Gamepad list's"), Glyphs->GetKeyIcon(EKeys::Gamepad_FaceButton_Bottom, TEXT("Generic")).Get() == PadA.Get());
	TestTrue(TEXT("PlayStation names it Cross, so it does not show the A picture"), Glyphs->GetKeyIcon(EKeys::Gamepad_FaceButton_Bottom, TEXT("PS5")).IsNull());
	TestEqual(TEXT("A key with an icon and no label keeps the engine's name"), Glyphs->GetKeyText(EKeys::F, NAME_None).ToString(), FString(TEXT("F")));

	// Key Hint: the icon in place of the chip and its text.
	TStrongObjectPtr<UPrismKeyHint> Hint(CreateWidget<UPrismKeyHint>(World, UPrismKeyHint::StaticClass()));
	const TSharedRef<SWidget> HeldHint = Hint->TakeWidget();
	if (!TestTrue(TEXT("The ready layout has an icon widget"), Hint->GetKeyIcon() != nullptr))
	{
		return false;
	}
	Hint->SetKey(EKeys::F);
	TestTrue(TEXT("A key with an icon shows it"), Hint->GetKeyIcon()->GetAsset() == KeyF.Get() && Hint->GetKeyIcon()->IsVisible());
	TestTrue(TEXT("...without the chip and the text"), !Hint->GetBackground()->IsVisible() && !Hint->GetKeyTextWidget()->IsVisible());
	TestEqual(TEXT("...and can still say its name"), Hint->GetKeyText().ToString(), FString(TEXT("F")));
	TestEqual(TEXT("The icon has the look's size"), static_cast<float>(DesiredSize(*Hint).Y), UPrismTheme::GetBuiltInTheme()->GetNumber(TEXT("Icon.Xl")), 0.01f);
	FPrismKeyHintLook Look;
	Look.IconSize = FPrismScalar(40.f);
	Look.IconColor = FPrismColor(FName(TEXT("Error")));
	Hint->SetLook(Look);
	TestEqual(TEXT("...which a Look changes"), static_cast<float>(DesiredSize(*Hint).Y), 40.f, 0.01f);
	TestTrue(TEXT("...with its colour"), PrismTests::NearlyEqual(Hint->GetKeyIcon()->GetSlateIcon()->GetDrawnTint(FLinearColor::Black),
		FPrismThemeRegistry::ResolveTheme(Hint.Get())->GetColor(TEXT("Error"))));
	Hint->SetKey(EKeys::Escape);
	TestTrue(TEXT("A key without an icon shows the chip and its text again"), !Hint->GetKeyIcon()->IsVisible() && Hint->GetBackground()->IsVisible()
		&& Hint->GetKeyTextWidget()->IsVisible() && Hint->GetKeyText().ToString() == TEXT("Esc"));

	// Key Selector: a single key's icon on the chip; a combo and the waiting text are text.
	TStrongObjectPtr<UPrismKeySelector> Selector(CreateWidget<UPrismKeySelector>(World, UPrismKeySelector::StaticClass()));
	const TSharedRef<SWidget> HeldSelector = Selector->TakeWidget();
	Selector->SetSelectedKey(FInputChord(EKeys::F));
	TestTrue(TEXT("The selected key's icon, on the chip"), Selector->GetKeyIcon()->IsVisible() && Selector->GetKeyIcon()->GetAsset() == KeyF.Get()
		&& Selector->GetChip()->IsVisible() && !Selector->GetKeyTextWidget()->IsVisible());
	Selector->SetSelectedKey(FInputChord(EModifierKey::Control, EKeys::F));
	TestTrue(TEXT("A combo is text"), !Selector->GetKeyIcon()->IsVisible() && Selector->GetKeyTextWidget()->IsVisible()
		&& Selector->GetKeyTextWidget()->GetText().ToString() == TEXT("Ctrl + F"));
	Selector->SetSelectedKey(FInputChord(EKeys::F));
	Selector->StartListening();
	TestTrue(TEXT("While waiting, the waiting text"), !Selector->GetKeyIcon()->IsVisible() && Selector->GetKeyTextWidget()->IsVisible());
	const float WaitingHeight = static_cast<float>(DesiredSize(*Selector).Y);
	Selector->HandleCapturedKeyDown(EKeys::Escape, false);
	TestTrue(TEXT("Cancelled: the key's icon is back"), Selector->GetKeyIcon()->IsVisible());
	const float IconHeight = static_cast<float>(DesiredSize(*Selector).Y);
	TestEqual(TEXT("The selector is as high while it waits as with an icon"), WaitingHeight, IconHeight, 0.01f);
	Selector->SetSelectedKey(FInputChord(EKeys::Escape));
	TestEqual(TEXT("...and as with a key that has no icon"), static_cast<float>(DesiredSize(*Selector).Y), IconHeight, 0.01f);
	{
		// The class's own glyphs have no icons.
		const FScopedKeyGlyphs NoIcons(nullptr);
		Selector->SetLook(Selector->GetEffectiveLook());
		TestTrue(TEXT("Without icons in the project the chip is only as high as its text needs"), DesiredSize(*Selector).Y < IconHeight);
	}

	static_cast<UWidget*>(Hint.Get())->ReleaseSlateResources(true);
	static_cast<UWidget*>(Selector.Get())->ReleaseSlateResources(true);
	return true;
}

#endif
