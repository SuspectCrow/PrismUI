#include "Widgets/PrismCarousel.h"

#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "CommonActivatableWidget.h"
#include "Components/PanelSlot.h"
#include "Core/PrismFocusVisibility.h"
#include "PrismUIModule.h"
#include "Styles/PrismDefaultStyles.h"
#include "Core/PrismSounds.h"
#include "Input/CommonUIActionRouterBase.h"
#include "Slate/SPrismCarousel.h"
#include "Widgets/SNullWidget.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismCarouselPrivate
{
	/** Hands a page its item the way a list does. The engine's own way in is open to its list rows only. */
	struct FListEntryAccess : public IUserObjectListEntry
	{
		static void SetItem(IUserObjectListEntry& Entry, UObject* Item)
		{
			(Entry.*(&FListEntryAccess::NativeOnListItemObjectSet))(Item);
		}
	};

	TSharedRef<SWidget> TakeContent(const UPanelSlot* Slot)
	{
		return Slot && Slot->Content ? Slot->Content->TakeWidget() : SNullWidget::NullWidget;
	}
}

UPrismCarousel::UPrismCarousel(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsVariable = true;
	bCanHaveMultipleChildren = true;
}

//~ UWidget

TSharedRef<SWidget> UPrismCarousel::RebuildWidget()
{
	ForgetScreen();
	MyCarousel = SNew(SPrismCarousel)
		.OnTurn(BIND_UOBJECT_DELEGATE(FPrismOnCarouselTurn, HandleTurn))
		.CanAdvance(BIND_UOBJECT_DELEGATE(FPrismCanCarouselAdvance, CanAdvance))
		.OnStatesChanged(FSimpleDelegate::CreateUObject(this, &UPrismCarousel::RefreshLook, /*bAnimate*/ true));
	PageSlots.Reset();
	for (UPanelSlot* PanelSlot : Slots)
	{
		const int32 Index = PageSlots.Add(PanelSlot);
		MyCarousel->InsertPage(PrismCarouselPrivate::TakeContent(PanelSlot), Index, FMath::Min(GetShownPage(), Index));
	}
	// The pages it starts with are no news.
	NotifiedIndex = GetActivePage();
	NotifiedPage = GetActivePageWidget();
	ThemeBinding.Bind(this);
	return MyCarousel.ToSharedRef();
}

void UPrismCarousel::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (!MyCarousel.IsValid())
	{
		return;
	}
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	RefreshStyle();
	if (!Slots.IsEmpty() && MyCarousel->GetPages()->GetActivePage() != GetShownPage())
	{
		MyCarousel->SetActivePage(GetShownPage(), 0, /*bAnimate*/ false);
	}
}

void UPrismCarousel::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ForgetScreen();
	ThemeBinding.Unbind();
	PageSlots.Reset();
	MyCarousel.Reset();
}

#if WITH_EDITOR
const FText UPrismCarousel::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}

void UPrismCarousel::OnDescendantSelectedByDesigner(UWidget* DescendantWidget)
{
	DesignerPage = GetChildIndex(UWidget::FindChildContainingDescendant(this, DescendantWidget));
	SynchronizeProperties();
}

void UPrismCarousel::OnDescendantDeselectedByDesigner(UWidget* DescendantWidget)
{
	DesignerPage = INDEX_NONE;
	SynchronizeProperties();
}
#endif

//~ UPanelWidget

void UPrismCarousel::OnSlotAdded(UPanelSlot* InSlot)
{
	const int32 Index = Slots.Find(InSlot);
	// The page in front stays in front when another one comes before it.
	const int32 InFront = FMath::Min(ActivePage, Slots.Num() - 2);
	if (Index != INDEX_NONE && Index <= InFront)
	{
		ActivePage = InFront + 1;
	}
	if (MyCarousel.IsValid())
	{
		PageSlots.Insert(InSlot, Index);
		MyCarousel->InsertPage(PrismCarouselPrivate::TakeContent(InSlot), Index, GetShownPage());
		RefreshLook(/*bAnimate*/ false);
	}
	NotifyPage();
}

void UPrismCarousel::OnSlotRemoved(UPanelSlot* InSlot)
{
	const int32 Index = PageSlots.Find(InSlot);
	if (Index < ActivePage && Index != INDEX_NONE)
	{
		--ActivePage;
	}
	ActivePage = FMath::Clamp(ActivePage, 0, FMath::Max(Slots.Num() - 1, 0));
	if (MyCarousel.IsValid() && Index != INDEX_NONE)
	{
		PageSlots.RemoveAt(Index);
		MyCarousel->RemovePage(Index, FMath::Max(GetShownPage(), 0));
		RefreshLook(/*bAnimate*/ false);
	}
	NotifyPage();
}

