#include "Widgets/PrismDialog.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Core/PrismSounds.h"
#include "Core/PrismTheme.h"
#include "Core/PrismUISettings.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Input/UIActionBinding.h"
#include "Input/UIActionBindingHandle.h"
#include "PrismUIModule.h"
#include "Styles/PrismDefaultStyles.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismRichText.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"

namespace PrismDialogPrivate
{
	/** The longest row of buttons in a panel with no width limit: the width of the screen the designer works on. */
	constexpr float UnlimitedRowWidth = 1920.f;

	/** Dialogs Show put on the viewport and that are still open: the next one goes above them. Game thread only. */
	TArray<TWeakObjectPtr<UPrismDialog>>& OpenViewportDialogs()
	{
		static TArray<TWeakObjectPtr<UPrismDialog>> Dialogs;
		return Dialogs;
	}

	int32 NextViewportZOrder()
	{
		TArray<TWeakObjectPtr<UPrismDialog>>& Dialogs = OpenViewportDialogs();
		Dialogs.RemoveAll([](const TWeakObjectPtr<UPrismDialog>& Dialog) { return !Dialog.IsValid(); });
		return GetDefault<UPrismUISettings>()->DialogZOrder + Dialogs.Num();
	}

	/** The player's next dialog on the viewport above this one, or null when this is the top one. */
	UPrismDialog* FindDialogAbove(const UPrismDialog& Dialog)
	{
		const TArray<TWeakObjectPtr<UPrismDialog>>& Dialogs = OpenViewportDialogs();
		for (int32 Index = Dialogs.IndexOfByKey(&Dialog) + 1; Index > 0 && Index < Dialogs.Num(); ++Index)
		{
			UPrismDialog* Other = Dialogs[Index].Get();
			if (Other && Other->GetOwningLocalPlayer() == Dialog.GetOwningLocalPlayer())
			{
				return Other;
			}
		}
		return nullptr;
	}

	/** The Slate user of the dialog's player, or the first one. */
	int32 GetSlateUserIndex(const UUserWidget& Widget)
	{
		const ULocalPlayer* Player = Widget.GetOwningLocalPlayer();
		return Player ? Player->GetControllerId() : 0;
	}
}

UPrismDialog::UPrismDialog(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsBackHandler = true;
	// A root for input routing even when it sits inside another screen (on a stack in a menu, for example): the
	// screens around it get no actions while it is open.
	bIsModal = true;
}

UPrismDialog* UPrismDialog::Show(UObject* WorldContextObject, const FText& InTitle, const FText& InBody, const TArray<FPrismDialogButton>& InButtons,
	TSubclassOf<UPrismDialog> DialogClass, UCommonActivatableWidgetContainerBase* Stack, APlayerController* OwningPlayer, float InTimeoutSeconds, FName InTimeoutButtonId)
{
	if (InButtons.IsEmpty())
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Dialog] Show Title=\"%s\" Result=NoButtons: only code can close it"), *InTitle.ToString());
	}
	const TSubclassOf<UPrismDialog> Class = DialogClass ? DialogClass : TSubclassOf<UPrismDialog>(StaticClass());

	if (Stack)
	{
		return Stack->AddWidget<UPrismDialog>(Class, [&](UPrismDialog& Dialog)
		{
			// Here too: a dialog closed and shown again in one frame keeps its Slate widget and is not constructed anew.
			Dialog.ForgetLastQuestion();
			Dialog.OwningStack = Stack;
			Dialog.SetContent(InTitle, InBody, InButtons);
			Dialog.SetTimeout(InTimeoutSeconds, InTimeoutButtonId);
		});
	}

	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Dialog] Show Title=\"%s\" Result=NoWorld"), *InTitle.ToString());
		return nullptr;
	}
	APlayerController* Owner = OwningPlayer ? OwningPlayer : World->GetFirstPlayerController();
	UPrismDialog* Dialog = Owner ? CreateWidget<UPrismDialog>(Owner, Class) : CreateWidget<UPrismDialog>(World, Class);
	if (!Dialog)
	{
		return nullptr;
	}
	Dialog->SetContent(InTitle, InBody, InButtons);
	Dialog->SetTimeout(InTimeoutSeconds, InTimeoutButtonId);
	Dialog->bRemoveWhenClosed = true;

	const int32 ZOrder = PrismDialogPrivate::NextViewportZOrder();
	PrismDialogPrivate::OpenViewportDialogs().Add(Dialog);
	// Always the viewport, even with an owning player: the player's screen is drawn under every widget on the
	// viewport, so a screen added there would cover the dialog, and CommonUI, which gives input to the activated
	// screen drawn on top, would leave input and focus on that screen. The owner still decides whose input it takes.
	Dialog->AddToViewport(ZOrder);
	Dialog->ActivateWidget();
	return Dialog;
}

