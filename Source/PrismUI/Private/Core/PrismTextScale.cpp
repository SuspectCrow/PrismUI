#include "Core/PrismTextScale.h"

#include "Core/PrismThemeRegistry.h"
#include "HAL/IConsoleManager.h"
#include "PrismUIModule.h"

namespace PrismTextScalePrivate
{
	float LastScale = 1.f;

	void HandleChanged(IConsoleVariable* Variable)
	{
		const float Scale = PrismTextScale::Get();
		if (LastScale != Scale)
		{
			LastScale = Scale;
			UE_LOG(LogPrismUI, Log, TEXT("[Text] Scale=%.2f"), Scale);
			// Widgets keep the fonts they resolved; this makes them resolve again.
			FPrismThemeRegistry::BroadcastThemeChanged();
		}
	}

	TAutoConsoleVariable<float> CVarTextScale(
		TEXT("Prism.TextScale"),
		1.f,
		TEXT("Size of every Prism UI text that has a text style of the theme: 1 is the theme's size (0.5 to 2).\n")
		TEXT("Meant for an accessibility setting of the player."),
		FConsoleVariableDelegate::CreateStatic(&HandleChanged),
		ECVF_Default);
}

float PrismTextScale::Get()
{
	return FMath::Clamp(PrismTextScalePrivate::CVarTextScale.GetValueOnGameThread(), Min, Max);
}

void PrismTextScale::Set(float Scale)
{
	PrismTextScalePrivate::CVarTextScale->Set(Scale, ECVF_SetByGameSetting);
}