//~ Pages

int32 UPrismCarousel::GetActivePage() const
{
	// The number may be there before its page is: a start page for what Set Items brings.
	return Slots.IsEmpty() ? INDEX_NONE : FMath::Clamp(ActivePage, 0, Slots.Num() - 1);
}

int32 UPrismCarousel::GetShownPage() const
{
	return Slots.IsValidIndex(DesignerPage) ? DesignerPage : GetActivePage();
}

UWidget* UPrismCarousel::GetActivePageWidget() const
{
	return GetChildAt(GetActivePage());
}

void UPrismCarousel::SetActivePage(int32 InPage)
{
	if (Slots.IsEmpty())
	{
		ActivePage = FMath::Max(InPage, 0);
	}
	else if (const int32 Page = FMath::Clamp(InPage, 0, Slots.Num() - 1); Page != GetActivePage())
	{
		ShowPage(Page, 0);
	}
}

void UPrismCarousel::ShowPage(int32 Page, int32 Direction)
{
	ActivePage = Page;
	if (MyCarousel.IsValid())
	{
		MyCarousel->SetActivePage(Page, Direction, /*bAnimate*/ !IsDesignTime() && MyCarousel->GetPages()->HasBeenPainted());
	}
	NotifyPage();
}

void UPrismCarousel::NotifyPage()
{
	const int32 Index = GetActivePage();
	UWidget* Page = GetActivePageWidget();
	if (bChangingPages || (NotifiedIndex == Index && NotifiedPage == Page))
	{
		return;
	}
	const bool bNewIndex = NotifiedIndex != Index;
	NotifiedIndex = Index;
	NotifiedPage = Page;
	if (bNewIndex)
	{
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::ActivePage);
	}
	OnPageChanged.Broadcast(Index, Page);
}

void UPrismCarousel::NextPage()
{
	TurnForPlayer(1);
}

void UPrismCarousel::PreviousPage()
{
	TurnForPlayer(-1);
}

void UPrismCarousel::TurnForPlayer(int32 Step)
{
	const int32 Num = Slots.Num();
	int32 Page = GetActivePage() + Step;
	if (bWrap && Num > 1)
	{
		Page = (Page + Num) % Num;
	}
	if (Num > 1 && Slots.IsValidIndex(Page))
	{
		HandleTurn(Page, Step, /*bByPlayer*/ true);
	}
}

void UPrismCarousel::HandleTurn(int32 Page, int32 Direction, bool bByPlayer)
{
	if (!bByPlayer)
	{
		ShowPage(Page, Direction);
		return;
	}
	if (MyCarousel.IsValid())
	{
		FindScreen();
		MyCarousel->SetAdvanceStopped(true);
	}
	const uint32 PlayedBefore = PrismSounds::GetPlayCount();
	ShowPage(Page, Direction);
	if (PrismSounds::GetPlayCount() == PlayedBefore)
	{
		PrismSounds::Play(*this, GetEffectiveLook().PageSound);
	}
}

void UPrismCarousel::SetItems(const TArray<UObject*>& InItems)
{
	Items = ObjectPtrWrap(InItems);
	{
		TGuardValue<bool> Guard(bChangingPages, true);
		const int32 PageBefore = ActivePage;
		for (UWidget* Page : ItemPages)
		{
			RemoveChild(Page);
		}
		ItemPages.Reset();
		if (!Items.IsEmpty() && (!EntryClass || !EntryClass->ImplementsInterface(UUserObjectListEntry::StaticClass())))
		{
			UE_LOG(LogPrismUI, Warning, TEXT("[Carousel] SetItems Widget=%s Result=NoEntryClass: set an Entry Class that implements User Object List Entry"), *GetPathName());
		}
		else
		{
			for (UObject* Item : Items)
			{
				// Pages belong to the user widget the carousel is in, as a list's rows do.
				UUserWidget* Page = GetTypedOuter<UUserWidget>() ? CreateWidget<UUserWidget>(this, EntryClass) : CreateWidget<UUserWidget>(GetWorld(), EntryClass);
				if (!Page)
				{
					continue;
				}
				ItemPages.Add(Page);
				AddChild(Page);
				if (IUserObjectListEntry* Entry = Cast<IUserObjectListEntry>(Page))
				{
					PrismCarouselPrivate::FListEntryAccess::SetItem(*Entry, Item);
				}
				else
				{
					IUserObjectListEntry::Execute_OnListItemObjectSet(Page, Item);
				}
			}
		}
		if (!Slots.IsEmpty() && PageBefore != ActivePage)
		{
			ShowPage(FMath::Min(PageBefore, Slots.Num() - 1), 0);
		}
	}
	NotifyPage();
}

//~ Settings

