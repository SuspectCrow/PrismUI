#include "PrismDesignerCopy.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Editor.h"
#include "Framework/Commands/GenericCommands.h"
#include "Framework/Commands/UICommandList.h"
#include "Misc/CoreDelegates.h"
#include "PrismEditorClasses.h"
#include "ScopedTransaction.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintEditor.h"

namespace PrismDesignerCopyPrivate
{
	const FName EditorName(TEXT("WidgetBlueprintEditor"));

	FDelegateHandle PostInitHandle;
	FDelegateHandle OpenedHandle;
	/** The editors that are done, by their command lists. */
	TArray<TWeakPtr<FUICommandList>> Hooked;

	/** The slot of the one selected widget, when it is Prism's and on a canvas. */
	UCanvasPanelSlot* FindSource(const FWidgetBlueprintEditor& Editor)
	{
		const TSet<FWidgetReference>& Selected = Editor.GetSelectedWidgets();
		const UWidget* Widget = Selected.Num() == 1 ? Selected.CreateConstIterator()->GetTemplate() : nullptr;
		return Widget && PrismEditorClasses::FindPrismClass(Widget->GetClass()) ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr;
	}

	/** Moves a slot to the place of another without changing its size. A stretched side keeps its size by its far offset. */
	void MoveTo(UCanvasPanelSlot& Slot, const FAnchorData& Place)
	{
		FMargin Offsets = Slot.GetOffsets();
		if (Place.Anchors.IsStretchedHorizontal())
		{
			Offsets.Right += Offsets.Left - Place.Offsets.Left;
		}
		if (Place.Anchors.IsStretchedVertical())
		{
			Offsets.Bottom += Offsets.Top - Place.Offsets.Top;
		}
		Offsets.Left = Place.Offsets.Left;
		Offsets.Top = Place.Offsets.Top;
		Slot.Modify();
		Slot.SetOffsets(Offsets);
	}

	void Run(const TWeakPtr<FWidgetBlueprintEditor>& WeakEditor, const FExecuteAction& Original, const FText& Title)
	{
		const TSharedPtr<FWidgetBlueprintEditor> Editor = WeakEditor.Pin();
		const UCanvasPanelSlot* Source = Editor.IsValid() ? FindSource(*Editor) : nullptr;
		const UPanelWidget* Canvas = Source ? Source->Parent.Get() : nullptr;
		if (!Canvas)
		{
			Original.ExecuteIfBound();
			return;
		}

		// The engine's step and the move are one undo step.
		const FScopedTransaction Transaction(Title);
		const FAnchorData Place = Source->GetLayout();
		const TArray<UWidget*> Before = Canvas->GetAllChildren();
		// For several widgets pasted together: they keep their distances from the first.
		Editor->PasteDropLocation = FVector2D(Place.Offsets.Left, Place.Offsets.Top);
		Original.ExecuteIfBound();

		TArray<UWidget*> Added = Canvas->GetAllChildren();
		Added.RemoveAll([&Before](UWidget* Widget) { return Before.Contains(Widget); });
		UCanvasPanelSlot* Slot = Added.Num() == 1 ? Cast<UCanvasPanelSlot>(Added[0]->Slot) : nullptr;
		if (!Slot || !(Slot->GetAnchors() == Place.Anchors) || Slot->GetAlignment() != Place.Alignment)
		{
			return;
		}
		MoveTo(*Slot, Place);
		const UWidget* Preview = Editor->GetReferenceFromTemplate(Added[0]).GetPreview();
		if (UCanvasPanelSlot* PreviewSlot = Preview ? Cast<UCanvasPanelSlot>(Preview->Slot) : nullptr)
		{
			MoveTo(*PreviewSlot, Place);
		}
	}

	void OnOpened(UObject* Asset)
	{
		UAssetEditorSubsystem* Editors = GEditor ? GEditor->GetEditorSubsystem<UAssetEditorSubsystem>() : nullptr;
		IAssetEditorInstance* Instance = Editors && Cast<UWidgetBlueprint>(Asset) ? Editors->FindEditorForAsset(Asset, /*bFocusIfOpen*/ false) : nullptr;
		if (Instance && Instance->GetEditorName() == EditorName)
		{
			PrismDesignerCopy::Hook(*static_cast<FWidgetBlueprintEditor*>(Instance));
		}
	}

	void Bind()
	{
		if (UAssetEditorSubsystem* Editors = GEditor ? GEditor->GetEditorSubsystem<UAssetEditorSubsystem>() : nullptr)
		{
			OpenedHandle = Editors->OnAssetEditorOpened().AddStatic(&OnOpened);
		}
	}
}

void PrismDesignerCopy::Hook(FWidgetBlueprintEditor& Editor)
{
	using namespace PrismDesignerCopyPrivate;
	const TSharedPtr<FUICommandList> Commands = Editor.DesignerCommandList;
	Hooked.RemoveAll([](const TWeakPtr<FUICommandList>& List) { return !List.IsValid(); });
	if (!Commands.IsValid() || Hooked.Contains(Commands))
	{
		return;
	}
	Hooked.Add(Commands);
	const TWeakPtr<FWidgetBlueprintEditor> WeakEditor = StaticCastSharedRef<FWidgetBlueprintEditor>(Editor.AsShared());
	for (const TSharedPtr<FUICommandInfo>& Command : { FGenericCommands::Get().Duplicate, FGenericCommands::Get().Paste })
	{
		if (const FUIAction* Found = Commands->GetActionForCommand(Command))
		{
			FUIAction Action = *Found;
			Action.ExecuteAction = FExecuteAction::CreateLambda([WeakEditor, Original = Found->ExecuteAction, Title = Command->GetLabel()]()
			{
				Run(WeakEditor, Original, Title);
			});
			Commands->MapAction(Command, Action);
		}
	}
}

void PrismDesignerCopy::Startup()
{
	using namespace PrismDesignerCopyPrivate;
	if (GEditor)
	{
		Bind();
	}
	else
	{
		PostInitHandle = FCoreDelegates::GetOnPostEngineInit().AddStatic(&Bind);
	}
}

void PrismDesignerCopy::Shutdown()
{
	using namespace PrismDesignerCopyPrivate;
	FCoreDelegates::GetOnPostEngineInit().Remove(PostInitHandle);
	if (UAssetEditorSubsystem* Editors = UObjectInitialized() && GEditor ? GEditor->GetEditorSubsystem<UAssetEditorSubsystem>() : nullptr)
	{
		Editors->OnAssetEditorOpened().Remove(OpenedHandle);
	}
	Hooked.Reset();
}
