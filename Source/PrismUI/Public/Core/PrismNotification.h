#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "PrismNotification.generated.h"

/** Something to tell the player in a corner of the screen, without stopping them. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismNotification
{
	GENERATED_BODY()

	/**
	 * A name for it. Showing another one with the same Id changes this one in place ("Downloading 40%") instead of
	 * adding a second, and it can be removed by it. Empty gets an Id of its own.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification")
	FName Id;

	/** Empty hides it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification")
	FText Title;

	/** The message, in rich text: theme tags work. Empty hides it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification", meta = (MultiLine = "true"))
	FText Body;

	/** Its colour, sound and icon, as the toast's look sets them for each kind. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification")
	EPrismNotificationKind Kind = EPrismNotificationKind::Info;

	/** An icon of the theme for this one. None uses the kind's. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions"))
	FName Icon;

	/** Seconds on screen, in real time. 0 uses the theme's Duration.Notification. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification", meta = (ClampMin = "0", EditCondition = "!bUntilRemoved"))
	float Duration = 0.f;

	/** It stays until it is removed, or until one with the same Id takes its place. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification")
	bool bUntilRemoved = false;

	/**
	 * Higher ones are shown first. When every place is taken, a higher one takes the place of the lowest, which comes
	 * back when there is room again. Equal ones wait their turn.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification")
	int32 Priority = 0;
};

/**
 * The rules of which notifications are shown and for how long, without widgets.
 *
 * One list, the most important first and the oldest first among equals. As many as there is room for are shown from its
 * start; the rest wait. Time passes only for the ones shown.
 */
struct PRISMUI_API FPrismNotificationQueue
{
	struct FEntry
	{
		FPrismNotification Notification;

		/** Counts the changes made to it, so that whoever shows it knows when to look again. */
		uint32 Revision = 0;

		/** Its turn among equals: the order of arrival. */
		uint64 Order = 0;

		/** Seconds it is shown for, and how many are left, once it is shown. */
		float Duration = 0.f;
		float TimeLeft = 0.f;

		bool bShown = false;

		/** Its time starts from the beginning: it was changed. */
		bool bRestart = false;

		/** Its sound is to be played: it is new, or it became another kind. Told once, by the Advance that shows it. */
		bool bSoundDue = true;

		/** The share of its time that is left, 1 to 0. Below 0 when it stays until removed. */
		float GetTimeLeftShare() const;
	};

	using FShown = TArray<FEntry, TInlineAllocator<4>>;

	/** Adds one, or changes the one with the same Id, whose time then starts again. Returns its Id. */
	FName Add(const FPrismNotification& Notification);

	/** Returns false when there is none with that Id. */
	bool Remove(FName Id);
	void Reset() { Entries.Reset(); }

	/**
	 * Moves time on, drops the ones whose time is over and gives the free places to the next in line. Returns the ones
	 * on screen, the most important first: copies, because showing one runs its toast's graph, which may add others.
	 */
	FShown Advance(float DeltaSeconds, int32 MaxShown, float DefaultDuration);

	int32 Num() const { return Entries.Num(); }
	const FEntry* Find(FName Id) const;

private:
	TArray<FEntry> Entries;
	uint64 NextOrder = 1;
};
