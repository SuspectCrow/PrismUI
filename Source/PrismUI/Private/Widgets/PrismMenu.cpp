#include "Widgets/PrismMenu.h"

#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/PrismFocusVisibility.h"
#include "Core/PrismSounds.h"
#include "Core/PrismTheme.h"
#include "Core/PrismUISettings.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "PrismUIModule.h"
#include "Styles/PrismDefaultStyles.h"
#include "Widgets/PrismMenuRow.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTooltipPresenter.h"

namespace PrismMenuPrivate
{
	/** Where a menu that was not opened at the pointer starts, as shares of its widget's size: over the widget, not hiding it. */
	const FVector2D PlaceOnWidget(0.6, 0.5);

	/** The pointer starts this far inside the panel, so the widget below it is no longer hovered and its tooltip goes. */
	constexpr double PointerInset = 2.0;

	/** Menus on the viewport: a player has one at a time. Game thread only. */
	TArray<TWeakObjectPtr<UPrismMenu>>& OpenMenus()
	{
		static TArray<TWeakObjectPtr<UPrismMenu>> Menus;
		return Menus;
	}

	int32 GetSlateUserIndex(const UUserWidget& Widget)
	{
		const ULocalPlayer* Player = Widget.GetOwningLocalPlayer();
		return Player ? Player->GetControllerId() : 0;
	}

	/** A widget's rectangle in viewport units. */
	FBox2D GetRectangle(UObject* WorldContext, const SWidget& Widget)
	{
		const FGeometry& Geometry = Widget.GetCachedGeometry();
		FVector2D PixelPosition;
		FVector2D TopLeft;
		FVector2D BottomRight;
		USlateBlueprintLibrary::LocalToViewport(WorldContext, Geometry, FVector2D::ZeroVector, PixelPosition, TopLeft);
		USlateBlueprintLibrary::LocalToViewport(WorldContext, Geometry, FVector2D(Geometry.GetLocalSize()), PixelPosition, BottomRight);
		return FBox2D(TopLeft, BottomRight);
	}
}

UPrismMenu::UPrismMenu(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

UPrismMenu* UPrismMenu::Show(UObject* WorldContextObject, const TArray<UPrismMenuItem*>& InItems, UWidget* ForWidget, bool bAtPointer,
	UPrismMenuStyle* InStyle, FName InStyleName, APlayerController* OwningPlayer)
{
	using namespace PrismMenuPrivate;
	if (!InItems.ContainsByPredicate([](const UPrismMenuItem* Item) { return Item && Item->IsRow(); }))
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Menu] Show Widget=%s Result=NoRows"), *GetNameSafe(ForWidget));
		return nullptr;
	}
	UObject* Context = ForWidget ? ForWidget : WorldContextObject;
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(Context, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Menu] Show Widget=%s Result=NoWorld"), *GetNameSafe(ForWidget));
		return nullptr;
	}
	if (!OwningPlayer)
	{
		OwningPlayer = ForWidget ? ForWidget->GetOwningPlayer() : nullptr;
	}
	APlayerController* Owner = OwningPlayer ? OwningPlayer : World->GetFirstPlayerController();
	UPrismMenu* Menu = Owner ? CreateWidget<UPrismMenu>(Owner, StaticClass()) : CreateWidget<UPrismMenu>(World, StaticClass());
	if (!Menu)
	{
		return nullptr;
	}

	// First, so the focus is back where this menu will return it to.
	const TArray<TWeakObjectPtr<UPrismMenu>> Before = OpenMenus();
	for (const TWeakObjectPtr<UPrismMenu>& Other : Before)
	{
		if (Other.IsValid() && Other->GetOwningLocalPlayer() == Menu->GetOwningLocalPlayer())
		{
			Other->Close();
		}
	}
	OpenMenus().RemoveAll([](const TWeakObjectPtr<UPrismMenu>& Other) { return !Other.IsValid(); });
	OpenMenus().Add(Menu);

	Menu->Setup(InItems, InStyle, InStyleName, ForWidget);
	const int32 SlateUser = GetSlateUserIndex(*Menu);
	Menu->PreviousFocus = FSlateApplication::Get().GetUserFocusedWidget(SlateUser);

	const TSharedPtr<SWidget> Source = ForWidget ? ForWidget->GetCachedWidget() : nullptr;
	const bool bOverWidget = Source && !bAtPointer;
	Menu->Highlight.RestPointer(FSlateApplication::Get().GetCursorPos());
	FVector2D Point;
	if (bOverWidget)
	{
		const FBox2D Around = GetRectangle(ForWidget, *Source);
		Point = Around.Min + Around.GetSize() * PlaceOnWidget;
	}
	else
	{
		Point = UWidgetLayoutLibrary::GetMousePositionOnViewport(Menu);
	}
	Menu->Place(FBox2D(Point, Point), /*bBeside*/ false, GetDefault<UPrismUISettings>()->MenuZOrder);
	// Before the highlight, so the first row adds nothing.
	PrismSounds::Play(*Menu, Menu->GetEffectiveLook().OpenSound);

	// Opened with the pointer, the pointer chooses the row. A gamepad's pointer only follows its focus.
	if (bOverWidget || PrismFocusVisibility::GetInputType(Menu->GetOwningLocalPlayer()) == ECommonInputType::Gamepad)
	{
		Menu->MoveHighlight(1);
	}
	if (const TSharedPtr<SWidget> MySlate = Menu->GetCachedWidget())
	{
		FSlateApplication::Get().SetUserFocus(SlateUser, MySlate, EFocusCause::SetDirectly);
	}
	return Menu;
}

