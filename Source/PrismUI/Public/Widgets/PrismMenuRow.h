#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PrismMenuRow.generated.h"

class UPrismIcon;
class UPrismIndicator;
class UPrismKeyHint;
class UPrismMenu;
class UPrismMenuItem;
class UPrismStateShape;
class UPrismText;
class USizeBox;

/** A row of a Prism Menu: an icon or a check mark, a text, and a key or a submenu arrow. Made by the menu. */
UCLASS(NotBlueprintable, HideDropdown, meta = (DisplayName = "Prism Menu Row"))
class PRISMUI_API UPrismMenuRow : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Joins the row to its menu. bInKeepIconRoom leaves room for an icon, to line its text up with the other rows. */
	void Setup(UPrismMenu& InMenu, UPrismMenuItem& InItem, int32 InIndex, bool bInKeepIconRoom);

	/** Shows the item as it is now, in the menu's look. */
	void Refresh(bool bAnimate = false);
	void SetHighlighted(bool bInHighlighted);

	UPrismMenuItem* GetItem() const { return Item; }
	UPrismText* GetLabel() const { return Label; }
	UPrismIcon* GetIcon() const { return Icon; }
	UPrismIndicator* GetCheckMark() const { return CheckMark; }
	UPrismIndicator* GetArrow() const { return Arrow; }
	UPrismKeyHint* GetKeyHint() const { return KeyHint; }
	UPrismStateShape* GetBackground() const { return Background; }

	//~ UUserWidget
	virtual bool Initialize() override;

protected:
	//~ UUserWidget
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	void BuildDefaultWidgetTree();
	void UpdateStates(bool bAnimate);

private:
	UPROPERTY(Transient)
	TObjectPtr<UPrismStateShape> Background;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> IconRoom;

	UPROPERTY(Transient)
	TObjectPtr<UPrismIcon> Icon;

	UPROPERTY(Transient)
	TObjectPtr<UPrismIndicator> CheckMark;

	UPROPERTY(Transient)
	TObjectPtr<UPrismText> Label;

	UPROPERTY(Transient)
	TObjectPtr<UPrismKeyHint> KeyHint;

	UPROPERTY(Transient)
	TObjectPtr<UPrismIndicator> Arrow;

	UPROPERTY(Transient)
	TObjectPtr<UPrismMenuItem> Item;

	TWeakObjectPtr<UPrismMenu> Menu;
	int32 Index = INDEX_NONE;
	bool bKeepIconRoom = false;
	bool bHighlighted = false;
};
