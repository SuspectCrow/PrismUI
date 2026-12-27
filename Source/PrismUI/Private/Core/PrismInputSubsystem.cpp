#include "Core/PrismInputSubsystem.h"

#include "Core/PrismUISettings.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "PrismUIModule.h"

void UPrismInputSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UEnhancedInputLocalPlayerSubsystem>();
	Super::Initialize(Collection);
}

void UPrismInputSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	Super::PlayerControllerChanged(NewPlayerController);
	if (NewPlayerController)
	{
		AddUIMappingContext();
	}
}

bool UPrismInputSubsystem::AddUIMappingContext()
{
	const UPrismUISettings* Settings = GetDefault<UPrismUISettings>();
	if (Settings->UIMappingContext.IsNull())
	{
		return false;
	}
	const UInputMappingContext* Context = Settings->UIMappingContext.LoadSynchronous();
	UEnhancedInputLocalPlayerSubsystem* EnhancedInput = GetLocalPlayer() ? GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Context || !EnhancedInput || !EnhancedInput->GetPlayerInput())
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Input] AddUIMappingContext Context=%s Result=%s"), *Settings->UIMappingContext.ToString(),
			!Context ? TEXT("NotLoaded") : TEXT("NoPlayerInput"));
		return false;
	}
	if (!EnhancedInput->HasMappingContext(Context))
	{
		EnhancedInput->AddMappingContext(Context, Settings->UIMappingContextPriority);
	}
	UE_LOG(LogPrismUI, Log, TEXT("[Input] AddUIMappingContext Context=%s Result=Added"), *Context->GetName());
	return true;
}