void UPrismMenu::Setup(const TArray<UPrismMenuItem*>& InItems, UPrismMenuStyle* InStyle, FName InStyleName, const UWidget* InThemeParent)
{
	Items = ObjectPtrWrap(InItems);
	Items.RemoveAll([](const UPrismMenuItem* Item) { return Item == nullptr; });
	Style = InStyle;
	StyleName = InStyleName;
	ThemeParent = InThemeParent;
	bOpen = true;
	BuildRows();
}

bool UPrismMenu::Initialize()
{
	if (PrismNativeTree::CreateIfNative(*this))
	{
		BuildDefaultWidgetTree();
	}
	return Super::Initialize();
}

void UPrismMenu::BuildDefaultWidgetTree()
{
	Panel = WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("Panel"));
	Lines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Lines"));
	// The room between the rows belongs to the menu too: a click there must not close it.
	Panel->SetVisibility(ESlateVisibility::Visible);
	Panel->SetContent(Lines);
	WidgetTree->RootWidget = Panel;
}

TSharedRef<SWidget> UPrismMenu::RebuildWidget()
{
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	ThemeBinding.Bind(this);
	return Result;
}

void UPrismMenu::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	if (TooltipPresenter)
	{
		TooltipPresenter->Release();
	}
}

void UPrismMenu::NativeDestruct()
{
	// Taken away by something else, such as the end of its level.
	if (TakeDown() && !ParentMenu.IsValid())
	{
		OnClosed.Broadcast();
	}
	Super::NativeDestruct();
}

void UPrismMenu::HandleThemeChanged()
{
	BuildRows();
}

const FPrismMenuLook& UPrismMenu::GetEffectiveLook() const
{
	if (const UPrismMenu* Parent = ParentMenu.Get())
	{
		return Parent->GetEffectiveLook();
	}
	if (Style)
	{
		return Style->Look;
	}
	const UPrismMenuStyle* Named = NamedStyle.Get<UPrismMenuStyle>();
	return Named ? Named->Look : GetDefault<UPrismMenuStyle>()->Look;
}

