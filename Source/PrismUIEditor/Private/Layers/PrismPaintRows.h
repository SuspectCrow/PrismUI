#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"

class FPrismGradientEditSession;
class IDetailChildrenBuilder;
class IPropertyHandle;
class SWidget;

/**
 * What an FPrismFill paints with, for a fill's own line and for a stroke's: a colour's chip or box, a gradient's strip or
 * an image's name, and the settings of its type for the rows below.
 */
class FPrismPaintRows : public TSharedFromThis<FPrismPaintRows>
{
public:
	/** Null when the struct does not have the members this was written for. */
	static TSharedPtr<FPrismPaintRows> Make(const TSharedRef<IPropertyHandle>& Fill);

	/** Changes with the type. */
	TSharedRef<SWidget> MakePaint();
	/** What stands beside it: a colour's own opacity, as in every colour row, or the opacity of a gradient or an image. */
	TSharedRef<SWidget> MakeOpacity();

	/** The type and its settings, without those the line above shows. bOpacityAbove: MakeOpacity is in that line. */
	void AddRows(IDetailChildrenBuilder& Builder, const TFunction<bool()>& IsShown, bool bOpacityAbove);

private:
	explicit FPrismPaintRows(const TSharedRef<IPropertyHandle>& InFill);

	void Attach();
	/** Unset while the selected objects have different types. */
	TOptional<EPrismFillType> GetType() const;
	bool IsGradient() const;
	FText GetGradientName() const;
	TSharedRef<SWidget> MakeImage() const;

	TSharedRef<IPropertyHandle> Fill;
	TSharedPtr<IPropertyHandle> Type;
	TSharedPtr<IPropertyHandle> Color;
	TSharedPtr<IPropertyHandle> Opacity;
	TSharedPtr<FPrismGradientEditSession> Session;
};
