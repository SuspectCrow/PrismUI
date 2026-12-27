#include "Core/PrismSounds.h"

#include "Components/Widget.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Framework/Application/SlateApplication.h"
#include "Sound/SlateSound.h"
#include "Sound/SoundBase.h"

namespace PrismSoundsPrivate
{
	/** A hover sound this soon after any other is left out. Also the least time between two of them. */
	constexpr double HoverQuietTime = 0.1;

	uint32 PlayCount = 0;
	double LastPlayTime = -1.0;

#if WITH_DEV_AUTOMATION_TESTS
	PrismSounds::FScopedRecorder* Recorder = nullptr;
#endif
}

bool PrismSounds::Play(const UWidget& Widget, FName Token)
{
	using namespace PrismSoundsPrivate;
	if (Token.IsNone() || Widget.IsDesignTime() || !FSlateApplication::IsInitialized())
	{
		return false;
	}
	const TSoftObjectPtr<USoundBase>* Entry = FPrismThemeRegistry::ResolveTheme(&Widget)->FindSound(Token);
	USoundBase* Sound = Entry ? Entry->Get() : nullptr;
	if (!Sound)
	{
		return false;
	}

	++PlayCount;
	LastPlayTime = GetTime();
#if WITH_DEV_AUTOMATION_TESTS
	if (Recorder)
	{
		Recorder->Tokens.Add(Token);
		return true;
	}
#endif
	FSlateSound SlateSound;
	SlateSound.SetResourceObject(Sound);
	FSlateApplication::Get().PlaySound(SlateSound);
	return true;
}

bool PrismSounds::PlayHover(const UWidget& Widget, FName Token)
{
	using namespace PrismSoundsPrivate;
	const bool bQuiet = PlayCount > 0 && GetTime() - LastPlayTime < HoverQuietTime;
	return !bQuiet && Play(Widget, Token);
}

uint32 PrismSounds::GetPlayCount()
{
	return PrismSoundsPrivate::PlayCount;
}

double PrismSounds::GetTime()
{
#if WITH_DEV_AUTOMATION_TESTS
	if (PrismSoundsPrivate::Recorder)
	{
		return PrismSoundsPrivate::Recorder->Time;
	}
#endif
	return FPlatformTime::Seconds();
}

#if WITH_DEV_AUTOMATION_TESTS
PrismSounds::FScopedRecorder::FScopedRecorder()
{
	check(!PrismSoundsPrivate::Recorder);
	PrismSoundsPrivate::Recorder = this;
	PrismSoundsPrivate::LastPlayTime = -1.0;
}

PrismSounds::FScopedRecorder::~FScopedRecorder()
{
	PrismSoundsPrivate::Recorder = nullptr;
	PrismSoundsPrivate::LastPlayTime = -1.0;
}

FString PrismSounds::FScopedRecorder::Take()
{
	const FString Result = FString::JoinBy(Tokens, TEXT(", "), [](FName Token) { return Token.ToString(); });
	Tokens.Reset();
	return Result;
}
#endif
