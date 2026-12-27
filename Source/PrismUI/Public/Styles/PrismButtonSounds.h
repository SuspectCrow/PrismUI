#pragma once

#include "CoreMinimal.h"
#include "PrismButtonSounds.generated.h"

/** The sounds of a clickable control, as sound tokens of the theme (Sound.*). None is silent. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismButtonSounds
{
	GENERATED_BODY()

	/** The pointer moves onto the control, or keys or a gamepad move focus to it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName Hover = TEXT("Sound.Hover");

	/**
	 * The control is clicked, by any device, a finished hold or its input action. Left out when the click itself is heard
	 * another way: it opens a Prism Dialog, for example, which has its own sound.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName Click = TEXT("Sound.Click");

	/** The control is clicked while it is locked (CommonUI's Set Is Locked). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName Locked = TEXT("Sound.Error");
};
