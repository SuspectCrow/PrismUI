#pragma once

#include "CoreMinimal.h"

class FPrismGradientEditSession;
struct FPrismGradientView;
class SWindow;

/** The one gradient window, and the session that edits through it. */
struct FPrismGradientWindow
{
	TWeakPtr<SWindow> Window;
	/** The gradient it shows. */
	FString Key;
	/** Null while no session has it. */
	FPrismGradientEditSession* Session = nullptr;
	TSharedPtr<FPrismGradientView> View;
	/** Counts the hand-overs, so a close scheduled before the last one does nothing. */
	uint32 Generation = 0;

	static FPrismGradientWindow& Get();

	/** Closes the window unless a new session of the same property takes it over soon. */
	void Orphan();
	/** Forgets the window once it is closed. */
	static void OnClosed(const TSharedRef<SWindow>& Closed);
};
