#include "PrismPaletteIcons.h"

#include "Blueprint/UserWidget.h"
#include "Modules/ModuleManager.h"
#include "Styling/SlateIconFinder.h"
#include "UMGEditorModule.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "WorkflowOrientedApp/WorkflowTabFactory.h"
#include "WorkflowOrientedApp/WorkflowTabManager.h"

namespace PrismPaletteIconsPrivate
{
	const FName UMGEditorName(TEXT("UMGEditor"));
	/** The palette's tab, its row and the parts of the row, by the engine's names: a changed one leaves the engine's icons. */
	const FName PaletteTab(TEXT("WidgetTemplates"));
	const FName RowType(TEXT("SPaletteViewItem"));
	const FName ImageType(TEXT("SImage"));
	const FName TextType(TEXT("STextBlock"));

	FDelegateHandle TabsHandle;

	/** Around the palette: gives the rows on screen their icon. The list makes rows while it scrolls, so it looks at each frame. */
	class SPrismPaletteIcons : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPrismPaletteIcons) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			for (const UClass* Class : TObjectRange<UClass>())
			{
				if (Class->IsNative() && Class->IsChildOf(UUserWidget::StaticClass()))
				{
					const FSlateIcon Icon = FSlateIconFinder::FindIconForClass(Class);
					if (Icon.GetStyleSetName().ToString().StartsWith(TEXT("Prism")))
					{
						Icons.Add(Class->GetDisplayNameText().ToString(), Icon.GetIcon());
					}
				}
			}
			ChildSlot[InArgs._Content.Widget];
		}

		virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
		{
			SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
			VisitRows(ChildSlot.GetWidget());
		}

	private:
		/** What the palette calls a widget, and its icon. */
		TMap<FString, const FSlateBrush*> Icons;

		void VisitRows(const TSharedRef<SWidget>& Widget) const
		{
			const bool bRow = Widget->GetType() == RowType;
			FChildren* Children = Widget->GetChildren();
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				if (bRow)
				{
					SetRowIcon(Children->GetChildAt(Index));
				}
				else
				{
					VisitRows(Children->GetChildAt(Index));
				}
			}
		}

		/** The row's box: a favorite toggle, the icon, the name. */
		void SetRowIcon(const TSharedRef<SWidget>& Box) const
		{
			FChildren* Parts = Box->GetChildren();
			TSharedPtr<SImage> Image;
			for (int32 Index = 0; Index < Parts->Num(); ++Index)
			{
				const TSharedRef<SWidget> Part = Parts->GetChildAt(Index);
				if (Part->GetType() == ImageType)
				{
					Image = StaticCastSharedRef<SImage>(Part);
				}
				else if (Image.IsValid() && Part->GetType() == TextType)
				{
					if (const FSlateBrush* const* Icon = Icons.Find(StaticCastSharedRef<STextBlock>(Part)->GetText().ToString()))
					{
						Image->SetImage(*Icon);
					}
				}
			}
		}
	};

	/** The palette's own factory with the icons around what it makes. */
	class FPrismPaletteFactory : public FWorkflowTabFactory
	{
	public:
		explicit FPrismPaletteFactory(const TSharedRef<FWorkflowTabFactory>& InPalette)
			: FWorkflowTabFactory(*InPalette)
			, Palette(InPalette)
		{
		}

		virtual TSharedRef<SWidget> CreateTabBody(const FWorkflowTabSpawnInfo& Info) const override
		{
			return SNew(SPrismPaletteIcons)[Palette->CreateTabBody(Info)];
		}

	private:
		TSharedRef<FWorkflowTabFactory> Palette;
	};

	void WrapPalette(const FWidgetBlueprintApplicationMode& Mode, FWorkflowAllowedTabSet& Tabs)
	{
		if (const TSharedPtr<FWorkflowTabFactory> Palette = Tabs.GetFactory(PaletteTab))
		{
			Tabs.UnregisterFactory(PaletteTab);
			Tabs.RegisterFactory(MakeShared<FPrismPaletteFactory>(Palette.ToSharedRef()));
		}
	}
}

void PrismPaletteIcons::Startup()
{
	using namespace PrismPaletteIconsPrivate;
	TabsHandle = FModuleManager::LoadModuleChecked<IUMGEditorModule>(UMGEditorName).OnRegisterTabsForEditor().AddStatic(&WrapPalette);
}

void PrismPaletteIcons::Shutdown()
{
	using namespace PrismPaletteIconsPrivate;
	if (IUMGEditorModule* UMGEditor = FModuleManager::GetModulePtr<IUMGEditorModule>(UMGEditorName))
	{
		UMGEditor->OnRegisterTabsForEditor().Remove(TabsHandle);
	}
}
