#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Extensions/UIComponentContainer.h"
#include "Extensions/UIComponentUserWidgetExtension.h"
#include "HAL/FileManager.h"
#include "Input/Events.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/DataValidation.h"
#include "Misc/FeedbackContext.h"
#include "Misc/Paths.h"
#include "UIComponentUtils.h"
#include "UIComponentWidgetBlueprintExtension.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/StrongObjectPtr.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTooltipComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTooltipComponentTest, "PrismUI.Editor.TooltipComponent",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismTooltipComponentTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("An editor world"), World))
	{
		return false;
	}

	// A Widget Blueprint with the component on a button and on a text, added the way the designer adds it.
	UPackage* Package = CreatePackage(TEXT("/Temp/PrismTooltipComponent/WBP_Tooltips"));
	UWidgetBlueprintFactory* Factory = NewObject<UWidgetBlueprintFactory>();
	Factory->ParentClass = UUserWidget::StaticClass();
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(Factory->FactoryCreateNew(UWidgetBlueprint::StaticClass(), Package, TEXT("WBP_Tooltips"), RF_Public | RF_Standalone | RF_Transactional, nullptr, GWarn));
	if (!TestNotNull(TEXT("The factory makes the Blueprint"), Blueprint))
	{
		return false;
	}
	UVerticalBox* Rows = Blueprint->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Rows"));
	Blueprint->WidgetTree->RootWidget = Rows;
	Rows->AddChildToVerticalBox(Blueprint->WidgetTree->ConstructWidget<UPrismButton>(UPrismButton::StaticClass(), TEXT("Btn_Play")));
	Rows->AddChildToVerticalBox(Blueprint->WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("Txt_Info")));

	FPrismTooltipSettings Settings;
	Settings.Content.Title = FText::FromString(TEXT("Play"));
	Settings.ShowDelay = 0.f;
	Settings.FadeInTime = 0.f;
	for (const TCHAR* Name : { TEXT("Btn_Play"), TEXT("Txt_Info") })
	{
		FText Error;
		TestNotNull(TEXT("The component can be added"), FUIComponentUtils::AddComponent(nullptr, Blueprint, UPrismTooltipComponent::StaticClass(), Name, Error));
		UUIComponentWidgetBlueprintExtension* Added = UWidgetBlueprintExtension::GetExtension<UUIComponentWidgetBlueprintExtension>(Blueprint);
		UPrismTooltipComponent* Template = Added ? Cast<UPrismTooltipComponent>(Added->GetComponent(UPrismTooltipComponent::StaticClass(), Name)) : nullptr;
		if (!TestNotNull(TEXT("...and is kept in the Blueprint"), Template))
		{
			return false;
		}
		Template->SetSettings(Settings);
	}
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	TestTrue(TEXT("The Blueprint compiles"), Blueprint->Status == BS_UpToDate);

	// A widget that lets the pointer through never shows its tooltip, and the validation says so.
	Blueprint->WidgetTree->FindWidget(TEXT("Txt_Info"))->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	const auto CountWarnings = [Blueprint]
	{
		FDataValidationContext Context;
		Blueprint->IsDataValid(Context);
		return Context.GetNumWarnings();
	};
	TestEqual(TEXT("A tooltip on a widget that does not notice the pointer is warned about"), CountWarnings(), 1);
	Blueprint->WidgetTree->FindWidget(TEXT("Txt_Info"))->SetVisibility(ESlateVisibility::Visible);
	TestEqual(TEXT("...until its Visibility is Visible"), CountWarnings(), 0);

	const FString File = FPaths::CreateTempFilename(*FPaths::ProjectSavedDir(), TEXT("PrismTooltipComponent"), TEXT(".uasset"));
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	Args.Error = GWarn;
	TestTrue(TEXT("...and saves"), UPackage::SavePackage(Package, Blueprint, *File, Args));
	IFileManager::Get().Delete(*File);

	TStrongObjectPtr<UUserWidget> Screen(CreateWidget<UUserWidget>(World, TSubclassOf<UUserWidget>(Blueprint->GeneratedClass)));
	TSharedPtr<SWidget> Slate = Screen->TakeWidget();
	const UUIComponentUserWidgetExtension* Extension = Screen->GetExtension<UUIComponentUserWidgetExtension>();
	UPrismTooltipComponent* Tooltip = Extension ? Cast<UPrismTooltipComponent>(Extension->GetComponent(UPrismTooltipComponent::StaticClass(), TEXT("Btn_Play"))) : nullptr;
	UWidget* Button = Screen->GetWidgetFromName(TEXT("Btn_Play"));
	if (!TestTrue(TEXT("A screen made from it has the component and the button"), Tooltip && Button))
	{
		return false;
	}
	TestNotNull(TEXT("The graph has a variable for it"), Blueprint->GeneratedClass->FindPropertyByName(UUIComponentContainer::GetPropertyNameForComponent(Tooltip, TEXT("Btn_Play"))));

	// The editor's world has no game viewport to put a tooltip on, which the engine warns about each time.
	AddExpectedMessage(TEXT("does not have a World"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 5);

	// The pointer comes and goes.
	const FPointerEvent Pointer;
	TSharedPtr<SWidget> Trigger = Button->GetCachedWrappedWidget();
	if (!TestTrue(TEXT("The button's Slate widget has nothing around it"), Trigger.IsValid() && Trigger == Button->GetCachedWidget()))
	{
		return false;
	}
	Trigger->OnMouseEnter(FGeometry(), Pointer);
	TestTrue(TEXT("The pointer brings the tooltip, with the text set in the designer"), Tooltip->IsTooltipVisible() && Tooltip->GetTooltipWidget()
		&& Tooltip->GetTooltipWidget()->GetTitleText()->GetText().ToString() == TEXT("Play"));
	TestTrue(TEXT("...in the button's theme"), Tooltip->GetTooltipWidget() && Tooltip->GetTooltipWidget()->GetThemeParent() == Button);
	FPrismTooltipContent Content;
	Content.Title = FText::FromString(TEXT("Continue"));
	Tooltip->SetTooltipContent(Content);
	TestEqual(TEXT("New text reaches a tooltip on screen"), Tooltip->GetTooltipWidget()->GetTitleText()->GetText().ToString(), FString(TEXT("Continue")));
	Tooltip->SetTooltipContent(FPrismTooltipContent());
	TestFalse(TEXT("...and no text takes it away"), Tooltip->IsTooltipVisible());
	Trigger->OnMouseLeave(Pointer);
	Trigger->OnMouseEnter(FGeometry(), Pointer);
	TestFalse(TEXT("Without a text there is no tooltip"), Tooltip->IsTooltipVisible());
	Trigger->OnMouseLeave(Pointer);
	Tooltip->SetTooltipContent(Content);
	Trigger->OnMouseEnter(FGeometry(), Pointer);
	TestTrue(TEXT("With one there is again"), Tooltip->IsTooltipVisible());
	Trigger->OnMouseLeave(Pointer);
	TestFalse(TEXT("The pointer leaves: it goes"), Tooltip->IsTooltipVisible());

	// Slate does not tell a widget that is taken away that the pointer left.
	Trigger->OnMouseEnter(FGeometry(), Pointer);
	Trigger.Reset();
	Button->RemoveFromParent();
	TestEqual(TEXT("A Vertical Box can remove a button with the component"), Screen->GetWidgetFromName(TEXT("Rows"))->GetCachedWidget()->GetChildren()->Num(), 1);
	TestFalse(TEXT("The button is taken away under the pointer: its tooltip goes too"), Tooltip->IsTooltipVisible());

	UPrismTooltipComponent* Other = Cast<UPrismTooltipComponent>(Extension->GetComponent(UPrismTooltipComponent::StaticClass(), TEXT("Txt_Info")));
	const UWidget* Info = Screen->GetWidgetFromName(TEXT("Txt_Info"));
	if (TestTrue(TEXT("The text has a component of its own"), Other && Other != Tooltip && Info && Info->GetCachedWrappedWidget().IsValid()))
	{
		Info->GetCachedWrappedWidget()->OnMouseEnter(FGeometry(), Pointer);
		TestTrue(TEXT("...which works too"), Other->IsTooltipVisible());
	}

	// Focus follows the rule of the focus ring.
	UPrismTooltipPresenter* Presenter = NewObject<UPrismTooltipPresenter>();
	Presenter->SetSettings(Settings);
	Presenter->Attach(*Screen, Slate.ToSharedRef());
	Presenter->SetFocus(true, EFocusCause::SetDirectly);
	TestFalse(TEXT("Focus given by code, as when a screen opens, shows a mouse user no tooltip"), Presenter->IsShown());
	Presenter->SetFocus(true, EFocusCause::Navigation);
	TestTrue(TEXT("Focus that came by navigation does"), Presenter->IsShown());
	Presenter->SetFocus(true, EFocusCause::Mouse);
	TestFalse(TEXT("A click ends it"), Presenter->IsShown());
	Presenter->Release();

	Slate.Reset();
	TestFalse(TEXT("The screen goes: so does the tooltip"), Other && Other->IsTooltipVisible());
	return true;
}

#endif
