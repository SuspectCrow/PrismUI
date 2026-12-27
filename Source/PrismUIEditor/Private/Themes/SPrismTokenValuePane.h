#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTheme.h"
#include "Widgets/SCompoundWidget.h"
#include "SPrismTokenValuePane.generated.h"

class FPrismTokenEditorModel;
class IDetailsView;

/**
 * A copy of the token the pane edits: one member for each kind whose value is a struct. It lives inside the theme, so that
 * the token fields of a text style or a shadow show that theme's values.
 */
UCLASS(Transient)
class UPrismTokenValue : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Value", meta = (ShowOnlyInnerProperties))
	FPrismTypography Typography;

	UPROPERTY(EditAnywhere, Category = "Value", meta = (ShowOnlyInnerProperties))
	FPrismFontFamily Fonts;

	UPROPERTY(EditAnywhere, Category = "Value", meta = (ShowOnlyInnerProperties))
	FPrismShadowPreset Shadows;

	UPROPERTY(EditAnywhere, Category = "Value", meta = (ShowOnlyInnerProperties))
	FPrismEasingCurve Easings;

	TFunction<void(EPropertyChangeType::Type)> OnEdited;

	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
};

/** The right side of the Token Editor: the rows of a value that does not fit in a cell. Hidden while no such cell is chosen. */
class SPrismTokenValuePane : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismTokenValuePane) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismTokenEditorModel>& InModel);
	virtual ~SPrismTokenValuePane() override;

	/** What the rows edit. Null while hidden. */
	UPrismTokenValue* GetValue() const { return Value.Get(); }

private:
	/** For another cell. */
	void Show();
	/** After a change from elsewhere, such as an undo. */
	void Read();
	void Write(EPropertyChangeType::Type Change);
	/** The member the chosen cell's kind is kept in. */
	const FProperty* GetMember() const;

	TSharedPtr<FPrismTokenEditorModel> Model;
	TStrongObjectPtr<UPrismTokenValue> Value;
	TSharedPtr<IDetailsView> View;
	bool bWriting = false;
};
