#include "Widgets/PrismToastHost.h"

#include "Core/PrismNotificationSubsystem.h"
#include "Core/PrismSounds.h"
#include "Core/PrismThemeRegistry.h"
#include "Slate/SPrismReveal.h"
#include "Styles/PrismToastStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/PrismToast.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismToastHost::UPrismToastHost(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// It covers the area it may use, usually the whole screen: clicks go through.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

TSharedRef<SWidget> UPrismToastHost::RebuildWidget()
{
	// Its own widget tree stays empty: a Vertical Box cannot take a child at its start, and the stack grows that way too.
	Super::RebuildWidget();
	SAssignNew(MyBox, SBox)
	[
		SAssignNew(MyStack, SVerticalBox)
	];
	ThemeBinding.Bind(this);
	return MyBox.ToSharedRef();
}

void UPrismToastHost::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyLayout();
	if (IsDesignTime() && MyStack.IsValid())
	{
		ShowSamples();
	}
}

void UPrismToastHost::ReleaseSlateResources(bool bReleaseChildren)
{
	Clear();
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyBox.Reset();
	MyStack.Reset();
}

void UPrismToastHost::HandleThemeChanged()
{
	ApplyLayout();
}

void UPrismToastHost::NativeConstruct()
{
	Super::NativeConstruct();
	if (UPrismNotificationSubsystem* Notifications = UPrismNotificationSubsystem::Get(GetOwningLocalPlayer()))
	{
		Notifications->AddHost(*this);
	}
}

void UPrismToastHost::NativeDestruct()
{
	if (UPrismNotificationSubsystem* Notifications = UPrismNotificationSubsystem::Get(GetOwningLocalPlayer()))
	{
		Notifications->RemoveHost(*this);
	}
	Super::NativeDestruct();
}

bool UPrismToastHost::IsAtTop() const
{
	return Placement == EPrismToastPlacement::TopLeft || Placement == EPrismToastPlacement::Top || Placement == EPrismToastPlacement::TopRight;
}

FVector2D UPrismToastHost::GetEdgeDirection() const
{
	switch (Placement)
	{
	case EPrismToastPlacement::TopLeft:
	case EPrismToastPlacement::BottomLeft:
		return FVector2D(-1.0, 0.0);
	case EPrismToastPlacement::TopRight:
	case EPrismToastPlacement::BottomRight:
		return FVector2D(1.0, 0.0);
	case EPrismToastPlacement::Top:
		return FVector2D(0.0, -1.0);
	default:
		return FVector2D(0.0, 1.0);
	}
}

void UPrismToastHost::ApplyLayout()
{
	if (!MyBox.IsValid())
	{
		return;
	}
	const FVector2D Edge = GetEdgeDirection();
	MyBox->SetHAlign(Edge.X < 0.0 ? HAlign_Left : Edge.X > 0.0 ? HAlign_Right : HAlign_Center);
	MyBox->SetVAlign(IsAtTop() ? VAlign_Top : VAlign_Bottom);
	MyBox->SetPadding(EdgePaddingTokens.Resolve(FPrismThemeRegistry::ResolveTheme(this), EdgePadding));
	for (const FPrismToastItem& Item : Items)
	{
		Item.Reveal->SetContentPadding(IsAtTop() ? FMargin(0.f, 0.f, 0.f, Spacing) : FMargin(0.f, Spacing, 0.f, 0.f));
	}
}

void UPrismToastHost::SetPlacement(EPrismToastPlacement InPlacement)
{
	Placement = InPlacement;
	ApplyLayout();
}

void UPrismToastHost::SetToastClass(TSubclassOf<UPrismToast> InToastClass)
{
	ToastClass = InToastClass;
	SpareToasts.Reset();
}

void UPrismToastHost::SetToastStyle(UPrismToastStyle* InToastStyle)
{
	ToastStyle = InToastStyle;
	SpareToasts.Reset();
	for (const FPrismToastItem& Item : Items)
	{
		if (ToastStyle)
		{
			Item.Toast->SetStyle(ToastStyle);
		}
	}
}

FPrismToastItem* UPrismToastHost::AddToast(FName Id)
{
	FPrismToastItem Item;
	Item.Id = Id;
	if (SpareToasts.Num() > 0)
	{
		Item.Toast = SpareToasts.Pop();
	}
	else
	{
		Item.Toast = CreateWidget<UPrismToast>(this, ToastClass ? ToastClass : TSubclassOf<UPrismToast>(UPrismToast::StaticClass()));
		if (ToastStyle)
		{
			Item.Toast->SetStyle(ToastStyle);
		}
	}
	Item.Reveal = SNew(SPrismReveal).Open(false);
	Item.Reveal->SetContent(Item.Toast->TakeWidget());
	if (!MyStack.IsValid())
	{
		return nullptr;
	}

	// Items and the stack's slots run from top to bottom; the far end is down for a stack at the top.
	const int32 Index = IsAtTop() != bNewestAtEdge ? Items.Num() : 0;
	MyStack->InsertSlot(Index).AutoHeight()[Item.Reveal.ToSharedRef()];
	Items.Insert(MoveTemp(Item), Index);
	ApplyLayout();
	return &Items[Index];
}