void UPrismMenu::BuildRows()
{
	if (!Lines || !Panel)
	{
		return;
	}
	// A submenu has the look of the menu it belongs to.
	if (ParentMenu.IsValid())
	{
		NamedStyle.Reset();
	}
	else
	{
		NamedStyle.Resolve(*this, Style, StyleName, PrismDefaultStyles::Get(*UPrismMenuStyle::StaticClass()));
	}
	const FPrismMenuLook& Look = GetEffectiveLook();
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);

	Panel->SetAppearance(Look.Panel);
	Panel->SetContentPadding(Look.PanelPadding, Look.PanelPaddingTokens);
	FPrismSizeConstraints PanelSize = Panel->GetSizeConstraints();
	PanelSize.bOverrideMinWidth = Look.MinWidth > 0.f;
	PanelSize.MinWidth = Look.MinWidth;
	Panel->SetSizeConstraints(PanelSize);

	const bool bKeepIconRoom = Items.ContainsByPredicate([](const UPrismMenuItem* Item)
	{
		return Item->Kind == EPrismMenuItemKind::Check || (Item->IsRow() && !Item->Icon.IsNone());
	});
	Lines->ClearChildren();
	Rows.Reset(Items.Num());
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		UPrismMenuItem& Item = *Items[Index];
		UPrismMenuRow* Row = nullptr;
		if (Item.IsRow())
		{
			Row = WidgetTree->ConstructWidget<UPrismMenuRow>(UPrismMenuRow::StaticClass());
			Lines->AddChildToVerticalBox(Row);
			Row->Setup(*this, Item, Index, bKeepIconRoom);
			Row->SetHighlighted(Index == HighlightedIndex);
		}
		else if (Item.Kind == EPrismMenuItemKind::Heading)
		{
			UPrismText* Heading = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass());
			Heading->SetTypography(Look.HeadingTypography);
			Heading->SetTextColor(Look.HeadingColor);
			Heading->SetText(Item.Text);
			Lines->AddChildToVerticalBox(Heading)->SetPadding(Look.HeadingPaddingTokens.Resolve(Theme, Look.HeadingPadding));
		}
		else
		{
			UPrismShape* Line = WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass());
			Line->SetAppearance(FPrismShapeAppearance::MakeSolid(Look.SeparatorColor));
			FPrismSizeConstraints LineSize;
			LineSize.bOverrideHeight = true;
			LineSize.Height = Look.SeparatorThickness.Resolve(Theme);
			Line->SetSizeConstraints(LineSize);
			Lines->AddChildToVerticalBox(Line)->SetPadding(Look.SeparatorPaddingTokens.Resolve(Theme, Look.SeparatorPadding));
		}
		Rows.Add(Row);
	}
}

void UPrismMenu::RefreshItems()
{
	for (UPrismMenuRow* Row : Rows)
	{
		if (Row)
		{
			Row->Refresh(/*bAnimate*/ true);
		}
	}
	UpdateTooltip();
	if (Submenu)
	{
		Submenu->RefreshItems();
	}
}

void UPrismMenu::Place(const FBox2D& Anchor, bool bBeside, int32 ZOrder)
{
	ZOrderInViewport = ZOrder;
	SetAlignmentInViewport(FVector2D::ZeroVector);
	AddToViewport(ZOrder);

	const float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
	if (ViewportScale > 0.f)
	{
		const FVector2D ScreenSize = UWidgetLayoutLibrary::GetViewportSize(this) / ViewportScale;
		ForceLayoutPrepass();
		SetPositionInViewport(ComputePosition(Anchor, GetDesiredSize(), ScreenSize, bBeside, GetEffectiveLook().SubmenuOffset), /*bRemoveDPIScale*/ false);
	}

	GetEffectiveLook().Transition.Resolve(FPrismThemeRegistry::ResolveTheme(this), Fade);
	FadeElapsed = 0.f;
	const TSharedPtr<SWidget> MySlate = GetCachedWidget();
	if (!Fade.IsInstant() && MySlate)
	{
		SetRenderOpacity(0.f);
		MySlate->RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateWeakLambda(this, [this](double, float DeltaTime)
		{
			FadeElapsed += DeltaTime;
			const bool bDone = Fade.IsFinished(FadeElapsed);
			SetRenderOpacity(bDone ? 1.f : Fade.Evaluate(FadeElapsed));
			return bDone ? EActiveTimerReturnType::Stop : EActiveTimerReturnType::Continue;
		}));
	}
}

FVector2D UPrismMenu::ComputePosition(const FBox2D& Anchor, FVector2D Size, FVector2D ScreenSize, bool bBeside, float Offset)
{
	using namespace PrismMenuPrivate;
	const bool bRightToLeft = GSlateFlowDirection == EFlowDirection::RightToLeft;
	// The rules of a tooltip: the other side when this one has no room, and always inside the screen.
	EPrismTooltipPlacement Used;
	if (bBeside)
	{
		return UPrismTooltipPresenter::ComputeTooltipPosition(Anchor, Size, ScreenSize, bRightToLeft ? EPrismTooltipPlacement::Left : EPrismTooltipPlacement::Right, Offset,
			Used, EPrismTooltipAlignment::Start);
	}
	FBox2D Point = Anchor;
	if (bRightToLeft && Anchor.Min.X >= Size.X)
	{
		// To the left of the point, where the text runs to.
		Point = Point.ShiftBy(FVector2D(2.0 * PointerInset - Size.X, 0.0));
	}
	return UPrismTooltipPresenter::ComputeTooltipPosition(Point, Size, ScreenSize, EPrismTooltipPlacement::Cursor, -PointerInset, Used);
}

