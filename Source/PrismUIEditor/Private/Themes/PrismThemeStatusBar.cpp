#include "Themes/PrismThemeStatusBar.h"

#include "Core/PrismTheme.h"
#include "Editor.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "PrismEditorStyle.h"
#include "PrismPreviewTheme.h"
#include "Styling/AppStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Themes/PrismThemeFamily.h"
#include "ToolMenus.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismThemeStatusBar"

namespace PrismThemeStatusBarPrivate
{
	const FName Entry(TEXT("PrismThemes"));
	constexpr float IconSize = 14.f;
	constexpr float IconGap = 5.f;

	/** The engine names a status bar's menu after the app its window belongs to. */
	const TCHAR* const ButtonBars[] = { TEXT("LevelEditor.StatusBar.ToolBar"), TEXT("PrismAssetEditorApp.ToolBar") };
	/** Every Blueprint editor has the same one, so there it stays out of the way until it has something to say. */
	const TCHAR* const WarningBar = TEXT("BlueprintEditorApp.ToolBar");

	bool IsPreviewing()
	{
		return PrismPreviewTheme::GetForAll() != nullptr;
	}

	TSharedRef<SWidget> MakeMenu()
	{
		FMenuBuilder Menu(/*bInShouldCloseWindowAfterMenuSelection*/ true, nullptr);
		if (IsPreviewing())
		{
			Menu.BeginSection(NAME_None, LOCTEXT("PreviewSection", "Preview"));
			Menu.AddMenuEntry(LOCTEXT("EndPreview", "End Preview"), LOCTEXT("EndPreviewTip", "Shows every Widget Blueprint with its own theme again"),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), TEXT("Icons.X")), FUIAction(FExecuteAction::CreateLambda([]() { PrismPreviewTheme::SetForAll(nullptr); })));
			Menu.EndSection();
		}
		Menu.BeginSection(NAME_None, LOCTEXT("ThemesSection", "Open in the Token Editor"));
		for (UPrismTheme* Theme : PrismThemeFamily::GetAll())
		{
			Menu.AddMenuEntry(PrismThemeFamily::GetTitle(*Theme), FText::FromString(Theme->GetPathName()), PrismEditorStyle::GetIcon(PrismEditorStyle::Token),
				FUIAction(FExecuteAction::CreateLambda([Weak = TWeakObjectPtr<UPrismTheme>(Theme)]()
				{
					if (UPrismTheme* Chosen = Weak.Get())
					{
						GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Chosen);
					}
				})));
		}
		Menu.EndSection();
		return Menu.MakeWidget();
	}

	void Extend(const TCHAR* Bar, bool bWarningOnly)
	{
		FToolMenuSection& Section = UToolMenus::Get()->ExtendMenu(Bar)->FindOrAddSection(TEXT("PrismUI"));
		// Dynamic: each window needs a button of its own.
		Section.AddDynamicEntry(Entry, FNewToolMenuSectionDelegate::CreateLambda([bWarningOnly](FToolMenuSection& InSection)
		{
			InSection.AddEntry(FToolMenuEntry::InitWidget(Entry, PrismThemeStatusBar::MakeButton(bWarningOnly), FText::GetEmpty(), /*bNoIndent*/ true, /*bSearchable*/ false));
		}));
	}
}

void PrismThemeStatusBar::RegisterMenu()
{
	using namespace PrismThemeStatusBarPrivate;
	for (const TCHAR* Bar : ButtonBars)
	{
		Extend(Bar, /*bWarningOnly*/ false);
	}
	Extend(WarningBar, /*bWarningOnly*/ true);
}

FText PrismThemeStatusBar::GetLabel()
{
	const UPrismTheme* Shown = PrismPreviewTheme::GetForAll();
	return Shown ? FText::Format(LOCTEXT("Previewing", "Previewing Theme: {0}"), PrismThemeFamily::GetTitle(*Shown)) : LOCTEXT("Themes", "Prism Themes");
}

TSharedRef<SWidget> PrismThemeStatusBar::MakeButton(bool bWarningOnly)
{
	using namespace PrismThemeStatusBarPrivate;
	return SNew(SBorder)
		.Padding(0.f)
		.VAlign(VAlign_Center)
		.BorderImage_Lambda([]() { return IsPreviewing() ? PrismEditorStyle::GetBrush(PrismEditorStyle::ChipMissing) : FAppStyle::GetNoBrush(); })
		.Visibility_Lambda([bWarningOnly]() { return !bWarningOnly || IsPreviewing() ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(SComboButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.MenuPlacement(MenuPlacement_AboveAnchor)
			.ToolTipText_Lambda([]()
			{
				return IsPreviewing() ? LOCTEXT("PreviewingTip", "The Token Editor shows every Widget Blueprint in the designer with this theme, not with its own. Click to end it or to open a theme.")
					: LOCTEXT("ThemesTip", "The project's Prism themes. Click one to open it in the Token Editor.");
			})
			.OnGetMenuContent_Static(&MakeMenu)
			.ButtonContent()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.f, 0.f, IconGap, 0.f)
				[
					SNew(SImage)
					.Image_Lambda([]() { return IsPreviewing() ? FAppStyle::GetBrush("Icons.Warning") : PrismEditorStyle::GetBrush(PrismEditorStyle::Mark); })
					.DesiredSizeOverride(FVector2D(IconSize))
					.ColorAndOpacity_Lambda([]() { return FSlateColor(IsPreviewing() ? PrismEditorStyle::Amber : PrismEditorStyle::Purple); })
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_Static(&PrismThemeStatusBar::GetLabel)
					.ColorAndOpacity_Lambda([]() { return IsPreviewing() ? FSlateColor(PrismEditorStyle::AmberText) : FSlateColor::UseForeground(); })
				]
			]
		];
}

#undef LOCTEXT_NAMESPACE
