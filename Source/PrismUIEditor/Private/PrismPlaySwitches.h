#pragma once

#include "CoreMinimal.h"

/**
 * Puts Prism UI's accessibility switches (reduced motion, text size) back when a game played in the editor ends. They are
 * console variables, the editor's own too, so a player's saved large texts would otherwise stay on in the designer.
 */
class FPrismPlaySwitches
{
public:
	void Bind();
	void Unbind();

	void HandlePlayStarting(const bool bIsSimulating);
	void HandlePlayEnded(const bool bIsSimulating);

private:
	/** A switch as it was before the game started. */
	struct FSavedSwitch
	{
		const TCHAR* Name = nullptr;
		FString Value;
	};

	TArray<FSavedSwitch> SavedSwitches;
	FDelegateHandle StartHandle;
	FDelegateHandle EndHandle;
};