UPrismMenu* UPrismMenu::GetRootMenu()
{
	UPrismMenu* Menu = this;
	while (UPrismMenu* Parent = Menu->ParentMenu.Get())
	{
		Menu = Parent;
	}
	return Menu;
}

UPrismMenu* UPrismMenu::GetActiveMenu()
{
	UPrismMenu* Root = GetRootMenu();
	UPrismMenu* Active = Root->ActiveMenu.Get();
	return Active && Active->bOpen ? Active : Root;
}

//~ Highlight

void UPrismMenu::SetHighlight(int32 Index, EFocusCause Cause)
{
	UPrismMenu* Root = GetRootMenu();
	Root->Highlight.Cause = Cause;
	Root->ActiveMenu = this;
	if (Index == HighlightedIndex)
	{
		return;
	}
	if (UPrismMenuRow* Old = GetRow(HighlightedIndex))
	{
		Old->SetHighlighted(false);
	}
	HighlightedIndex = Index;
	if (UPrismMenuRow* Row = GetRow(Index))
	{
		Row->SetHighlighted(true);
		PrismSounds::PlayHover(*this, GetEffectiveLook().HighlightSound);
	}
	UpdateTooltip();
}

void UPrismMenu::MoveHighlight(int32 Direction)
{
	const int32 Count = Rows.Num();
	int32 Index = HighlightedIndex != INDEX_NONE ? HighlightedIndex : (Direction > 0 ? -1 : Count);
	for (int32 Step = 0; Step < Count; ++Step)
	{
		Index = (Index + Direction + Count) % Count;
		if (Rows[Index])
		{
			StopSubmenuTimer();
			if (Index != HighlightedIndex)
			{
				CloseSubmenu();
			}
			SetHighlight(Index, EFocusCause::Navigation);
			return;
		}
	}
}

void UPrismMenu::PointAt(int32 Index, FVector2D PointerPosition)
{
	// With a gamepad CommonUI keeps the pointer on the focused widget's centre, which is some row of the menu.
	if (!bOpen || PrismFocusVisibility::GetInputType(GetOwningLocalPlayer()) == ECommonInputType::Gamepad || !GetRootMenu()->Highlight.TakesPointer(PointerPosition))
	{
		return;
	}
	// On its way here the pointer may have crossed other rows of the menus this one came from.
	for (UPrismMenu* Child = this; UPrismMenu* Parent = Child->ParentMenu.Get(); Child = Parent)
	{
		Parent->StopSubmenuTimer();
		Parent->SetHighlight(Child->ParentIndex, EFocusCause::Mouse);
	}
	if (Submenu)
	{
		// Back from the submenu: it stays for a moment, without a second highlight.
		Submenu->CloseSubmenu();
		Submenu->SetHighlight(INDEX_NONE, EFocusCause::Mouse);
	}
	const bool bNewRow = Index != HighlightedIndex;
	SetHighlight(Index, EFocusCause::Mouse);
	if (bNewRow)
	{
		StartSubmenuTimer();
	}
}

void UPrismMenu::PressRow(int32 Index)
{
	PressedIndex = Index;
}

void UPrismMenu::ReleaseRow(int32 Index)
{
	const bool bPressedHere = PressedIndex == Index;
	PressedIndex = INDEX_NONE;
	if (!bOpen || !bPressedHere || !GetRow(Index))
	{
		return;
	}
	StopSubmenuTimer();
	SetHighlight(Index, EFocusCause::Mouse);
	if (Items[Index]->HasSubmenu())
	{
		SyncSubmenu();
	}
	else
	{
		AcceptHighlighted();
	}
}

void UPrismMenu::AcceptHighlighted()
{
	if (!GetRow(HighlightedIndex) || !Items[HighlightedIndex]->bEnabled)
	{
		return;
	}
	if (Items[HighlightedIndex]->HasSubmenu())
	{
		EnterSubmenu();
		return;
	}
	GetRootMenu()->Choose(*Items[HighlightedIndex]);
}

