#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "InputCoreTypes.h"
#include "PrismKeyGlyphs.generated.h"

class UPrismTheme;

/** How one key is shown on a Prism Key Hint or Key Selector: its icon when it has one, else its text. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismKeyGlyph
{
	GENERATED_BODY()

	FPrismKeyGlyph() = default;
	explicit FPrismKeyGlyph(const FText& InLabel) : Label(InLabel) {}

	/** The text on the chip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glyph")
	FText Label;

	/** A picture of the key, a texture or a User Interface material. Loaded when a hint first shows it; the text shows until then. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glyph", meta = (AllowedClasses = "/Script/Engine.Texture,/Script/Engine.MaterialInterface"))
	TSoftObjectPtr<UObject> Icon;
};

/** The glyphs of one family of gamepads (PlayStation, Switch...), used when CommonUI reports one of its names. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismGamepadGlyphs
{
	GENERATED_BODY()

	/**
	 * The gamepad names this set is for: the Gamepad Name of CommonUI's controller data (Project Settings > Common
	 * Input > Platform Input > Controller Data). Without controller data for a pad, CommonUI reports a generic name
	 * and the Gamepad list is used.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glyphs")
	TArray<FName> GamepadNames;

	/** Keys this family names or draws differently; any other gamepad key falls back to the Gamepad list. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glyphs")
	TMap<FKey, FPrismKeyGlyph> Keys;
};

/**
 * What each key is called on a Prism Key Hint: short names for the keyboard and mouse ("Esc", "LMB"), for gamepads
 * in general ("A", "LB") and for gamepad families that name buttons their own way (PlayStation's cross and circle).
 * A key can have an icon, shown in place of its name. A key in no list shows the engine's short name. Pick the game's
 * asset in Project Settings > Prism UI > Key Glyphs; without one, the defaults of this class are used, which have no
 * icons.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Key Glyphs"))
class PRISMUI_API UPrismKeyGlyphs : public UDataAsset
{
	GENERATED_BODY()

public:
	UPrismKeyGlyphs();

	/** The glyphs in use: the theme's, or the asset named in Project Settings, or the defaults. */
	static const UPrismKeyGlyphs& Get(const UPrismTheme* Theme = nullptr);

	/**
	 * The text for a key. A gamepad key is looked up in the family of Gamepad Name first, then in the Gamepad list;
	 * any other key in the Keyboard and Mouse list. A key in no list gives the engine's short name.
	 */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Hint")
	FText GetKeyText(FKey Key, FName GamepadName) const;

	/** The icon for a key, from the same entry as its text. Null when that entry has none, or the key is in no list. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Key Hint")
	TSoftObjectPtr<UObject> GetKeyIcon(FKey Key, FName GamepadName) const;

	/** Whether any key has an icon, for a control that keeps room for them. */
	bool HasIcons() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glyphs")
	TMap<FKey, FPrismKeyGlyph> KeyboardAndMouse;

	/** Gamepad keys for any gamepad: the names on an Xbox-style pad by default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glyphs")
	TMap<FKey, FPrismKeyGlyph> Gamepad;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glyphs")
	TArray<FPrismGamepadGlyphs> GamepadFamilies;

private:
	const FPrismKeyGlyph* FindGlyph(const FKey& Key, FName GamepadName) const;
};
