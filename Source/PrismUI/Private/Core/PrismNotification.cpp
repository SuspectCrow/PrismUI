#include "Core/PrismNotification.h"

float FPrismNotificationQueue::FEntry::GetTimeLeftShare() const
{
	if (Notification.bUntilRemoved)
	{
		return -1.f;
	}
	return Duration > 0.f ? FMath::Clamp(TimeLeft / Duration, 0.f, 1.f) : 1.f;
}

FName FPrismNotificationQueue::Add(const FPrismNotification& Notification)
{
	const uint64 Order = NextOrder++;
	FEntry* Entry = Notification.Id.IsNone() ? nullptr : Entries.FindByPredicate([&Notification](const FEntry& Each) { return Each.Notification.Id == Notification.Id; });
	if (Entry)
	{
		// A change is seen, not heard: a percentage that counts up would ring at every step. Another kind is news.
		Entry->bSoundDue |= Entry->Notification.Kind != Notification.Kind;
		Entry->Notification = Notification;
		Entry->bRestart = true;
		++Entry->Revision;
	}
	else
	{
		Entry = &Entries.AddDefaulted_GetRef();
		Entry->Notification = Notification;
		Entry->Order = Order;
		if (Notification.Id.IsNone())
		{
			// A numbered name: the text is stored once, however many there are.
			Entry->Notification.Id = FName(TEXT("PrismNotification"), static_cast<int32>(Order % MAX_int32) + 1);
		}
	}
	const FName Id = Entry->Notification.Id;
	Entries.Sort([](const FEntry& A, const FEntry& B)
	{
		return A.Notification.Priority != B.Notification.Priority ? A.Notification.Priority > B.Notification.Priority : A.Order < B.Order;
	});
	return Id;
}

bool FPrismNotificationQueue::Remove(FName Id)
{
	return Entries.RemoveAll([Id](const FEntry& Entry) { return Entry.Notification.Id == Id; }) > 0;
}

FPrismNotificationQueue::FShown FPrismNotificationQueue::Advance(float DeltaSeconds, int32 MaxShown, float DefaultDuration)
{
	for (FEntry& Entry : Entries)
	{
		if (Entry.bShown && !Entry.bRestart)
		{
			Entry.TimeLeft -= DeltaSeconds;
		}
	}
	Entries.RemoveAll([](const FEntry& Entry) { return Entry.bShown && !Entry.bRestart && !Entry.Notification.bUntilRemoved && Entry.TimeLeft <= 0.f; });

	FShown Shown;
	const int32 NumShown = FMath::Clamp(MaxShown, 0, Entries.Num());
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		FEntry& Entry = Entries[Index];
		const bool bShow = Index < NumShown;
		// Also one that comes back after a more important one took its place: what is left of its time could be a blink.
		if (bShow && (!Entry.bShown || Entry.bRestart))
		{
			Entry.Duration = Entry.Notification.Duration > 0.f ? Entry.Notification.Duration : DefaultDuration;
			Entry.TimeLeft = Entry.Duration;
			Entry.bRestart = false;
		}
		Entry.bShown = bShow;
		if (bShow)
		{
			Shown.Add(Entry);
			Entry.bSoundDue = false;
		}
	}
	return Shown;
}

const FPrismNotificationQueue::FEntry* FPrismNotificationQueue::Find(FName Id) const
{
	return Entries.FindByPredicate([Id](const FEntry& Entry) { return Entry.Notification.Id == Id; });
}