void UPrismToastHost::RemoveItem(int32 Index)
{
	const FPrismToastItem Item = Items[Index];
	Items.RemoveAt(Index);
	if (MyStack.IsValid())
	{
		MyStack->RemoveSlot(Item.Reveal.ToSharedRef());
	}
	const UClass* Class = ToastClass ? ToastClass.Get() : UPrismToast::StaticClass();
	if (SpareToasts.Num() < MaxToasts && Item.Toast->GetClass() == Class)
	{
		SpareToasts.Add(Item.Toast);
	}
}

void UPrismToastHost::Clear()
{
	while (Items.Num() > 0)
	{
		RemoveItem(Items.Num() - 1);
	}
}

void UPrismToastHost::ShowNotifications(TConstArrayView<FPrismNotificationQueue::FEntry> Entries, float DeltaSeconds, bool bAnimate)
{
	if (!MyStack.IsValid())
	{
		return;
	}
	const FVector2D Edge = GetEdgeDirection();

	// Those already here move on first, so a new one starts from its first frame.
	for (int32 Index = Items.Num() - 1; Index >= 0; --Index)
	{
		FPrismToastItem& Item = Items[Index];
		if (!Item.bLeaving && !Entries.ContainsByPredicate([&Item](const FPrismNotificationQueue::FEntry& Entry) { return Entry.Notification.Id == Item.Id; }))
		{
			Item.bLeaving = true;
			Item.Reveal->SetOpen(false, Item.Toast->StartMotion(/*bIn*/ false, Edge));
		}
		const bool bDone = Item.Toast->AdvanceMotion(DeltaSeconds);
		if (Item.bLeaving && bDone && !Item.Reveal->IsAnimating())
		{
			RemoveItem(Index);
		}
	}

	UPrismToast* Loudest = nullptr;
	for (const FPrismNotificationQueue::FEntry& Entry : Entries)
	{
		FPrismToastItem* Item = Items.FindByPredicate([&Entry](const FPrismToastItem& Each) { return !Each.bLeaving && Each.Id == Entry.Notification.Id; });
		const bool bNew = Item == nullptr;
		if (bNew)
		{
			Item = AddToast(Entry.Notification.Id);
			if (!Item)
			{
				return;
			}
			// After the others there is nobody to move: its place is there at once, and it only fades in.
			const FPrismResolvedTransition Motion = Item->Toast->StartMotion(/*bIn*/ true, Edge, bAnimate);
			Item->Reveal->SetOpen(true, bNewestAtEdge ? Motion : FPrismResolvedTransition());
		}
		UPrismToast* Toast = Item->Toast;
		Toast->SetTimeLeftShare(Entry.GetTimeLeftShare());

		// Several at once make one sound: the most serious one's.
		if (Entry.bSoundDue && (!Loudest || Entry.Notification.Kind > Loudest->GetNotification().Kind))
		{
			Loudest = Toast;
		}
		if (bNew || Item->Revision != Entry.Revision)
		{
			// Last: it runs the toast's own graph, which may do anything, also take this host off the screen.
			Item->Revision = Entry.Revision;
			Toast->SetNotification(Entry.Notification);
			if (!MyStack.IsValid())
			{
				return;
			}
		}
	}
	if (Loudest)
	{
		PrismSounds::Play(*Loudest, Loudest->GetSound());
	}
}

UPrismToast* UPrismToastHost::FindToast(FName Id) const
{
	const FPrismToastItem* Item = Items.FindByPredicate([Id](const FPrismToastItem& Each) { return !Each.bLeaving && Each.Id == Id; });
	return Item ? Item->Toast.Get() : nullptr;
}

TArray<UPrismToast*> UPrismToastHost::GetToasts() const
{
	TArray<UPrismToast*> Toasts;
	for (const FPrismToastItem& Item : Items)
	{
		Toasts.Add(Item.Toast);
	}
	return Toasts;
}

bool UPrismToastHost::IsOnScreen() const
{
	TSharedPtr<SWidget> Widget = GetCachedWidget();
	while (Widget.IsValid() && Widget->GetVisibility().IsVisible())
	{
		const TSharedPtr<SWidget> Parent = Widget->GetParentWidget();
		if (!Parent.IsValid())
		{
			return Widget->Advanced_IsWindow();
		}
		// A switcher (and with it a CommonUI stack) counts only the page it shows among its children.
		bool bShown = false;
		if (FChildren* Children = Parent->GetChildren())
		{
			Children->ForEachWidget([&](const SWidget& Child) { bShown |= &Child == Widget.Get(); });
		}
		if (!bShown)
		{
			return false;
		}
		Widget = Parent;
	}
	return false;
}

void UPrismToastHost::ShowSamples()
{
	Clear();
	FPrismNotificationQueue Samples;
	for (int32 Index = 0; Index < MaxToasts; ++Index)
	{
		FPrismNotification Sample;
		Sample.Title = INVTEXT("Notification");
		Sample.Body = INVTEXT("Shown only in the designer.");
		Sample.Kind = static_cast<EPrismNotificationKind>(Index % 4);
		Samples.Add(Sample);
	}
	ShowNotifications(Samples.Advance(0.f, MaxToasts, 1.f), 0.f, /*bAnimate*/ false);
}

#if WITH_EDITOR
const FText UPrismToastHost::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