void UPrismCarousel::SetPeek(float InPeek)
{
	Peek = FMath::Max(InPeek, 0.f);
	RefreshLook(/*bAnimate*/ false);
}

void UPrismCarousel::SetWrap(bool bInWrap)
{
	bWrap = bInWrap;
	RefreshLook(/*bAnimate*/ true);
}

void UPrismCarousel::SetShowArrows(bool bInShow)
{
	bShowArrows = bInShow;
	RefreshLook(/*bAnimate*/ false);
}

void UPrismCarousel::SetShowDots(bool bInShow)
{
	bShowDots = bInShow;
	RefreshLook(/*bAnimate*/ false);
}

void UPrismCarousel::SetAutoAdvance(float Seconds)
{
	AutoAdvance = FMath::Max(Seconds, 0.f);
	RefreshLook(/*bAnimate*/ false);
	if (MyCarousel.IsValid())
	{
		MyCarousel->SetAdvanceStopped(false);
	}
}

bool UPrismCarousel::IsAutoAdvancing() const
{
	return MyCarousel.IsValid() && MyCarousel->IsAdvancing();
}

//~ The screen around it

void UPrismCarousel::FindScreen()
{
	if (Screen.IsValid() || !MyCarousel.IsValid() || AutoAdvance <= 0.f)
	{
		return;
	}
	if (UCommonActivatableWidget* Found = UCommonUIActionRouterBase::FindOwningActivatable(MyCarousel, GetOwningLocalPlayer()))
	{
		Screen = Found;
		Found->OnActivated().AddUObject(this, &UPrismCarousel::HandleScreenActivated);
	}
}

void UPrismCarousel::ForgetScreen()
{
	if (UCommonActivatableWidget* Known = Screen.Get())
	{
		Known->OnActivated().RemoveAll(this);
	}
	Screen.Reset();
}

void UPrismCarousel::HandleScreenActivated()
{
	if (MyCarousel.IsValid())
	{
		MyCarousel->SetAdvanceStopped(false);
	}
}

bool UPrismCarousel::CanAdvance()
{
	FindScreen();
	const UCommonActivatableWidget* Around = Screen.Get();
	if (!Around)
	{
		// No CommonUI screen to ask: what is drawn is in front.
		return true;
	}
	const UCommonUIActionRouterBase* Router = UCommonUIActionRouterBase::Get(*this);
	return Around->IsActivated() && (!Router || Router->IsWidgetInActiveRoot(Around));
}

//~ Look

const FPrismCarouselLook& UPrismCarousel::GetEffectiveLook() const
{
	if (Style)
	{
		return Style->Look;
	}
	const UPrismCarouselStyle* Named = NamedStyle.Get<UPrismCarouselStyle>();
	return Named ? Named->Look : Look;
}

void UPrismCarousel::SetStyle(UPrismCarouselStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		RefreshStyle();
	}
}

void UPrismCarousel::SetStyleName(FName InName)
{
	if (StyleName != InName)
	{
		StyleName = InName;
		RefreshStyle();
	}
}

void UPrismCarousel::SetLook(const FPrismCarouselLook& InLook)
{
	Look = InLook;
	RefreshStyle();
}

void UPrismCarousel::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		// What is on the pages resolves against the override too, so tell them all.
		FPrismThemeRegistry::BroadcastThemeChanged(this);
	}
}

void UPrismCarousel::HandleThemeChanged()
{
	RefreshStyle();
}

void UPrismCarousel::RefreshStyle()
{
	NamedStyle.Resolve(*this, Style, StyleName, PrismDefaultStyles::Get(*UPrismCarouselStyle::StaticClass()), FPrismNamedStyle::IsUntouched(Look, GetDefault<UPrismCarousel>()->Look));
	RefreshLook(/*bAnimate*/ false);
}

void UPrismCarousel::RefreshLook(bool bAnimate)
{
	if (!MyCarousel.IsValid())
	{
		return;
	}
	FPrismCarouselBehavior Behavior;
	Behavior.Peek = Peek;
	Behavior.bWrap = bWrap;
	Behavior.bShowArrows = bShowArrows;
	Behavior.bShowDots = bShowDots;
	Behavior.AdvanceSeconds = IsDesignTime() ? 0.f : AutoAdvance;
	const TOptional<EFocusCause> Focus = MyCarousel->HasAnyUserFocus();
	const bool bFocusVisible = Focus.IsSet() && PrismFocusVisibility::ShouldShow(Focus.GetValue(), GetOwningLocalPlayer());
	MyCarousel->SetLook(GetEffectiveLook(), Behavior, FPrismThemeRegistry::ResolveTheme(this), bFocusVisible, bAnimate && !IsDesignTime());
}

#undef LOCTEXT_NAMESPACE
