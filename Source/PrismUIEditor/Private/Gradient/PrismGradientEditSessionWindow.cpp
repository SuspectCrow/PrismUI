// The session's place in the editor: its row in the Details panel and the one gradient window.
#include "Gradient/PrismGradientEditSession.h"

#include "Containers/Ticker.h"
#include "DetailLayoutBuilder.h"
#include "Framework/Application/SlateApplication.h"
#include "Gradient/PrismGradientModel.h"
#include "Gradient/PrismGradientWindow.h"
#include "Gradient/SPrismGradientPanel.h"
#include "Gradient/SPrismGradientStrip.h"
#include "PropertyCustomizationHelpers.h"
#include "PropertyHandle.h"
#include "Styles/PrismGradientPreset.h"
#include "Styling/AppStyle.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientWindowPrivate
{
	/** How long a window whose session went away waits for a new session of the same property: the Details panel can take a few frames to make its new rows. */
	constexpr float OrphanCloseDelaySeconds = 0.5f;
	const FVector2D WindowSize(420.f, 460.f);
	/** With the kinds of fill above, and room for a material's settings. */
	const FVector2D FillWindowSize(420.f, 540.f);
	constexpr float PreviewStripHeight = 18.f;
	constexpr float PresetPickerWidth = 160.f;

	bool CloseOrphan(uint32 Generation)
	{
		FPrismGradientWindow& Open = FPrismGradientWindow::Get();
		if (Open.Session == nullptr && Open.Generation == Generation)
		{
			if (const TSharedPtr<SWindow> Window = Open.Window.Pin())
			{
				Window->RequestDestroyWindow();
			}
			Open = FPrismGradientWindow();
		}
		return false;
	}
}

FPrismGradientWindow& FPrismGradientWindow::Get()
{
	static FPrismGradientWindow Open;
	return Open;
}

void FPrismGradientWindow::Orphan()
{
	Session = nullptr;
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Orphaned = Generation](float) { return PrismGradientWindowPrivate::CloseOrphan(Orphaned); }),
		PrismGradientWindowPrivate::OrphanCloseDelaySeconds);
}

void FPrismGradientWindow::OnClosed(const TSharedRef<SWindow>& Closed)
{
	if (Get().Window == Closed)
	{
		Get() = FPrismGradientWindow();
	}
}

TSharedPtr<FPrismGradientEditSession> FPrismGradientEditSession::GetOpen()
{
	const FPrismGradientWindow& Open = FPrismGradientWindow::Get();
	return Open.Session && Open.Window.IsValid() ? Open.Session->AsShared().ToSharedPtr() : nullptr;
}

void FPrismGradientEditSession::Attach()
{
	View->Session = AsShared();
	if (PresetHandle.IsValid())
	{
		ObjectChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &FPrismGradientEditSession::OnObjectPropertyChanged);
	}
	Refresh();
	const FPrismGradientWindow& Open = FPrismGradientWindow::Get();
	if (const TSharedPtr<SWindow> Window = Open.Window.Pin(); Window.IsValid() && Open.Key == Key)
	{
		ShowInWindow(Window.ToSharedRef());
	}
}