bool UPrismDialog::Initialize()
{
	if (PrismNativeTree::CreateIfNative(*this))
	{
		BuildDefaultWidgetTree();
	}
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		// Navigation stops at the dialog's edge, so focus never moves to a widget behind it: Slate only looks for the
		// next widget among the dialog's own when the boundary rule is not Escape. Set here, not in the constructor,
		// because it creates the navigation object.
		for (const EUINavigation Direction : { EUINavigation::Up, EUINavigation::Down, EUINavigation::Left, EUINavigation::Right, EUINavigation::Next, EUINavigation::Previous })
		{
			SetNavigationRuleBase(Direction, EUINavigationRule::Stop);
		}
	}
	return Super::Initialize();
}

void UPrismDialog::BuildDefaultWidgetTree()
{
	// The backdrop fills the screen: it darkens what is behind and takes the clicks meant for it. The look (ApplyLook)
	// gives these parts their appearance and spacing.
	Backdrop = WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("Backdrop"));
	Backdrop->SetContentAlignment(HAlign_Center, VAlign_Center);
	Backdrop->SetVisibility(ESlateVisibility::Visible);
	WidgetTree->RootWidget = Backdrop;

	UPrismShape* PanelShape = WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("Panel"));
	Backdrop->SetContent(PanelShape);
	Panel = PanelShape;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	PanelShape->SetContent(Column);

	TitleText = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("TitleText"));
	Column->AddChildToVerticalBox(TitleText);

	BodyText = WidgetTree->ConstructWidget<UPrismRichText>(UPrismRichText::StaticClass(), TEXT("BodyText"));
	BodyText->SetAutoWrapText(true);
	Column->AddChildToVerticalBox(BodyText);

	// Buttons that do not fit beside each other go on the next line: long labels, or the player's larger text.
	UWrapBox* Row = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass(), TEXT("ButtonPanel"));
	Column->AddChildToVerticalBox(Row);
	ButtonPanel = Row;
}

void UPrismDialog::NativeConstruct()
{
	// A stack keeps the dialogs it closed and shows the same object again for the next question.
	ForgetLastQuestion();
	Super::NativeConstruct();

	// CommonUI keeps the handle of its Back action private: it is the last action made for the dialog here.
	BackAction = FUIActionBindingHandle();
	for (const FUIActionBindingHandle& Handle : GetActionBindings())
	{
		const TSharedPtr<FUIActionBinding> Binding = FUIActionBinding::FindBinding(Handle);
		if (Binding && Binding->OnExecuteAction.IsBoundToObject(this))
		{
			BackAction = Handle;
		}
	}
}

void UPrismDialog::ForgetLastQuestion()
{
	StopCountdown();
	bResultChosen = false;
	bOpened = false;
	bPreviousFocusTaken = false;
	PreviousFocus.Reset();
}

TSharedRef<SWidget> UPrismDialog::RebuildWidget()
{
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	ThemeBinding.Bind(this);
	ApplyLook();
	ApplyContent();
	return Result;
}