bool UPrismMenu::ChooseByKey(const FKey& PressedKey)
{
	const ULocalPlayer* Player = GetOwningLocalPlayer();
	const UEnhancedInputLocalPlayerSubsystem* EnhancedInput = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const UPrismMenuItem* Item = Items[Index];
		if (!Rows[Index] || Item->HasSubmenu() || !PressedKey.IsValid())
		{
			continue;
		}
		const bool bMine = Item->InputAction ? EnhancedInput && EnhancedInput->QueryKeysMappedToAction(Item->InputAction).Contains(PressedKey) : Item->Key == PressedKey;
		if (bMine)
		{
			CloseSubmenu();
			SetHighlight(Index, EFocusCause::Navigation);
			AcceptHighlighted();
			return true;
		}
	}
	return false;
}

//~ Submenus

void UPrismMenu::OpenSubmenu(int32 Index)
{
	CloseSubmenu();
	const UPrismMenuRow* Row = GetRow(Index);
	if (!bOpen || !Row || !Items[Index]->HasSubmenu() || !Items[Index]->bEnabled)
	{
		return;
	}
	APlayerController* Owner = GetOwningPlayer();
	Submenu = Owner ? CreateWidget<UPrismMenu>(Owner, StaticClass()) : CreateWidget<UPrismMenu>(GetWorld(), StaticClass());
	if (!Submenu)
	{
		return;
	}
	Submenu->ParentMenu = this;
	Submenu->ParentIndex = Index;
	Submenu->Setup(ObjectPtrDecay(Items[Index]->Children), nullptr, NAME_None, this);

	FBox2D Anchor(FVector2D::ZeroVector, FVector2D::ZeroVector);
	const TSharedPtr<SWidget> RowSlate = Row->GetCachedWidget();
	const TSharedPtr<SWidget> PanelSlate = Panel->GetCachedWidget();
	if (RowSlate && PanelSlate)
	{
		// Beside the panel, with the submenu's first row level with this one.
		Anchor = UPrismTooltipPresenter::ReachEdges(PrismMenuPrivate::GetRectangle(this, *RowSlate), PrismMenuPrivate::GetRectangle(this, *PanelSlate), EPrismTooltipPlacement::Right);
		const FPrismMenuLook& Look = GetEffectiveLook();
		Anchor.Min.Y -= Look.PanelPaddingTokens.Resolve(FPrismThemeRegistry::ResolveTheme(this), Look.PanelPadding).Top;
	}
	Submenu->Place(Anchor, /*bBeside*/ true, ZOrderInViewport + 1);
	PrismSounds::PlayHover(*this, GetEffectiveLook().OpenSound);
}

void UPrismMenu::CloseSubmenu()
{
	if (UPrismMenu* Child = Submenu)
	{
		Submenu = nullptr;
		UPrismMenu* Root = GetRootMenu();
		Child->TakeDown();
		if (!Root->ActiveMenu.IsValid() || !Root->ActiveMenu->bOpen)
		{
			Root->ActiveMenu = this;
		}
	}
}

void UPrismMenu::EnterSubmenu()
{
	if (!GetRow(HighlightedIndex) || !Items[HighlightedIndex]->HasSubmenu())
	{
		return;
	}
	StopSubmenuTimer();
	SyncSubmenu();
	if (Submenu && Submenu->HighlightedIndex == INDEX_NONE)
	{
		Submenu->MoveHighlight(1);
	}
}

bool UPrismMenu::LeaveSubmenu()
{
	if (Submenu)
	{
		CloseSubmenu();
		return true;
	}
	if (UPrismMenu* Parent = ParentMenu.Get())
	{
		Parent->CloseSubmenu();
		Parent->SetHighlight(Parent->HighlightedIndex, EFocusCause::Navigation);
		return true;
	}
	return false;
}

void UPrismMenu::SyncSubmenu()
{
	if (!Submenu || Submenu->ParentIndex != HighlightedIndex)
	{
		OpenSubmenu(HighlightedIndex);
	}
}

