#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FPrismGradientEditSession;
struct FPrismGradientShape;
struct FPrismGradientView;

/** Above the strip: the gradient's type and angle, and the buttons that turn it round and a quarter turn. A preset asset has only the first button. */
class SPrismGradientShapeBar : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismGradientShapeBar) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientEditSession>& InSession);

private:
	TOptional<FPrismGradientShape> GetShape() const;
	/** A radial gradient has no angle. */
	bool HasAngle() const;
	TSharedRef<SWidget> MakeTypeMenu();
	TSharedRef<SWidget> MakeAngle();
	void Reverse();
	void Rotate();

	TSharedPtr<FPrismGradientView> View;
};