void UPrismDialog::OnWidgetRebuilt()
{
	Super::OnWidgetRebuilt();
	if (bMotionPending)
	{
		StartMotion(bMotionOpening);
	}
}

void UPrismDialog::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyLook();
}

void UPrismDialog::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MotionTimer.Reset();
	StopCountdown();
}

void UPrismDialog::HandleThemeChanged()
{
	ApplyLook();
}

void UPrismDialog::SetStyle(UPrismDialogStyle* InStyle)
{
	Style = InStyle;
	ApplyLook();
}

void UPrismDialog::SetStyleName(FName InName)
{
	if (StyleName != InName)
	{
		StyleName = InName;
		ApplyLook();
	}
}

void UPrismDialog::SetLook(const FPrismDialogLook& InLook)
{
	Look = InLook;
	ApplyLook();
}

const FPrismDialogLook& UPrismDialog::GetEffectiveLook() const
{
	if (Style)
	{
		return Style->Look;
	}
	const UPrismDialogStyle* Named = NamedStyle.Get<UPrismDialogStyle>();
	return Named ? Named->Look : Look;
}

void UPrismDialog::ApplyLook()
{
	NamedStyle.Resolve(*this, Style, StyleName, PrismDefaultStyles::Get(*UPrismDialogStyle::StaticClass()), FPrismNamedStyle::IsUntouched(Look, GetDefault<UPrismDialog>()->Look));
	const FPrismDialogLook& Effective = GetEffectiveLook();
	// The parts known by name, whether the class built them or a Blueprint did, as a Prism Button drives its own.
	if (Backdrop)
	{
		Backdrop->SetAppearance(Effective.Backdrop);
	}
	// The room between the panel's paddings; 0 = no limit.
	const FMargin PanelPadding = Effective.PanelPaddingTokens.Resolve(FPrismThemeRegistry::ResolveTheme(this), Effective.PanelPadding);
	const float ContentWidth = Effective.PanelMaxWidth > 0.f ? FMath::Max(Effective.PanelMaxWidth - PanelPadding.GetTotalSpaceAlong<Orient_Horizontal>(), 1.f) : 0.f;
	if (UPrismShape* PanelShape = Cast<UPrismShape>(Panel))
	{
		PanelShape->SetAppearance(Effective.Panel);
		PanelShape->SetContentPadding(Effective.PanelPadding, Effective.PanelPaddingTokens);
		FPrismSizeConstraints Size = PanelShape->GetSizeConstraints();
		Size.bOverrideMaxWidth = Effective.PanelMaxWidth > 0.f;
		Size.MaxWidth = Effective.PanelMaxWidth;
		PanelShape->SetSizeConstraints(Size);
	}
	if (TitleText)
	{
		TitleText->SetTypography(Effective.TitleTypography);
		if (UVerticalBoxSlot* TitleSlot = Cast<UVerticalBoxSlot>(TitleText->Slot))
		{
			TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, Effective.TitleSpacing));
			TitleText->SetWrapTextAt(ContentWidth);
		}
	}
	if (BodyText)
	{
		BodyText->SetTypography(Effective.BodyTypography);
	}
	if (UVerticalBoxSlot* RowSlot = ButtonPanel ? Cast<UVerticalBoxSlot>(ButtonPanel->Slot) : nullptr)
	{
		RowSlot->SetPadding(FMargin(0.f, Effective.ButtonsSpacing, 0.f, 0.f));
		RowSlot->SetHorizontalAlignment(Effective.ButtonAlignment);
	}
	if (UWrapBox* Row = Cast<UWrapBox>(ButtonPanel))
	{
		Row->SetInnerSlotPadding(FVector2D(Effective.ButtonSpacing));
		Row->SetExplicitWrapSize(true);
		Row->SetWrapSize(ContentWidth > 0.f ? ContentWidth : PrismDialogPrivate::UnlimitedRowWidth);
		// In a right-to-left language the engine's box already starts at the right: aligning it too moves the buttons out of it.
		Row->SetHorizontalAlignment(GSlateFlowDirection == EFlowDirection::RightToLeft ? HAlign_Left : Effective.ButtonAlignment.GetValue());
	}

	// The buttons are always the dialog's own, in any layout: space them along their panel's direction.
	for (int32 Index = 0; Index < ButtonWidgets.Num(); ++Index)
	{
		UPanelSlot* ButtonSlot = ButtonWidgets[Index] ? ButtonWidgets[Index]->Slot : nullptr;
		const float Gap = Index > 0 ? Effective.ButtonSpacing : 0.f;
		if (UHorizontalBoxSlot* Horizontal = Cast<UHorizontalBoxSlot>(ButtonSlot))
		{
			Horizontal->SetPadding(FMargin(Gap, 0.f, 0.f, 0.f));
		}
		else if (UVerticalBoxSlot* Vertical = Cast<UVerticalBoxSlot>(ButtonSlot))
		{
			Vertical->SetPadding(FMargin(0.f, Gap, 0.f, 0.f));
		}
	}
	ApplyMotionProgress();
}

