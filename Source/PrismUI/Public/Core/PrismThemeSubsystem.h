#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PrismThemeSubsystem.generated.h"

class ULocalPlayer;
class UPrismTheme;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPrismThemeChangedEvent, UPrismTheme*, NewTheme, ULocalPlayer*, Player);

/**
 * Holds the themes of one running game: the active theme and, optionally, a theme per local player.
 *
 * One instance per game instance, so two play-in-editor sessions do not share a theme and nothing survives the end
 * of a session.
 */
UCLASS()
class PRISMUI_API UPrismThemeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UPrismThemeSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Switches the theme of the whole game. Every Prism widget updates. Null returns to the project default. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetActiveTheme(UPrismTheme* NewTheme);

	/** The theme of the game. Never null. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme")
	UPrismTheme* GetActiveTheme() const;

	/** Gives one local player a theme of their own (split-screen). Null removes it, so the player follows the game. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetPlayerTheme(ULocalPlayer* Player, UPrismTheme* NewTheme);

	/** The theme a local player's widgets use: their own if one is set, otherwise the game's. Never null. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme")
	UPrismTheme* GetPlayerTheme(const ULocalPlayer* Player) const;

	/** Fired after a theme switch. Player is null when the game's theme changed. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Theme")
	FPrismThemeChangedEvent OnThemeChanged;

private:
	UPROPERTY(Transient)
	TObjectPtr<UPrismTheme> ActiveTheme;

	UPROPERTY(Transient)
	TMap<TObjectPtr<ULocalPlayer>, TObjectPtr<UPrismTheme>> PlayerThemes;
};
