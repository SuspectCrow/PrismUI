#pragma once

#include "CoreMinimal.h"

class USoundBase;
class UWidget;

/**
 * Plays the UI sounds of the theme for Prism widgets.
 *
 * One action makes one sound, the most telling one: a button that opens a dialog is heard as the dialog opening. A
 * control compares GetPlayCount before and after it has told its listeners, and plays its own sound only when nothing
 * else did.
 */
namespace PrismSounds
{
	/**
	 * Plays a sound token of the widget's theme through Slate, so it also plays while the game is paused. Returns whether
	 * it played: not in the designer, nor when the token is None, is not in the theme, or is still loading.
	 */
	bool Play(const UWidget& Widget, FName Token);

	/**
	 * Plays a sound for the pointer or focus arriving, unless another one has just played. A screen that opens or closes
	 * puts something new under the pointer, and a gamepad's cursor follows its focus: neither is news of its own.
	 */
	bool PlayHover(const UWidget& Widget, FName Token);

	/** How many sounds have played since start-up. */
	uint32 GetPlayCount();

	/** Real time in seconds, which goes on while the game is paused. */
	double GetTime();

#if WITH_DEV_AUTOMATION_TESTS
	/** While one exists, sounds are listed here instead of being heard, and time stands still unless the test moves it. */
	struct FScopedRecorder
	{
		FScopedRecorder();
		~FScopedRecorder();
		UE_NONCOPYABLE(FScopedRecorder);

		/** The tokens played since the last call, in order, as "Sound.Open, Sound.Click". */
		FString Take();

		TArray<FName> Tokens;
		double Time = 1000.0;
	};
#endif
}
