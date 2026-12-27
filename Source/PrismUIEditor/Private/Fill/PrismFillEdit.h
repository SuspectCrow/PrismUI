#pragma once

#include "CoreMinimal.h"
#include "Fill/PrismFillTab.h"

class FPrismDragEdit;
class FPrismGradientEditSession;
class FPrismTokenField;
class IPropertyHandle;
class UMaterialInterface;
struct FPrismFill;
struct FPrismGradientView;

/**
 * A fill, or the paint of a stroke, as the fill window edits it: its kind, colour and image. The gradient is its session's.
 * Every change is one undo step and goes through the property handles, as in the Details panel.
 */
class FPrismFillEdit
{
public:
	/** Null for a gradient that is not a fill's: a preset's or a text's. */
	static TSharedPtr<FPrismFillEdit> Make(const FPrismGradientEditSession& Session);
	~FPrismFillEdit();
	UE_NONCOPYABLE(FPrismFillEdit)

	/** The open tab: the fill's kind, or the one asked for that has no image yet. */
	EPrismFillTab GetTab() const;
	/** An image or a material can only be drawn once there is one: until then the tab is open and the fill stays as it is. */
	void SetTab(EPrismFillTab Tab);
	/** A stroke draws an image as its plain tint, so its paint does not offer one. */
	bool HasTab(EPrismFillTab Tab) const;

	/** The first of the edited fills, until the next change. */
	const FPrismFill* GetFill() const;

	/** The colour on screen: the token's or the one typed by hand. Unset while there are several. */
	TOptional<FLinearColor> GetColor() const;
	/** Takes the place of the token. A drag of the colour is between BeginColor and EndColor. */
	void SetColor(const FLinearColor& NewColor);
	void BeginColor();
	void EndColor();
	TSharedRef<FPrismTokenField> GetColorField() const { return ColorField.ToSharedRef(); }
	TSharedRef<IPropertyHandle> GetColorValue() const { return ColorValue.ToSharedRef(); }
	TSharedRef<IPropertyHandle> GetColorOpacity() const { return ColorOpacity.ToSharedRef(); }

	UObject* GetImage() const;
	UMaterialInterface* GetMaterial() const;
	/**
	 * Draws a texture or a material. The Image Size becomes the texture's own; a first material is laid out so that it
	 * shows: one of Prism's noises as tiles, any other over the whole shape.
	 */
	void SetImage(UObject* NewImage);
	/** A change of the material's own settings shows outside the edited asset too. */
	bool IsMaterialShared() const;
	/** Draws this fill with a new instance of its material, beside the edited asset and not saved. Making it is not undone. Null when it cannot be made. */
	UMaterialInterface* MakeOwnCopy();
	FVector2D GetImageSize() const;
	void SetImageSize(const FVector2D& Size);
	void BeginImageSize();
	void EndImageSize();
	TSharedRef<IPropertyHandle> GetImageFit() const { return ImageFit.ToSharedRef(); }
	TSharedRef<IPropertyHandle> GetSlice() const { return Slice.ToSharedRef(); }

	/** The size of the edited widget in the designer, or a usual one for a style asset. */
	FVector2D GetShapeSize() const;

private:
	FPrismFillEdit(const TSharedRef<IPropertyHandle>& InFill, const TSharedRef<FPrismGradientView>& InView);

	EPrismFillTab FindKind() const;

	TSharedRef<IPropertyHandle> Fill;
	TSharedRef<FPrismGradientView> View;
	TSharedPtr<IPropertyHandle> Type;
	TSharedPtr<IPropertyHandle> ColorValue;
	TSharedPtr<IPropertyHandle> ColorOpacity;
	TSharedPtr<IPropertyHandle> ImageFit;
	TSharedPtr<IPropertyHandle> Slice;
	TSharedPtr<FPrismTokenField> ColorField;
	TSharedPtr<FPrismDragEdit> ColorDrag;
	TSharedPtr<FPrismDragEdit> SizeDrag;
	bool bStroke = false;
	bool bColorDragging = false;
};