void UPrismDialog::SetContent(const FText& InTitle, const FText& InBody, const TArray<FPrismDialogButton>& InButtons)
{
	Title = InTitle;
	Body = InBody;
	Buttons = InButtons;
	RefreshBackAction();
	ApplyContent();
}

void UPrismDialog::ApplyContent()
{
	if (TitleText)
	{
		TitleText->SetText(Title);
		TitleText->SetVisibility(Title.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
	if (BodyText)
	{
		if (BodyMinWidth.IsSet())
		{
			BodyText->SetMinDesiredWidth(BodyMinWidth.GetValue());
			BodyMinWidth.Reset();
		}
		BodyText->SetText(WithSeconds(Body));
		BodyText->SetVisibility(Body.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
	if (!ButtonPanel || !WidgetTree)
	{
		return;
	}

	for (UPrismButton* Old : ButtonWidgets)
	{
		if (Old)
		{
			Old->OnClicked().RemoveAll(this);
			Old->RemoveFromParent();
		}
	}
	ButtonWidgets.Reset();

	for (const FPrismDialogButton& Entry : Buttons)
	{
		UPrismButton* Button = WidgetTree->ConstructWidget<UPrismButton>(UPrismButton::StaticClass());
		Button->SetLabelText(WithSeconds(Entry.Label));
		Button->SetVariant(Entry.Variant);
		Button->SetVariantName(Entry.VariantName);
		Button->OnClicked().AddWeakLambda(this, [this, Id = Entry.Id]() { Choose(Id); });
		ButtonPanel->AddChild(Button);
		ButtonWidgets.Add(Button);
	}
	ApplyLook();
}

void UPrismDialog::Choose(FName ButtonId)
{
	if (bResultChosen || !Buttons.ContainsByPredicate([ButtonId](const FPrismDialogButton& Entry) { return Entry.Id == ButtonId; }))
	{
		return;
	}
	bResultChosen = true;
	const bool bWasShown = IsActivated();
	const uint32 PlayedBefore = PrismSounds::GetPlayCount();
	UE_LOG(LogPrismUI, Verbose, TEXT("[Dialog] Choose Title=\"%s\" ButtonId=%s"), *Title.ToString(), *ButtonId.ToString());
	StopCountdown();
	OnResult.Broadcast(ButtonId);
	if (IsActivated())
	{
		DeactivateWidget();
	}
	else if (UCommonActivatableWidgetContainerBase* Stack = OwningStack.Get())
	{
		// Another screen covers it on its stack: its time ran out under that one, or its answer opened that one. The
		// stack would show it again later, already answered.
		Stack->RemoveWidget(*this);
	}
	// An answer that opens the next dialog is heard as that one opening.
	if (bWasShown && PrismSounds::GetPlayCount() == PlayedBefore)
	{
		PrismSounds::Play(*this, GetEffectiveLook().CloseSound);
	}
}

void UPrismDialog::RefreshBackAction()
{
	// Back shows in an action bar only when it does something: it chooses the Cancel button, under that button's label.
	const FPrismDialogButton* Cancel = Buttons.FindByPredicate([](const FPrismDialogButton& Entry) { return Entry.bCancel; });
	bIsBackActionDisplayedInActionBar = Cancel != nullptr;
	OverrideBackActionDisplayName = Cancel ? WithSeconds(Cancel->Label) : FText::GetEmpty();

	// CommonUI reads both when the dialog is constructed. A stack constructs it before its content is set, and a
	// countdown changes the label later.
	BackAction.SetDisplayInActionBar(bIsBackActionDisplayedInActionBar);
	if (!OverrideBackActionDisplayName.IsEmpty())
	{
		BackAction.SetDisplayName(OverrideBackActionDisplayName);
	}
}

UPrismButton* UPrismDialog::GetButton(FName ButtonId) const
{
	const int32 Index = Buttons.IndexOfByPredicate([ButtonId](const FPrismDialogButton& Entry) { return Entry.Id == ButtonId; });
	return ButtonWidgets.IsValidIndex(Index) ? ButtonWidgets[Index].Get() : nullptr;
}

FName UPrismDialog::GetCancelButtonId() const
{
	const FPrismDialogButton* Cancel = Buttons.FindByPredicate([](const FPrismDialogButton& Entry) { return Entry.bCancel; });
	return Cancel ? Cancel->Id : NAME_None;
}

FName UPrismDialog::GetFocusedButtonId() const
{
	const FPrismDialogButton* Focused = Buttons.FindByPredicate([](const FPrismDialogButton& Entry) { return Entry.bFocused; });
	if (!Focused)
	{
		Focused = Buttons.FindByPredicate([](const FPrismDialogButton& Entry) { return Entry.Variant == EPrismButtonVariant::Primary; });
	}
	if (!Focused && Buttons.Num() > 0)
	{
		Focused = &Buttons[0];
	}
	return Focused ? Focused->Id : NAME_None;
}

UWidget* UPrismDialog::NativeGetDesiredFocusTarget() const
{
	if (UPrismButton* Button = GetButton(GetFocusedButtonId()))
	{
		return Button;
	}
	return Super::NativeGetDesiredFocusTarget();
}

TOptional<FUIInputConfig> UPrismDialog::GetDesiredInputConfig() const
{
	// Input goes to the UI alone and the pointer is free while the dialog is open; CommonUI brings back the config
	// of the screen below when it closes.
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

bool UPrismDialog::NativeOnHandleBackAction()
{
	const FName CancelId = GetCancelButtonId();
	if (!CancelId.IsNone())
	{
		Choose(CancelId);
	}
	return true;
}

FReply UPrismDialog::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (IsActivated() && FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Back)
	{
		NativeOnHandleBackAction();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UPrismDialog::NativeOnActivated()
{
	// Taken before CommonUI moves focus into the dialog, and only the first time: a dialog on a stack is activated
	// again when one above it closes, and by then it holds focus itself.
	if (!bPreviousFocusTaken && FSlateApplication::IsInitialized())
	{
		bPreviousFocusTaken = true;
		PreviousFocus = FSlateApplication::Get().GetUserFocusedWidget(PrismDialogPrivate::GetSlateUserIndex(*this));
	}
	if (!bOpened)
	{
		bOpened = true;
		PrismSounds::Play(*this, GetEffectiveLook().OpenSound);
		MotionProgress = 0.f;
		StartMotion(/*bOpen*/ true);
		if (TimeoutSeconds > 0.f)
		{
			StartCountdown();
		}
	}
	Super::NativeOnActivated();
}

void UPrismDialog::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();
	if (bRemoveWhenClosed && !bClosing)
	{
		if (!bResultChosen)
		{
			// Closed by code. An answer makes its sound itself.
			PrismSounds::Play(*this, GetEffectiveLook().CloseSound);
		}
		// The screen behind gets focus and clicks at once; the dialog only fades out over it, then leaves.
		bClosing = true;
		StopCountdown();
		UPrismDialog* Above = PrismDialogPrivate::FindDialogAbove(*this);
		PrismDialogPrivate::OpenViewportDialogs().Remove(this);
		SetVisibility(ESlateVisibility::HitTestInvisible);
		RestorePreviousFocus(Above);
		StartMotion(/*bOpen*/ false);
	}
}

void UPrismDialog::StartMotion(bool bOpen)
{
	bMotionOpening = bOpen;
	MotionStartProgress = MotionProgress;
	MotionElapsed = 0.f;
	GetEffectiveLook().Transition.Resolve(FPrismThemeRegistry::ResolveTheme(this), ResolvedTransition);

	const TSharedPtr<SWidget> Slate = GetCachedWidget();
	if (const TSharedPtr<FActiveTimerHandle> Running = MotionTimer.Pin(); Running.IsValid() && Slate.IsValid())
	{
		Slate->UnRegisterActiveTimer(Running.ToSharedRef());
	}
	MotionTimer.Reset();
	bMotionPending = false;

	if (ResolvedTransition.IsInstant())
	{
		AdvanceMotion(0.f);
		return;
	}
	if (!Slate.IsValid())
	{
		// Shown before Slate exists (a stack activates as it builds): start when it is built.
		bMotionPending = true;
		ApplyMotionProgress();
		return;
	}
	ApplyMotionProgress();
	MotionTimer = Slate->RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateUObject(this, &UPrismDialog::HandleMotionTimer));
}

EActiveTimerReturnType UPrismDialog::HandleMotionTimer(double CurrentTime, float DeltaTime)
{
	return AdvanceMotion(DeltaTime) ? EActiveTimerReturnType::Stop : EActiveTimerReturnType::Continue;
}

bool UPrismDialog::AdvanceMotion(float DeltaSeconds)
{
	MotionElapsed += DeltaSeconds;
	const float Target = bMotionOpening ? 1.f : 0.f;
	const bool bDone = ResolvedTransition.IsFinished(MotionElapsed);
	MotionProgress = bDone ? Target : FMath::Lerp(MotionStartProgress, Target, ResolvedTransition.Evaluate(MotionElapsed));
	ApplyMotionProgress();
	if (bDone && !bMotionOpening && bClosing)
	{
		FinishClosing();
	}
	return bDone;
}

void UPrismDialog::ApplyMotionProgress()
{
	SetRenderOpacity(MotionProgress);
	if (Panel)
	{
		Panel->SetRenderScale(FVector2D(FMath::Lerp(GetEffectiveLook().OpenScale, 1.f, MotionProgress)));
	}
}

void UPrismDialog::FinishClosing()
{
	bClosing = false;
	MotionTimer.Reset();
	RemoveFromParent();
}

void UPrismDialog::RestorePreviousFocus(UPrismDialog* Above)
{
	if (Above)
	{
		// The one above may have opened from a button in this dialog, which is going: it hands focus back past it.
		const TSharedPtr<SWidget> Slate = GetCachedWidget();
		for (TSharedPtr<SWidget> Widget = Above->PreviousFocus.Pin(); Widget && Slate; Widget = Widget->GetParentWidget())
		{
			if (Widget == Slate)
			{
				Above->PreviousFocus = PreviousFocus;
				break;
			}
		}
		return;
	}
	const TSharedPtr<SWidget> Target = PreviousFocus.Pin();
	if (Target.IsValid() && FSlateApplication::IsInitialized() && Target->SupportsKeyboardFocus())
	{
		FSlateApplication::Get().SetUserFocus(PrismDialogPrivate::GetSlateUserIndex(*this), Target, EFocusCause::SetDirectly);
	}
}
