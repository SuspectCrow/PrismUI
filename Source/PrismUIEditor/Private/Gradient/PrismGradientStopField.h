#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Tokens/PrismTokenField.h"

struct FPrismGradientView;

/**
 * The colour token of one gradient stop. It writes through the gradient's session, which keeps undo and the selection
 * right, and finds the session by the view: the row stays while the Details panel makes a new one.
 */
class FPrismGradientStopField : public FPrismTokenField
{
public:
	/** Null when the property's stops have no colour token, which cannot happen for a Prism gradient. */
	static TSharedPtr<FPrismGradientStopField> Make(const TSharedRef<FPrismGradientView>& View, int32 Index);
	FPrismGradientStopField(const FPrismTokenKind& InKind, const TSharedRef<IPropertyHandle>& InStops, const TSharedRef<FPrismGradientView>& InView, int32 InIndex);
	virtual ~FPrismGradientStopField() override;

	//~ Begin FPrismTokenField
	virtual TOptional<FName> GetToken() const override;
	virtual bool HasValue() const override { return true; }
	virtual bool CanEdit() const override;
	//~ End FPrismTokenField

protected:
	//~ Begin FPrismTokenField
	virtual void WriteToken(FName InToken, uint32 Flags) override;
	virtual void WriteDetached() override;
	virtual TOptional<FLinearColor> ReadColor() const override;
	virtual bool Remember() override;
	virtual void PutBack() override;
	//~ End FPrismTokenField

private:
	const FPrismGradientStop* FindStop() const;

	TSharedRef<FPrismGradientView> View;
	int32 Index = INDEX_NONE;
	TArray<FPrismGradientStop> StopsBefore;
};