void UPrismMenu::StartSubmenuTimer()
{
	StopSubmenuTimer();
	const bool bToOpen = GetRow(HighlightedIndex) && Items[HighlightedIndex]->HasSubmenu();
	const TSharedPtr<SWidget> MySlate = GetCachedWidget();
	if ((bToOpen || Submenu) && MySlate)
	{
		SubmenuTimer = MySlate->RegisterActiveTimer(GetEffectiveLook().SubmenuDelay, FWidgetActiveTimerDelegate::CreateWeakLambda(this, [this](double, float)
		{
			SubmenuTimer.Reset();
			SyncSubmenu();
			return EActiveTimerReturnType::Stop;
		}));
	}
}

void UPrismMenu::StopSubmenuTimer()
{
	const TSharedPtr<FActiveTimerHandle> Running = SubmenuTimer.Pin();
	const TSharedPtr<SWidget> MySlate = GetCachedWidget();
	if (Running && MySlate)
	{
		MySlate->UnRegisterActiveTimer(Running.ToSharedRef());
	}
	SubmenuTimer.Reset();
}

//~ Input

bool UPrismMenu::HandleMenuKey(EPrismMenuKey MenuKey)
{
	UPrismMenu& Active = *GetActiveMenu();
	const bool bRightToLeft = GSlateFlowDirection == EFlowDirection::RightToLeft;
	switch (MenuKey)
	{
	case EPrismMenuKey::Up:
	case EPrismMenuKey::Previous:
		Active.MoveHighlight(-1);
		return true;
	case EPrismMenuKey::Down:
	case EPrismMenuKey::Next:
		Active.MoveHighlight(1);
		return true;
	case EPrismMenuKey::Left:
	case EPrismMenuKey::Right:
		if ((MenuKey == EPrismMenuKey::Right) != bRightToLeft)
		{
			Active.EnterSubmenu();
		}
		else
		{
			Active.LeaveSubmenu();
		}
		return true;
	case EPrismMenuKey::Accept:
		Active.AcceptHighlighted();
		return true;
	case EPrismMenuKey::Back:
		if (!Active.LeaveSubmenu())
		{
			// Closed by the keys, so the ring shows where the focus went back to.
			Highlight.Cause = EFocusCause::Navigation;
			Close();
		}
		return true;
	default:
		return false;
	}
}

FReply UPrismMenu::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const EPrismMenuKey MenuKey = FPrismMenuHighlight::ReadKey(InKeyEvent);
	// A key that is still held from opening the menu must not choose in it, nor close it.
	if (InKeyEvent.IsRepeat() && (MenuKey == EPrismMenuKey::Accept || MenuKey == EPrismMenuKey::Back))
	{
		return FReply::Handled();
	}
	if (HandleMenuKey(MenuKey) || (!InKeyEvent.IsRepeat() && GetActiveMenu()->ChooseByKey(InKeyEvent.GetKey())))
	{
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FNavigationReply UPrismMenu::NativeOnNavigation(const FGeometry& InGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply)
{
	// The stick comes here without a key.
	switch (InNavigationEvent.GetNavigationType())
	{
	case EUINavigation::Up: HandleMenuKey(EPrismMenuKey::Up); break;
	case EUINavigation::Down: HandleMenuKey(EPrismMenuKey::Down); break;
	case EUINavigation::Left: HandleMenuKey(EPrismMenuKey::Left); break;
	case EUINavigation::Right: HandleMenuKey(EPrismMenuKey::Right); break;
	default: break;
	}
	return FNavigationReply::Stop();
}

FReply UPrismMenu::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (FPrismMenuHighlight::IsGamepadAccept(*this))
	{
		GetActiveMenu()->AcceptHighlighted();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UPrismMenu::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Slate would give the focus to whatever is under the pointer and can take it, and the menu would close.
	FReply Reply = FReply::Handled();
	if (const TSharedPtr<SWidget> RootSlate = GetRootMenu()->GetCachedWidget())
	{
		Reply.SetUserFocus(RootSlate.ToSharedRef(), EFocusCause::Mouse);
	}
	return Reply;
}

FReply UPrismMenu::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return FReply::Handled();
}

void UPrismMenu::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	// Something else has the focus now, such as what was clicked outside the menu.
	if (!ParentMenu.IsValid())
	{
		// Slate is in the middle of giving it away and still names this menu: nothing to give back.
		PreviousFocus.Reset();
		Close();
	}
}

//~ Closing

