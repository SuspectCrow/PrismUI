#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class UHorizontalBox;
class UOverlay;
class UPrismIcon;
class UPrismShape;
class UPrismText;
class UWidget;
class UWidgetTree;
struct FInputChord;
struct FPrismKeyHintLook;

/**
 * The key chip Prism Key Hint and Prism Key Selector share: a shape, a strip over it that fills from the left, and the
 * key's text over both, designed by an FPrismKeyHintLook.
 */
namespace PrismKeyChip
{
	/** The widget names of a chip. */
	struct FNames
	{
		FName Root;
		FName Chip;
		FName Fill;
		FName Text;
		FName Icon;
	};

	struct FParts
	{
		UPrismShape* Chip = nullptr;
		UPrismShape* Fill = nullptr;
		UPrismText* Text = nullptr;
		UPrismIcon* Icon = nullptr;
	};

	/** Builds a chip in a widget tree: an overlay, so the strip covers the whole chip. */
	UOverlay* Build(UWidgetTree& WidgetTree, const FNames& Names, FParts& OutParts);

	/** Puts a row named "Keys" around a chip, with an empty one named "Modifiers" before it for a combo's other keys. */
	UHorizontalBox* BuildRow(UWidgetTree& WidgetTree, UOverlay& Chip, TObjectPtr<UHorizontalBox>& OutModifiers);

	/**
	 * Shows one chip per key in the row, each with the separator after it; no keys empties it. The chips are kept while
	 * their number stays, so a new look or theme changes them in place. OnIconLoaded as in GetKeyIcon.
	 */
	void ShowModifiers(UHorizontalBox& Row, TConstArrayView<FKey> Keys, const FPrismKeyHintLook& Look, const UWidget& Owner, bool bChipBehindIcon, const FSimpleDelegate& OnIconLoaded);

	/** Applies a look to whichever parts exist. */
	void ApplyLook(const FPrismKeyHintLook& Look, const FParts& Parts);

	/** Shows the strip filled to Amount (0 to 1); 0 hides it. */
	void SetFill(UPrismShape* Fill, float Amount);

	/**
	 * Shows Text or, when there is one, Icon in its place. The text widget gets the text either way, so it can be read.
	 * Returns whether the icon shows: a chip without an icon widget (an older Blueprint) keeps the text.
	 */
	bool ShowKey(const FParts& Parts, const FText& Text, UObject* Icon);

	/**
	 * The icon of a key the way the player's gamepad draws it, in the owner's theme. Null when it has none, and while it
	 * loads: OnLoaded is then called once it has.
	 */
	UObject* GetKeyIcon(const FKey& Key, const UWidget& Owner, const FSimpleDelegate& OnLoaded);

	/** The text for a key, named the way the player's gamepad and the owner's theme name it. */
	FText GetKeyLabel(const FKey& Key, const UWidget& Owner);

	/** The chord's modifiers in the order players know: Ctrl, Shift, Alt. Left keys name both sides. */
	TArray<FKey> GetModifiers(const FInputChord& Chord);

	/**
	 * The text for a chord: its modifiers and key joined by Separator ("Ctrl + H"). With no key, the modifiers followed
	 * by an ellipsis ("Ctrl + ..."): a combo still being pressed.
	 */
	FText GetChordLabel(const FInputChord& Chord, const FText& Separator, const UWidget& Owner);
}
