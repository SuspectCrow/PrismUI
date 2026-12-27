#include "Gradient/SPrismGradientToolbar.h"

#include "ContentBrowserModule.h"
#include "DetailLayoutBuilder.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Gradient/PrismGradientEditSession.h"
#include "IContentBrowserSingleton.h"
#include "Misc/PackageName.h"
#include "PrismEditorStyle.h"
#include "PrismTextureBaker.h"
#include "Styles/PrismGradientPreset.h"
#include "Styling/AppStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientToolbarPrivate
{
	const TCHAR* DefaultFolder = TEXT("/Game");
	const TCHAR* DefaultAssetName = TEXT("UI_Gradient");
	/** The folder of the last preset saved, for the next one. */
	FString GLastFolder;

	void Notify(const FText& Text, bool bSuccess)
	{
		FNotificationInfo Info(Text);
		Info.ExpireDuration = 4.f;
		if (const TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
		{
			Item->SetCompletionState(bSuccess ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
		}
	}
}

void SPrismGradientSource::Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientEditSession>& InSession)
{
	Session = InSession;

	ChildSlot
	[
		SNew(SBox)
		.Visibility(this, &SPrismGradientSource::GetSourceVisibility)
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.Text(this, &SPrismGradientSource::GetSourceText)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(4.f, 0.f, 0.f, 0.f)
			[
				SNew(SButton)
				.Text(LOCTEXT("OpenPreset", "Open Preset"))
				.ToolTipText(LOCTEXT("OpenPresetTip", "Opens the preset asset. Its changes show in every gradient that uses it."))
				.OnClicked(this, &SPrismGradientSource::OnOpenPreset)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(4.f, 0.f, 0.f, 0.f)
			[
				SNew(SButton)
				.Text(LOCTEXT("Detach", "Detach"))
				.ToolTipText(LOCTEXT("DetachTip", "Copies the preset's stops and blend into this gradient and clears its preset and Gradient Token, so they can be edited here. The preset itself is not changed."))
				.OnClicked(this, &SPrismGradientSource::OnDetach)
			]
		]
	];
}

void SPrismGradientFooter::Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientEditSession>& InSession)
{
	Session = InSession;

	ChildSlot
	.HAlign(HAlign_Left)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.Visibility(this, &SPrismGradientFooter::GetSaveVisibility)
			.ToolTipText(LOCTEXT("SaveAsPresetTip", "Saves these stops and this blend as a new Prism Gradient Preset asset and makes this gradient use it."))
			.OnClicked(this, &SPrismGradientFooter::OnSaveAsPreset)
			[
				SNew(STextBlock)
				.ColorAndOpacity(PrismEditorStyle::ChipText)
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.Text(LOCTEXT("SaveAsPreset", "Save as Preset..."))
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(4.f, 0.f, 0.f, 0.f)
		[
			SNew(SComboButton)
			.ComboButtonStyle(FAppStyle::Get(), "SimpleComboButton")
			.IsEnabled(this, &SPrismGradientFooter::CanBake)
			.ToolTipText(LOCTEXT("BakeTip", "Draws the gradient as it is drawn here (its type, angle and colours in this theme) into a new square texture beside the edited asset. The texture is not saved yet."))
			.ButtonContent()
			[
				SNew(STextBlock)
				.ColorAndOpacity(PrismEditorStyle::ChipText)
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.Text(LOCTEXT("Bake", "Bake to Texture"))
			]
			.OnGetMenuContent(this, &SPrismGradientFooter::MakeBakeMenu)
		]
	];
}

bool SPrismGradientFooter::CanBake() const
{
	const TSharedPtr<FPrismGradientEditSession> Pinned = Session.Pin();
	return Pinned.IsValid() && !Pinned->HasMultipleValues() && !Pinned->GetStops().IsEmpty();
}

TSharedRef<SWidget> SPrismGradientFooter::MakeBakeMenu() const
{
	FMenuBuilder Menu(/*bShouldCloseWindowAfterMenuSelection*/ true, nullptr);
	for (const int32 Size : PrismTextureBaker::MenuSizes)
	{
		Menu.AddMenuEntry(
			FText::Format(LOCTEXT("BakeSize", "{0} x {0}"), Size),
			FText::Format(LOCTEXT("BakeSizeTip", "Bakes the gradient into a new {0} x {0} texture beside the edited asset."), Size),
			FSlateIcon(),
			FUIAction(FExecuteAction::CreateLambda([WeakSession = Session, Size]()
			{
				if (const TSharedPtr<FPrismGradientEditSession> Pinned = WeakSession.Pin())
				{
					Pinned->BakeToTexture(Size);
				}
			})));
	}
	return Menu.MakeWidget();
}