void UPrismMenu::Choose(UPrismMenuItem& Item)
{
	const uint32 PlayedBefore = PrismSounds::GetPlayCount();
	UE_LOG(LogPrismUI, Verbose, TEXT("[Menu] Choose ItemId=%s"), *Item.Id.ToString());
	if (Item.Kind == EPrismMenuItemKind::Check)
	{
		Item.bChecked = !Item.bChecked;
		OnItemChosen.Broadcast(Item.Id, &Item);
		if (bOpen)
		{
			// The game may have changed others with it: one of a group, for example.
			RefreshItems();
		}
		if (PrismSounds::GetPlayCount() == PlayedBefore)
		{
			PrismSounds::Play(*this, GetEffectiveLook().ToggleSound);
		}
		return;
	}
	if (TakeDown())
	{
		OnItemChosen.Broadcast(Item.Id, &Item);
		OnClosed.Broadcast();
		// A choice that opens something is heard as that opening.
		if (PrismSounds::GetPlayCount() == PlayedBefore)
		{
			PrismSounds::Play(*this, GetEffectiveLook().ChooseSound);
		}
	}
}

void UPrismMenu::Close()
{
	if (UPrismMenu* Parent = ParentMenu.Get())
	{
		Parent->CloseSubmenu();
	}
	else if (TakeDown())
	{
		PrismSounds::Play(*this, GetEffectiveLook().CloseSound);
		OnClosed.Broadcast();
	}
}

bool UPrismMenu::TakeDown()
{
	if (!bOpen)
	{
		return false;
	}
	bOpen = false;
	StopSubmenuTimer();
	if (TooltipPresenter)
	{
		TooltipPresenter->Release();
	}
	CloseSubmenu();
	PrismMenuPrivate::OpenMenus().Remove(this);

	const TSharedPtr<SWidget> MySlate = GetCachedWidget();
	const TSharedPtr<SWidget> Target = PreviousFocus.Pin();
	if (MySlate && Target && FSlateApplication::IsInitialized() && Target->SupportsKeyboardFocus())
	{
		// Not when something else took the focus: that is where the player is now.
		const int32 SlateUser = PrismMenuPrivate::GetSlateUserIndex(*this);
		if (FSlateApplication::Get().GetUserFocusedWidget(SlateUser) == MySlate)
		{
			// Left with the keys, the ring shows at once where the focus is.
			FSlateApplication::Get().SetUserFocus(SlateUser, Target, Highlight.Cause == EFocusCause::Navigation ? EFocusCause::Navigation : EFocusCause::SetDirectly);
		}
	}
	RemoveFromParent();
	return true;
}

void UPrismMenu::UpdateTooltip()
{
	const UPrismMenuRow* Row = GetRow(HighlightedIndex);
	const UPrismMenuItem* Item = Row ? Row->GetItem() : nullptr;
	const TSharedPtr<SWidget> RowSlate = Row ? Row->GetCachedWidget() : nullptr;
	if (!bOpen || !Item || !RowSlate || Item->bEnabled || Item->DisabledReason.IsEmpty())
	{
		if (TooltipPresenter)
		{
			TooltipPresenter->SetHovered(false);
			TooltipPresenter->SetFocus(false, EFocusCause::Cleared);
		}
		return;
	}
	const FPrismMenuLook& Look = GetEffectiveLook();
	FPrismTooltipSettings Settings;
	Settings.Content.Body = Item->DisabledReason;
	Settings.Style = Look.TooltipStyle;
	Settings.StyleName = Look.TooltipStyleName;
	Settings.Placement = EPrismTooltipPlacement::Right;
	if (!TooltipPresenter)
	{
		TooltipPresenter = NewObject<UPrismTooltipPresenter>(this, NAME_None, RF_Transient);
	}
	TooltipPresenter->Attach(*this, RowSlate.ToSharedRef());
	TooltipPresenter->SetKeepClearOf(Panel->GetCachedWidget());
	TooltipPresenter->SetSettings(Settings);
	// Highlighted by the pointer it is a hover, else what focus is elsewhere.
	const EFocusCause Cause = GetRootMenu()->Highlight.Cause;
	if (Cause == EFocusCause::Mouse)
	{
		TooltipPresenter->SetHovered(true);
	}
	else
	{
		TooltipPresenter->SetFocus(true, Cause);
	}
}
