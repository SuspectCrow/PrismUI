#pragma once

#include "CoreMinimal.h"
#include "Widgets/PrismButtonBase.h"
#include "PrismSectionParts.generated.h"

class UPrismStateShape;
struct FPrismInteractiveLook;

/**
 * The clickable header of a Prism Section that opens and closes: only the ground that lights up and takes the focus.
 * The section's title, description and arrow lie over it, and its look (Header) designs it.
 *
 * For a button of another kind, a small one beside the title for example, use a Prism Button with the same name
 * ("Toggle") in the section's Blueprint instead.
 */
UCLASS(meta = (DisplayName = "Prism Section Toggle"))
class PRISMUI_API UPrismSectionToggle : public UPrismButtonBase
{
	GENERATED_BODY()

public:
	/** Takes the section's look for it. */
	void SetLook(const FPrismInteractiveLook& InLook);

	UPrismStateShape* GetBackground() const { return Background; }

	//~ UPrismButtonBase
	virtual bool UsesForegroundColor() const override;

protected:
	//~ UPrismButtonBase
	virtual void BuildDefaultWidgetTree() override;
	virtual void ApplyStates(EPrismWidgetState States, bool bAnimate) override;

	UPROPERTY(Transient, meta = (BindWidgetOptional))
	TObjectPtr<UPrismStateShape> Background;
};