EVisibility SPrismGradientSource::GetSourceVisibility() const
{
	const TSharedPtr<FPrismGradientEditSession> Pinned = Session.Pin();
	return Pinned.IsValid() && Pinned->GetPreset() ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SPrismGradientFooter::GetSaveVisibility() const
{
	const TSharedPtr<FPrismGradientEditSession> Pinned = Session.Pin();
	return Pinned.IsValid() && Pinned->HasPresetProperty() && Pinned->CanEdit() ? EVisibility::Visible : EVisibility::Collapsed;
}

FText SPrismGradientSource::GetSourceText() const
{
	const TSharedPtr<FPrismGradientEditSession> Pinned = Session.Pin();
	const UPrismGradientPreset* Preset = Pinned.IsValid() ? Pinned->GetPreset() : nullptr;
	if (Preset && !Pinned->GetThemeGradient().IsNone())
	{
		return FText::Format(LOCTEXT("ThemeGradientText", "The colours come from the theme's {0}, the preset {1}. Edit them there, or detach to edit them here."),
			FText::FromName(Pinned->GetThemeGradient()), FText::FromString(Preset->GetName()));
	}
	return Preset
		? FText::Format(LOCTEXT("PresetText", "The colours come from the preset {0}. Edit them there, or detach to edit them here."), FText::FromString(Preset->GetName()))
		: FText::GetEmpty();
}

FReply SPrismGradientSource::OnOpenPreset() const
{
	const TSharedPtr<FPrismGradientEditSession> Pinned = Session.Pin();
	if (UPrismGradientPreset* Preset = Pinned.IsValid() ? Pinned->GetPreset() : nullptr; Preset && GEditor)
	{
		GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Preset);
	}
	return FReply::Handled();
}

FReply SPrismGradientSource::OnDetach() const
{
	if (const TSharedPtr<FPrismGradientEditSession> Pinned = Session.Pin())
	{
		Pinned->DetachPreset();
	}
	return FReply::Handled();
}

FReply SPrismGradientFooter::OnSaveAsPreset() const
{
	using namespace PrismGradientToolbarPrivate;
	const TSharedPtr<FPrismGradientEditSession> Pinned = Session.Pin();
	if (!Pinned.IsValid() || !Pinned->CanEdit())
	{
		return FReply::Handled();
	}

	FSaveAssetDialogConfig Config;
	Config.DialogTitleOverride = LOCTEXT("SaveDialogTitle", "Save Gradient as Preset");
	Config.DefaultPath = GLastFolder.IsEmpty() ? DefaultFolder : GLastFolder;
	Config.DefaultAssetName = DefaultAssetName;
	Config.ExistingAssetPolicy = ESaveAssetDialogExistingAssetPolicy::Disallow;
	Config.AssetClassNames.Add(UPrismGradientPreset::StaticClass()->GetClassPathName());
	const FString ObjectPath = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser")).Get().CreateModalSaveAssetDialog(Config);
	if (ObjectPath.IsEmpty())
	{
		return FReply::Handled();
	}

	const FString PackageName = FPackageName::ObjectPathToPackageName(ObjectPath);
	const FString Folder = FPackageName::GetLongPackagePath(PackageName);
	const FString AssetName = FPackageName::GetLongPackageAssetName(PackageName);
	UPrismGradientPreset* Preset = Pinned->SaveAsPreset(Folder, AssetName);
	// Only the new package is saved: the person's other unsaved work stays as it is.
	if (!Preset || !UEditorLoadingAndSavingUtils::SavePackages({ Preset->GetPackage() }, false))
	{
		Notify(FText::Format(LOCTEXT("SaveFailed", "Could not save the gradient as {0}. See the Output Log."), FText::FromString(PackageName)), false);
		return FReply::Handled();
	}
	GLastFolder = Folder;
	Notify(FText::Format(LOCTEXT("Saved", "Saved the gradient as {0}; it now uses that preset."), FText::FromString(PackageName)), true);
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