TSharedRef<SWidget> FPrismGradientEditSession::MakePreviewRow(bool bWithPreset)
{
	using namespace PrismGradientWindowPrivate;
	TSharedRef<SWidget> Strip = SNew(SBox)
		.VAlign(VAlign_Center)
		.Padding(0.f, 2.f, 4.f, 2.f)
		[
			SNew(SBorder)
			.Padding(0.f)
			.BorderImage(FAppStyle::GetBrush("NoBorder"))
			.Cursor(EMouseCursor::Hand)
			.ToolTipText(LOCTEXT("PreviewTip", "The gradient. Click to edit it in its window. While that is open, a widget selected in the designer shows the gradient's line, to drag on the shape itself."))
			.OnMouseButtonDown(FPointerEventHandler::CreateSPLambda(this, [this](const FGeometry&, const FPointerEvent& Event)
			{
				if (Event.GetEffectingButton() != EKeys::LeftMouseButton)
				{
					return FReply::Unhandled();
				}
				OpenWindow();
				return FReply::Handled();
			}))
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBox)
					.HeightOverride(PreviewStripHeight)
					[
						SNew(SPrismGradientStrip, Model)
					]
				]
				+ SOverlay::Slot()
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.Text(LOCTEXT("MultipleValues", "Multiple Values"))
					.Visibility(TAttribute<EVisibility>::CreateSPLambda(this, [this]() { return bMultipleValues ? EVisibility::HitTestInvisible : EVisibility::Collapsed; }))
				]
			]
		];
	if (!PresetHandle.IsValid() || !bWithPreset)
	{
		PreviewWidget = Strip;
		return Strip;
	}

	// The preset beside the strip: picking one shows its colours there at once.
	TSharedRef<SWidget> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		[
			Strip
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(PresetPickerWidth)
			.IsEnabled(TAttribute<bool>::CreateSPLambda(this, [this]() { return ThemeGradient.IsNone(); }))
			.ToolTipText(LOCTEXT("PresetTip", "A Prism Gradient Preset: shared colours, drawn instead of the stops here. Edit the preset to change every gradient that uses it. Off while the Gradient Token picks one from the theme."))
			[
				SNew(SObjectPropertyEntryBox)
				.PropertyHandle(PresetHandle)
				.AllowedClass(UPrismGradientPreset::StaticClass())
				.DisplayThumbnail(false)
			]
		];
	PreviewWidget = Row;
	return Row;
}

void FPrismGradientEditSession::OpenWindow(const TSharedPtr<SWidget>& InParent)
{
	using namespace PrismGradientWindowPrivate;
	// A kind asked for the last time and never given an image: the window opens on what the fill is.
	View->AskedTab.Reset();
	FPrismGradientWindow& Open = FPrismGradientWindow::Get();
	if (const TSharedPtr<SWindow> Existing = Open.Window.Pin())
	{
		if (Open.Session != this)
		{
			ShowInWindow(Existing.ToSharedRef());
		}
		Existing->BringToFront();
		return;
	}

	const TSharedRef<SWindow> Window = SNew(SWindow)
		.Title(Title)
		.ClientSize(bFill ? FillWindowSize : WindowSize)
		.SizingRule(ESizingRule::UserSized)
		.SupportsMaximize(false)
		.SupportsMinimize(false);
	Window->SetOnWindowClosed(FOnWindowClosed::CreateStatic(&FPrismGradientWindow::OnClosed));
	Open.Window = Window;
	ShowInWindow(Window);

	const TSharedPtr<SWidget> Preview = InParent.IsValid() ? InParent : PreviewWidget.Pin();
	const TSharedPtr<SWindow> Parent = Preview.IsValid() ? FSlateApplication::Get().FindWidgetWindow(Preview.ToSharedRef()) : nullptr;
	if (Parent.IsValid())
	{
		FSlateApplication::Get().AddWindowAsNativeChild(Window, Parent.ToSharedRef());
	}
	else
	{
		FSlateApplication::Get().AddWindow(Window);
	}
	if (const TSharedPtr<SPrismGradientPanel> PinnedPanel = Panel.Pin())
	{
		FSlateApplication::Get().SetKeyboardFocus(PinnedPanel, EFocusCause::SetDirectly);
	}
}

void FPrismGradientEditSession::ShowInWindow(const TSharedRef<SWindow>& Window)
{
	FPrismGradientWindow& Open = FPrismGradientWindow::Get();
	if (Open.View.IsValid() && Open.Key == Key)
	{
		// The same gradient after a refresh: what was selected still is, unless stops came or went.
		View = Open.View.ToSharedRef();
		View->Session = AsShared();
		Refresh();
	}
	Open.Key = Key;
	Open.View = View;
	Open.Session = this;
	++Open.Generation;
	const TSharedRef<SPrismGradientPanel> NewPanel = SNew(SPrismGradientPanel, AsShared());
	Panel = NewPanel;
	Window->SetTitle(Title);
	Window->SetContent(NewPanel);
	// The panel answers Ctrl+Z in the window; after an undo there the Details panel hands the window a new panel.
	if (Window->IsActive())
	{
		FSlateApplication::Get().SetKeyboardFocus(NewPanel, EFocusCause::SetDirectly);
	}
}

#undef LOCTEXT_NAMESPACE
