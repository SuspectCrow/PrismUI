#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "Components/CanvasPanel.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/NamedSlot.h"
#include "Components/PanelWidget.h"
#include "Components/Spacer.h"
#include "Editor.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/FeedbackContext.h"
#include "PrismDefaultContent.h"
#include "Widgets/PrismActionBar.h"
#include "Widgets/PrismKeyHint.h"
#include "Widgets/PrismKeySelector.h"
#include "Widgets/PrismRadioGroup.h"
#include "Widgets/PrismReveal.h"
#include "Widgets/PrismSection.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismTabBar.h"
#include "Components/MenuAnchor.h"
#include "Styles/PrismDialogStyle.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismDialog.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismStepper.h"
#include "Widgets/PrismToast.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismDefaultContentTestsPrivate
{
	/** Makes a Widget Blueprint the way the Content Browser does, through the engine's factory. */
	UWidgetBlueprint* CreateWithFactory(UClass* ParentClass, const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/PrismDefaultContent/%s"), Name));
		UWidgetBlueprintFactory* Factory = NewObject<UWidgetBlueprintFactory>();
		Factory->ParentClass = ParentClass;
		return Cast<UWidgetBlueprint>(Factory->FactoryCreateNew(UWidgetBlueprint::StaticClass(), Package, Name, RF_Public | RF_Standalone | RF_Transactional, nullptr, GWarn));
	}

	/** Saves the Blueprint's package to a scratch file: fails as the editor's Save does on a reference it cannot keep. */
	bool SavesCleanly(UWidgetBlueprint& Blueprint)
	{
		const FString File = FPaths::CreateTempFilename(*FPaths::ProjectSavedDir(), TEXT("PrismDefaultContent"), TEXT(".uasset"));
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		Args.Error = GWarn;
		const bool bSaved = UPackage::SavePackage(Blueprint.GetPackage(), &Blueprint, *File, Args);
		IFileManager::Get().Delete(*File);
		return bSaved;
	}

	bool HasTransientWidget(const UWidgetTree& Tree)
	{
		bool bFound = false;
		Tree.ForEachWidget([&bFound](const UWidget* Widget) { bFound |= Widget->HasAnyFlags(RF_Transient); });
		return bFound;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDefaultContentTest, "PrismUI.Editor.DefaultContent",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismDefaultContentTest::RunTest(const FString& Parameters)
{
	using namespace PrismDefaultContentTestsPrivate;

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("An editor world"), World))
	{
		return false;
	}

	// A new Blueprint from Prism Dialog starts with the dialog's ready layout instead of an empty canvas.
	UWidgetBlueprint* DialogBlueprint = CreateWithFactory(UPrismDialog::StaticClass(), TEXT("WBP_PrismDefaultDialog"));
	if (!TestNotNull(TEXT("The factory makes the Blueprint"), DialogBlueprint))
	{
		return false;
	}
	UWidgetTree* Tree = DialogBlueprint->WidgetTree;
	UPrismShape* Backdrop = Cast<UPrismShape>(Tree->RootWidget);
	TestTrue(TEXT("Its root is the dialog's Backdrop, not a canvas"), Backdrop && Backdrop->GetFName() == TEXT("Backdrop"));
	for (const TCHAR* Part : { TEXT("Panel"), TEXT("TitleText"), TEXT("BodyText"), TEXT("ButtonPanel") })
	{
		TestNotNull(FString::Printf(TEXT("...with %s"), Part), Tree->FindWidget(FName(Part)));
	}
	TestFalse(TEXT("The parts are saved with the asset"), HasTransientWidget(*Tree));
	TestTrue(TEXT("...and start with the look"), Backdrop && Backdrop->GetAppearance().Fills.Num() == 1 && Backdrop->GetAppearance().Fills[0].Color.Token == FName(TEXT("Overlay")));
	TestTrue(TEXT("It saves"), SavesCleanly(*DialogBlueprint));

	FKismetEditorUtilities::CompileBlueprint(DialogBlueprint);
	UPrismDialog* Dialog = CreateWidget<UPrismDialog>(World, DialogBlueprint->GeneratedClass.Get());
	if (!TestNotNull(TEXT("A dialog of the Blueprint"), Dialog))
	{
		return false;
	}
	TestTrue(TEXT("Its parts are bound by name"), Dialog->GetBackdrop() && Dialog->GetPanel() && Dialog->GetTitleText() && Dialog->GetBodyText() && Dialog->GetButtonPanel());
	FPrismDialogButton Ok;
	Ok.Id = TEXT("Ok");
	Ok.Label = FText::FromString(TEXT("Ok"));
	Dialog->SetContent(FText::FromString(TEXT("Title")), FText::GetEmpty(), { Ok });
	TestTrue(TEXT("...and filled"), Dialog->GetButtonPanel()->GetChildrenCount() == 1 && Dialog->GetButton(TEXT("Ok")) != nullptr);
	UPrismDialogStyle* Style = NewObject<UPrismDialogStyle>(GetTransientPackage());
	Style->Look.Backdrop.BackgroundBlur = 6.f;
	Dialog->SetStyle(Style);
	TestEqual(TEXT("A style drives the Blueprint's Backdrop too"), Dialog->GetBackdrop()->GetAppearance().BackgroundBlur, 6.f);

	// A Prism Button keeps only its content: CommonUI adds its internal button when the widget starts.
	UWidgetBlueprint* ButtonBlueprint = CreateWithFactory(UPrismButton::StaticClass(), TEXT("WBP_PrismDefaultButton"));
	if (!TestNotNull(TEXT("A Blueprint from Prism Button"), ButtonBlueprint))
	{
		return false;
	}
	TestTrue(TEXT("Its root is the button's Background"), ButtonBlueprint->WidgetTree->RootWidget && ButtonBlueprint->WidgetTree->RootWidget->IsA<UPrismStateShape>()
		&& ButtonBlueprint->WidgetTree->RootWidget->GetFName() == TEXT("Background"));
	TestNotNull(TEXT("...with its Label"), Cast<UPrismText>(ButtonBlueprint->WidgetTree->FindWidget(TEXT("Label"))));
	TestTrue(TEXT("It saves"), SavesCleanly(*ButtonBlueprint));
	FKismetEditorUtilities::CompileBlueprint(ButtonBlueprint);
	UPrismButton* Button = CreateWidget<UPrismButton>(World, ButtonBlueprint->GeneratedClass.Get());
	const UCommonButtonInternalBase* Internal = Button ? Cast<UCommonButtonInternalBase>(Button->WidgetTree->RootWidget) : nullptr;
	TestTrue(TEXT("A button of it is wrapped once, around the Background"), Internal && Internal->GetContent() && Internal->GetContent()->GetFName() == TEXT("Background"));
	TestTrue(TEXT("...and binds its Label"), Button && Button->GetLabel() != nullptr);

	// A key chip, and an action bar entry that holds one.
	UWidgetBlueprint* HintBlueprint = CreateWithFactory(UPrismKeyHint::StaticClass(), TEXT("WBP_PrismDefaultKeyHint"));
	TestTrue(TEXT("A Blueprint from Prism Key Hint has the chip, the hold strip and the text"), HintBlueprint
		&& HintBlueprint->WidgetTree->FindWidget(TEXT("Background")) && HintBlueprint->WidgetTree->FindWidget(TEXT("HoldFill")) && HintBlueprint->WidgetTree->FindWidget(TEXT("KeyText")));
	TestTrue(TEXT("...and saves"), HintBlueprint && !HasTransientWidget(*HintBlueprint->WidgetTree) && SavesCleanly(*HintBlueprint));
	UWidgetBlueprint* EntryBlueprint = CreateWithFactory(UPrismActionButton::StaticClass(), TEXT("WBP_PrismDefaultActionButton"));
	TestTrue(TEXT("A Blueprint from Prism Action Button has its key chip and name"), EntryBlueprint
		&& Cast<UPrismKeyHint>(EntryBlueprint->WidgetTree->FindWidget(TEXT("KeyHint"))) && EntryBlueprint->WidgetTree->FindWidget(TEXT("Label")));
	TestTrue(TEXT("...and saves"), EntryBlueprint && !HasTransientWidget(*EntryBlueprint->WidgetTree) && SavesCleanly(*EntryBlueprint));
	if (EntryBlueprint)
	{
		FKismetEditorUtilities::CompileBlueprint(EntryBlueprint);
		UPrismActionButton* Entry = CreateWidget<UPrismActionButton>(World, EntryBlueprint->GeneratedClass.Get());
		TestTrue(TEXT("An entry of it binds its key chip"), Entry && Entry->GetKeyHint() && Entry->GetKeyHint()->GetHoldFill());
	}

	// A key selector: a button around a key chip.
	UWidgetBlueprint* SelectorBlueprint = CreateWithFactory(UPrismKeySelector::StaticClass(), TEXT("WBP_PrismDefaultKeySelector"));
	TestTrue(TEXT("A Blueprint from Prism Key Selector has the button, the chip, the time strip and the text"), SelectorBlueprint
		&& SelectorBlueprint->WidgetTree->FindWidget(TEXT("Background")) && SelectorBlueprint->WidgetTree->FindWidget(TEXT("Chip"))
		&& SelectorBlueprint->WidgetTree->FindWidget(TEXT("TimeoutFill")) && SelectorBlueprint->WidgetTree->FindWidget(TEXT("KeyText")));
	TestTrue(TEXT("...and saves"), SelectorBlueprint && !HasTransientWidget(*SelectorBlueprint->WidgetTree) && SavesCleanly(*SelectorBlueprint));
	if (SelectorBlueprint)
	{
		FKismetEditorUtilities::CompileBlueprint(SelectorBlueprint);
		UPrismKeySelector* Selector = CreateWidget<UPrismKeySelector>(World, SelectorBlueprint->GeneratedClass.Get());
		TestTrue(TEXT("A selector of it binds every part"), Selector && Selector->GetBackground() && Selector->GetChip() && Selector->GetTimeoutFill() && Selector->GetKeyTextWidget());
	}

	// A notification: the strip, the icon, the texts and the time bar on a panel.
	UWidgetBlueprint* ToastBlueprint = CreateWithFactory(UPrismToast::StaticClass(), TEXT("WBP_PrismDefaultToast"));
	TestTrue(TEXT("A Blueprint from Prism Toast starts with its panel"), ToastBlueprint
		&& ToastBlueprint->WidgetTree->RootWidget && ToastBlueprint->WidgetTree->RootWidget->GetFName() == TEXT("Panel"));
	TestTrue(TEXT("...and saves"), ToastBlueprint && !HasTransientWidget(*ToastBlueprint->WidgetTree) && SavesCleanly(*ToastBlueprint));
	if (ToastBlueprint)
	{
		FKismetEditorUtilities::CompileBlueprint(ToastBlueprint);
		UPrismToast* Toast = CreateWidget<UPrismToast>(World, ToastBlueprint->GeneratedClass.Get());
		TestTrue(TEXT("A toast of it binds every part"), Toast && Toast->GetPanel() && Toast->GetStrip() && Toast->GetIconWidget() && Toast->GetTitleText() && Toast->GetBodyText() && Toast->GetTimeBar());
	}

	// A section: a background around a title, a description and a Named Slot the Blueprint offers to every instance.
	UWidgetBlueprint* SectionBlueprint = CreateWithFactory(UPrismSection::StaticClass(), TEXT("WBP_PrismDefaultSection"));
	TestTrue(TEXT("A Blueprint from Prism Section has the background, the texts and the Content slot"), SectionBlueprint
		&& SectionBlueprint->WidgetTree->FindWidget(TEXT("Background")) && SectionBlueprint->WidgetTree->FindWidget(TEXT("TitleText"))
		&& SectionBlueprint->WidgetTree->FindWidget(TEXT("DescriptionText")) && Cast<UNamedSlot>(SectionBlueprint->WidgetTree->FindWidget(UPrismSection::ContentSlotName)));
	TestTrue(TEXT("...and saves"), SectionBlueprint && !HasTransientWidget(*SectionBlueprint->WidgetTree) && SavesCleanly(*SectionBlueprint));
	if (SectionBlueprint)
	{
		FKismetEditorUtilities::CompileBlueprint(SectionBlueprint);
		UPrismSection* Section = CreateWidget<UPrismSection>(World, SectionBlueprint->GeneratedClass.Get());
		TestTrue(TEXT("A section of it binds every part"), Section && Section->GetBackground() && Section->GetTitleText() && Section->GetDescriptionText() && Section->GetContentSlot());
		TArray<FName> SlotNames;
		if (Section)
		{
			Section->GetSlotNames(SlotNames);
		}
		TestTrue(TEXT("...and offers its Content slot to the screens it is placed in"), SlotNames.Contains(UPrismSection::ContentSlotName));
		USpacer* Held = NewObject<USpacer>(Section ? static_cast<UObject*>(Section) : GetTransientPackage());
		if (Section)
		{
			Section->SetContentForSlot(UPrismSection::ContentSlotName, Held);
		}
		TestTrue(TEXT("...which holds what is put in it"), Section && Section->GetContentSlot() && Section->GetContentSlot()->GetContent() == Held);

		// The parts that close it come with the layout, unused until Collapsible is on.
		if (TestTrue(TEXT("It has the parts to close it with"), Section && Section->GetToggle() && Section->GetArrow() && Section->GetContentReveal()))
		{
			Section->TakeWidget();
			Section->SetCollapsible(true);
			Section->GetToggle()->OnClicked().Broadcast();
			TestTrue(TEXT("...and a click closes it"), !Section->IsExpanded() && !Section->GetContentReveal()->IsOpen());

			// The designer works on something in the closed content: it opens, without a change of the section.
			UPrismReveal* Reveal = Section->GetContentReveal();
			Held->SetSize(FVector2D(10.0, 50.0));
			const auto GetShownHeight = [Reveal]
			{
				const TSharedRef<SWidget> Slate = Reveal->TakeWidget();
				Slate->SlatePrepass(1.f);
				return Slate->GetDesiredSize().Y;
			};
			Reveal->OnDescendantSelectedByDesigner(Held);
			TestTrue(TEXT("Something in the closed content selected in the designer: it shows"), GetShownHeight() >= 50.0 && !Reveal->IsOpen());
			Reveal->SynchronizeProperties();
			TestTrue(TEXT("...also after an edit"), GetShownHeight() >= 50.0);
			Reveal->OnDescendantDeselectedByDesigner(Held);
			TestTrue(TEXT("...and closes when the selection leaves"), GetShownHeight() == 0.0 && !Section->IsExpanded());
			Section->ReleaseSlateResources(true);
		}

		// The Blueprint's own look (its class defaults) drives its Background part, the active look included.
		FPrismSectionLook Look;
		Look.Background.Selected.Fills.Reset();
		Look.Background.Selected.Fills.Emplace(FPrismColor(FName(TEXT("Primary")), 0.16f));
		SectionBlueprint->GeneratedClass->GetDefaultObject<UPrismSection>()->SetLook(Look);
		// As after an edit in the editor: a Blueprint class copies to new widgets what differed from the native
		// defaults when it was last compiled.
		FKismetEditorUtilities::CompileBlueprint(SectionBlueprint);
		UPrismSection* Styled = CreateWidget<UPrismSection>(World, SectionBlueprint->GeneratedClass.Get());
		if (Styled)
		{
			Styled->TakeWidget();
			Styled->SetSectionActive(true, /*bAnimate*/ false);
		}
		const UPrismStateShape* StyledBackground = Styled ? Styled->GetBackground() : nullptr;
		const TArray<FPrismFill>* ActiveFills = StyledBackground ? &StyledBackground->GetEffectiveLook().Selected.Fills : nullptr;
		TestTrue(TEXT("A section of it takes the Blueprint's look"), Styled && Styled->GetEffectiveLook().Background.Selected.Fills.Num() == 1
			&& Styled->GetEffectiveLook().Background.Selected.Fills[0].Color.Token == FName(TEXT("Primary")));
		TestTrue(TEXT("...and when active its Background is in the Selected state"), StyledBackground && StyledBackground->HasState(EPrismWidgetState::Selected));
		TestTrue(TEXT("...with the Blueprint's Selected fill"), StyledBackground && ActiveFills->Num() == 1
			&& (*ActiveFills)[0].Color.Token == FName(TEXT("Primary")) && FMath::IsNearlyEqual((*ActiveFills)[0].Color.Opacity, 0.16f));
		if (Styled)
		{
			Styled->ReleaseSlateResources(true);
		}
	}

	// A select: the anchor and its header, bound by name, so the dropdown opens in a Blueprint of it too.
	UWidgetBlueprint* SelectBlueprint = CreateWithFactory(UPrismSelect::StaticClass(), TEXT("WBP_PrismDefaultSelect"));
	TestTrue(TEXT("A Blueprint from Prism Select has the anchor and the header"), SelectBlueprint
		&& SelectBlueprint->WidgetTree->FindWidget(TEXT("Anchor")) && SelectBlueprint->WidgetTree->FindWidget(TEXT("Header")));
	TestTrue(TEXT("...and saves"), SelectBlueprint && !HasTransientWidget(*SelectBlueprint->WidgetTree) && SavesCleanly(*SelectBlueprint));
	if (SelectBlueprint)
	{
		FKismetEditorUtilities::CompileBlueprint(SelectBlueprint);
		TestTrue(TEXT("...and compiles"), SelectBlueprint->Status != BS_Error);
		UPrismSelect* Select = CreateWidget<UPrismSelect>(World, SelectBlueprint->GeneratedClass.Get());
		const UMenuAnchor* SelectAnchor = Select ? Cast<UMenuAnchor>(Select->WidgetTree->FindWidget(TEXT("Anchor"))) : nullptr;
		TestTrue(TEXT("A select of it binds its header"), Select && Select->GetHeader());
		TestTrue(TEXT("...and its anchor asks the select for the dropdown"), SelectAnchor && SelectAnchor->OnGetUserMenuContentEvent.IsBoundToObject(Select));
	}

	// A stepper: the field, its two arrows, the value and the dots.
	UWidgetBlueprint* StepperBlueprint = CreateWithFactory(UPrismStepper::StaticClass(), TEXT("WBP_PrismDefaultStepper"));
	bool bHasStepperParts = StepperBlueprint != nullptr;
	for (const TCHAR* Part : { TEXT("Background"), TEXT("PreviousButton"), TEXT("NextButton"), TEXT("ValueText"), TEXT("Pips") })
	{
		bHasStepperParts = bHasStepperParts && StepperBlueprint->WidgetTree->FindWidget(FName(Part));
	}
	TestTrue(TEXT("A Blueprint from Prism Stepper has the field, the arrows, the value and the dots"), bHasStepperParts);
	TestTrue(TEXT("...and saves"), StepperBlueprint && !HasTransientWidget(*StepperBlueprint->WidgetTree) && SavesCleanly(*StepperBlueprint));
	if (bHasStepperParts)
	{
		const UWidget* Arrow = StepperBlueprint->WidgetTree->FindWidget(TEXT("NextButton"));
		TestTrue(TEXT("...and its arrows start enabled"), Arrow->GetIsEnabled());
		FKismetEditorUtilities::CompileBlueprint(StepperBlueprint);
		TestTrue(TEXT("...and compiles"), StepperBlueprint->Status != BS_Error);
		UPrismStepper* Stepper = CreateWidget<UPrismStepper>(World, StepperBlueprint->GeneratedClass.Get());
		TestTrue(TEXT("A stepper of it binds every part"), Stepper && Stepper->GetBackground() && Stepper->GetPreviousButton() && Stepper->GetNextButton() && Stepper->GetValueText() && Stepper->GetPips());
		if (Stepper && Stepper->GetNextButton())
		{
			Stepper->AddOption(INVTEXT("Low"));
			Stepper->AddOption(INVTEXT("High"));
			Stepper->SetSelectedIndex(0);
			Stepper->GetNextButton()->OnClicked().Broadcast();
			TestEqual(TEXT("...and its arrow steps once"), Stepper->GetSelectedIndex(), 1);
			TestTrue(TEXT("...and fades at the end"), !Stepper->GetNextButton()->IsInteractionEnabled() && Stepper->GetPreviousButton()->IsInteractionEnabled());
		}
	}

	// A check box: its label starts at the distance a check box without a Blueprint has, and is the Blueprint's from then on.
	UWidgetBlueprint* CheckBlueprint = CreateWithFactory(UPrismCheckBox::StaticClass(), TEXT("WBP_PrismDefaultCheckBox"));
	UWidget* CheckLabel = CheckBlueprint ? CheckBlueprint->WidgetTree->FindWidget(TEXT("Label")) : nullptr;
	UHorizontalBoxSlot* CheckLabelSlot = CheckLabel ? Cast<UHorizontalBoxSlot>(CheckLabel->Slot) : nullptr;
	if (TestTrue(TEXT("A Blueprint from Prism Check Box has the label in a row"), CheckLabelSlot != nullptr))
	{
		TestEqual(TEXT("...at its distance from the box"), CheckLabelSlot->GetPadding().Left, 8.f);
		CheckLabelSlot->SetPadding(FMargin(20.f, 0.f, 0.f, 0.f));
		FKismetEditorUtilities::CompileBlueprint(CheckBlueprint);
		UPrismCheckBox* Check = CreateWidget<UPrismCheckBox>(World, CheckBlueprint->GeneratedClass.Get());
		const TSharedPtr<SWidget> CheckSlate = Check ? Check->TakeWidget().ToSharedPtr() : nullptr;
		const UHorizontalBoxSlot* MadeSlot = Check && Check->GetLabel() ? Cast<UHorizontalBoxSlot>(Check->GetLabel()->Slot) : nullptr;
		TestTrue(TEXT("...which the Blueprint can change"), MadeSlot && MadeSlot->GetPadding().Left == 20.f);
	}

	// Left alone: a Blueprint of a Blueprint (it inherits its parent's tree), another parent, a tree with content.
	UWidgetBlueprint* Child = CreateWithFactory(DialogBlueprint->GeneratedClass, TEXT("WBP_PrismDefaultChild"));
	TestTrue(TEXT("A Blueprint of the dialog Blueprint gets nothing added"), Child && !Child->WidgetTree->FindWidget(TEXT("Backdrop")));
	UWidgetBlueprint* Plain = CreateWithFactory(UUserWidget::StaticClass(), TEXT("WBP_PrismDefaultPlain"));
	TestTrue(TEXT("A plain User Widget gets nothing from Prism"), Plain && !Plain->WidgetTree->FindWidget(TEXT("Backdrop")));
	if (Plain)
	{
		// The empty root panel the factory adds when the project names a Default Root Widget is replaced.
		UCanvasPanel* Canvas = Plain->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CanvasPanel"));
		Plain->WidgetTree->RootWidget = Canvas;
		TestTrue(TEXT("An empty root panel is replaced by the layout"), PrismDefaultContent::Fill(*Plain, UPrismDialog::StaticClass())
			&& Plain->WidgetTree->RootWidget && Plain->WidgetTree->RootWidget->GetFName() == TEXT("Backdrop") && !Plain->WidgetTree->FindWidget(TEXT("CanvasPanel")));
	}
	TestFalse(TEXT("A filled tree is not filled again"), PrismDefaultContent::Fill(*DialogBlueprint, UPrismDialog::StaticClass()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRadioGroupSaveTest, "PrismUI.Editor.RadioGroupSave",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismRadioGroupSaveTest::RunTest(const FString& Parameters)
{
	using namespace PrismDefaultContentTestsPrivate;

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("An editor world"), World))
	{
		return false;
	}

	for (UClass* GroupClass : { UPrismRadioGroup::StaticClass(), UPrismTabBar::StaticClass() })
	{
		const FString Name = GroupClass->GetName();
		UWidgetBlueprint* Blueprint = CreateWithFactory(UUserWidget::StaticClass(), *FString::Printf(TEXT("WBP_%sSave"), *Name));
		if (!TestNotNull(*FString::Printf(TEXT("%s: a Blueprint"), *Name), Blueprint))
		{
			return false;
		}

		// Options put in as the designer does: into the Blueprint's own tree, which is a template and is saved.
		UWidgetTree* Tree = Blueprint->WidgetTree;
		UPrismRadioGroup* Template = Tree->ConstructWidget<UPrismRadioGroup>(GroupClass, TEXT("Group"));
		UCommonButtonBase* First = Tree->ConstructWidget<UPrismRadioButton>(UPrismRadioButton::StaticClass(), TEXT("First"));
		UCommonButtonBase* Second = Tree->ConstructWidget<UPrismButton>(UPrismButton::StaticClass(), TEXT("Second"));
		Tree->RootWidget = Template;
		Template->AddChild(First);
		Template->AddChild(Second);
		for (const UWidget* Widget : { static_cast<UWidget*>(Template), static_cast<UWidget*>(First), static_cast<UWidget*>(Second) })
		{
			Blueprint->OnVariableAdded(Widget->GetFName());
		}
		TestNull(*FString::Printf(TEXT("%s: a template makes no group to listen to its options"), *Name), Template->GetButtonGroup());

		// The save writes an error to the log for a reference it cannot keep, and an error fails this test.
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		TestTrue(*FString::Printf(TEXT("%s: it saves"), *Name), SavesCleanly(*Blueprint));

		UUserWidget* Screen = CreateWidget<UUserWidget>(World, Blueprint->GeneratedClass.Get());
		const TSharedPtr<SWidget> Slate = Screen ? Screen->TakeWidget().ToSharedPtr() : nullptr;
		UPrismRadioGroup* Group = Screen ? Cast<UPrismRadioGroup>(Screen->GetWidgetFromName(TEXT("Group"))) : nullptr;
		if (!TestNotNull(*FString::Printf(TEXT("%s: the group on a screen"), *Name), Group))
		{
			return false;
		}
		TestEqual(*FString::Printf(TEXT("%s: it has both options there"), *Name), Group->GetOptionCount(), 2);
		TestEqual(*FString::Printf(TEXT("%s: it starts with its default"), *Name), Group->GetSelectedIndex(), Group->IsA<UPrismTabBar>() ? 0 : INDEX_NONE);
		if (UCommonButtonBase* Option = Group->GetOptionAt(1))
		{
			Option->SetIsSelected(true, /*bGiveClickFeedback*/ false);
		}
		TestEqual(*FString::Printf(TEXT("%s: a plain button in it can be chosen"), *Name), Group->GetSelectedIndex(), 1);
	}
	return true;
}

#endif
