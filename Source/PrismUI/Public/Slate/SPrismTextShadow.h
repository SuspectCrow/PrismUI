#pragma once

#include "CoreMinimal.h"
#include "Internationalization/Text.h"
#include "PixelFormat.h"
#include "Styles/PrismTextStyle.h"
#include "UObject/GCObject.h"
#include "Widgets/Text/STextBlock.h"

class FSlateDrawBuffer;
class FWidgetRenderer;
class SVirtualWindow;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UTextureRenderTarget2D;

/** How a text's shadows are drawn. */
namespace PrismTextShadow
{
	/**
	 * The material a shadow's mask (a one-channel texture of the letters) is drawn with: white, the mask as its opacity,
	 * or its inverse for an inner shadow. Plugin content, built by Tools/Python/prism_create_text_materials.py; the
	 * editor module adds it to every cook.
	 */
	inline const TCHAR* const MaskMaterialPath = TEXT("/PrismUI/Materials/M_PrismTextShadow.M_PrismTextShadow");

	/**
	 * The font material of a text's inner shadow layer: it draws the letters with the colours of a texture that holds
	 * the text's inner shadows, so they are cut to the letters exactly. Built and cooked as the mask material is.
	 */
	inline const TCHAR* const InnerMaterialPath = TEXT("/PrismUI/Materials/M_PrismTextInnerShadow.M_PrismTextInnerShadow");

	/** Largest blur, in Slate units. The mask's margin and the blur's cost grow with it. */
	inline constexpr float MaxBlur = 64.f;

	/** Largest spread, in Slate units. The mask's margin and the number of copies of the letters grow with it. */
	inline constexpr float MaxSpread = 64.f;

	/** Largest length of a long shadow, in Slate units. */
	inline constexpr float MaxLength = 256.f;

	/** Largest side of a mask texture, in pixels. A larger text draws its soft shadows hard. */
	inline constexpr int32 MaxMaskSize = 4096;

	/** Mask textures are allocated in steps of this many pixels, so a text that changes a little reuses its texture. */
	inline constexpr int32 MaskSizeStep = 32;

	/** The lowest Text Shadow Resolution (Project Settings > Plugins > Prism UI). */
	inline constexpr float MinResolution = 0.05f;

	/** A mask is never so coarse that its blur spans fewer of its pixels than this: the pixels would show. */
	inline constexpr float MinMaskSigmaPixels = 1.5f;

	/**
	 * A spread is drawn as copies of the letters on at most this many rings around them (863 copies with the letters'
	 * own); a larger spread spaces its rings further apart.
	 */
	inline constexpr int32 MaxSpreadRings = 16;

	/** A long shadow is drawn as at most this many copies of the letters; a longer one spaces them further apart. */
	inline constexpr int32 MaxLongCopies = 512;

	/** Textures of masks that fell out of use a text keeps for its next new mask (a blur being animated, say). */
	inline constexpr int32 MaxSpareMasks = 2;

	/** Pixels the texture of the inner shadows keeps around the letters' box, so sampling at its edge stays inside. */
	inline constexpr int32 InnerMarginPixels = 2;

	/**
	 * Blur is a radius, as in Figma and CSS: the Gaussian's standard deviation is half of it. In pixels, at this scale
	 * (Slate units to pixels).
	 */
	inline float GetBlurSigma(float Blur, float Scale) { return 0.5f * FMath::Min(Blur, MaxBlur) * Scale; }

	/** Space around the letters in a mask, in its pixels, wide enough for the spread and for the blur to fade out. */
	PRISMUI_API int32 GetMaskMargin(float Blur, float Spread, float PixelsPerUnit);

	/**
	 * The space a mask keeps around the letters' box on each side, in its pixels: left and top in OutMin, right and
	 * bottom in OutMax. A long shadow adds its length on the sides it stretches to; ExtraUnits is added on every side
	 * (an inner shadow's offset, which the mask must cover).
	 */
	PRISMUI_API void GetMaskMargins(const FPrismResolvedTextShadow& Shape, float ExtraUnits, float PixelsPerUnit, FIntPoint& OutMin, FIntPoint& OutMax);

	/** The Text Shadow Resolution in effect: the console variable Prism.TextShadow.Resolution if set, else the setting. */
	PRISMUI_API float GetResolutionSetting();

	/**
	 * The share of the screen's pixels a mask is drawn at: the setting, but never so low that the blur spans fewer than
	 * MinMaskSigmaPixels of the mask's pixels. Hard shadows (no blur) are always drawn at full resolution.
	 */
	PRISMUI_API float GetMaskResolution(float Blur, float Scale, float Setting);

	/**
	 * Where the copies of the letters go that make a spread, in pixels: rings filling a disc of the spread's radius, the
	 * letters' own place first. Together the copies grow the letters by the radius. The rings are a pixel apart, or as
	 * far apart as the blur that follows smooths out (its deviation, in pixels), so a blurred spread needs fewer.
	 */
	PRISMUI_API void MakeSpreadOffsets(float SpreadPixels, float BlurSigmaPixels, TArray<FVector2f>& OutOffsets);

	/** The direction a long shadow at this angle stretches in: 0 degrees up, 90 right, 180 down, as in CSS. */
	PRISMUI_API FVector2f GetLongDirection(float AngleDegrees);

	/**
	 * Where the copies of the letters go that make a long shadow, in pixels, the furthest first, and how bright each is
	 * (1 at the letters, 1 - Fade at the far end). Copies are a pixel apart, or as far apart as the blur smooths out,
	 * and at most MaxLongCopies. Drawn opaque in that order, the nearest copy over a pixel sets its brightness.
	 */
	PRISMUI_API void MakeLongOffsets(float LengthPixels, float AngleDegrees, float Fade, float BlurSigmaPixels, TArray<FVector2f>& OutOffsets, TArray<float>& OutLevels);

	/**
	 * The font a shadow is drawn with: the text's font without its materials. The outline keeps its size, so the
	 * letters are laid out as the text's, but it shows only when the font asks for outlined shadows (Apply Outline to
	 * Drop Shadows), in white so it takes the shadow's colour; otherwise it is transparent.
	 */
	PRISMUI_API FSlateFontInfo MakeShadowFont(const FSlateFontInfo& TextFont);

	/**
	 * The font of the inner shadow layer: the text's letters (an outline keeps its size but is never drawn) with the
	 * inner shadow material, which colours them with the text's inner shadows.
	 */
	PRISMUI_API FSlateFontInfo MakeInnerShadowFont(const FSlateFontInfo& TextFont, UMaterialInterface* InnerMaterial);

	/**
	 * A text block for the inner shadow layer, above the text: it draws the letters again with MakeInnerShadowFont. It
	 * takes no input and is hidden from screen readers. Its owner keeps its text and layout the same as the text's.
	 */
	PRISMUI_API TSharedRef<STextBlock> MakeInnerShadowLayer(bool bSimpleTextMode);

	/** Loads the shadow materials once and keeps them, so the first soft shadow does not wait for a load. */
	void LoadMaterials();

	/** Lets the materials go again (module shutdown). */
	void ReleaseMaterials();

	/** The loaded mask material; loaded now if LoadMaterials has not run (a commandlet). Null when it is missing. */
	PRISMUI_API UMaterialInterface* GetMaskMaterial();

	/** The loaded inner shadow material; loaded now if LoadMaterials has not run. Null when it is missing. */
	PRISMUI_API UMaterialInterface* GetInnerMaterial();
}

/**
 * Draws a text's shadows: the same text, font and layout as the text block above it, in each shadow's colour.
 *
 * Drop and long shadows are painted here, under the text. A hard drop shadow (no blur, no spread) paints the letters
 * again, moved. The others are drawn from a mask: the letters painted white into a texture of their own (spread: many
 * times over a disc; long: many times along a line) and blurred there by Slate's blur (the one Background Blur uses).
 *
 * Inner shadows are painted above the text by a second text block (PrismTextShadow::MakeInnerShadowLayer), whose
 * letters are drawn with a material that reads a texture this widget keeps up to date: every inner shadow's mask,
 * inverted, moved and coloured, in one picture. Drawn on the letters, it is cut to them exactly.
 *
 * A mask is made again only when what it shows changes (the text, its font or layout, the widget's size or scale, the
 * shadow's shape, the resolution setting), so a steady text costs one textured quad per soft shadow. Shadows of one
 * kind with the same shape share a mask.
 *
 * It is a text block of its own because the text above it may be drawn with a material, which must not reach the
 * shadows. Its owner keeps its text and layout settings the same as the text's. It takes no input and is hidden from
 * screen readers, so the text is read and hit once.
 */
class PRISMUI_API SPrismTextShadow : public STextBlock, public FGCObject
{
public:
	SLATE_BEGIN_ARGS(SPrismTextShadow)
		: _SimpleTextMode(false)
	{
	}
		/** The same as the text's: Simple Text Mode skips the layout for one-line text. */
		SLATE_ARGUMENT(bool, SimpleTextMode)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SPrismTextShadow() override;

	/** The shadows to draw, the first on top. */
	void SetShadows(TConstArrayView<FPrismResolvedTextShadow> InShadows);

	const TArray<FPrismResolvedTextShadow>& GetShadows() const { return Shadows; }

	/**
	 * A layout setting the masks cannot see for themselves changed (justification, wrapping, line height): the masks
	 * are made again at the next paint. Text, font, margin, transform and size changes are seen without it.
	 */
	void InvalidateMasks();

	/** How many drop and long shadows are painted here. */
	int32 GetNumPasses() const { return Passes.Num(); }

	/** A drop or long shadow as it is painted (blur and spread clamped), in paint order: the lowest first. False past the end. */
	bool GetPass(int32 Index, FPrismResolvedTextShadow& OutPass) const;

	/** How many inner shadows the inner shadow layer draws. */
	int32 GetNumInnerPasses() const { return InnerPasses.Num(); }

	/**
	 * The inner shadow layer's font material, made with the first inner shadow and kept after; null before. Its owner
	 * gives it to the layer's font (MakeInnerShadowFont) and shows the layer only while there are inner shadows.
	 */
	UMaterialInstanceDynamic* GetInnerShadowMaterial() const;

	/** How many masks the shadows need: one per kind and shape; hard drop shadows need none. */
	int32 GetNumMasks() const { return Masks.Num(); }

	/** How many times a mask has been made, over the widget's life. For tests and profiling. */
	int32 GetNumMaskDraws() const { return NumMaskDraws; }

	/** How many times the texture of the inner shadows has been made, over the widget's life. For tests and profiling. */
	int32 GetNumInnerDraws() const { return NumInnerDraws; }

	/** The size of a mask's texture in pixels, 0 before it is first drawn. For tests and profiling. */
	FIntPoint GetMaskTextureSize(int32 MaskIndex) const;

	/** A mask's texture, null before it is first drawn. For tests and profiling. */
	const UTextureRenderTarget2D* GetMaskTexture(int32 MaskIndex) const;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	//~ FGCObject
	virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
	virtual FString GetReferencerName() const override;

private:
	struct FPass
	{
		FPrismResolvedTextShadow Shadow;
		/** The mask a soft shadow is drawn from; INDEX_NONE for a hard drop shadow. */
		int32 MaskIndex;
	};

	/** What a mask was made from: when any of it changes, it is made again. */
	struct FMaskKey
	{
		FVector2f LocalSize = FVector2f::ZeroVector;
		float Scale = 0.f;
		float Resolution = 0.f;
		FTextSnapshot Text;
		FSlateFontInfo Font;
		ETextTransformPolicy Transform = ETextTransformPolicy::None;
		FVector2f EngineShadowOffset = FVector2f::ZeroVector;
		FMargin Margin;
		uint32 LayoutRevision = 0;
	};

	/** A texture and the material instance that draws it, kept together so they can be reused. */
	struct FMaskResources
	{
		TObjectPtr<UTextureRenderTarget2D> Texture;
		TObjectPtr<UMaterialInstanceDynamic> Material;
	};

	struct FMask
	{
		/** The shadow's kind, blur, spread, angle, length and fade; its offset and colour are left at zero. */
		FPrismResolvedTextShadow Shape;
		/** Inner masks: the largest offset of the shadows that use it, which the mask must cover on every side. */
		float ExtraMargin = 0.f;
		FMaskResources Resources;
		FSlateBrush Brush;
		/** Pixels between the texture's corner and the letters' box (left, top), and past it (right, bottom). */
		FIntPoint MarginMin = FIntPoint::ZeroValue;
		FIntPoint MarginMax = FIntPoint::ZeroValue;
		/** The texture's pixels per Slate unit: the widget's scale times the resolution it was drawn at. */
		float PixelsPerUnit = 1.f;
		FMaskKey Key;
		bool bReady = false;
	};

	/** The texture the inner shadow layer's letters read, and what it was last made from. */
	struct FInnerShadows
	{
		TObjectPtr<UTextureRenderTarget2D> Texture;
		TObjectPtr<UMaterialInstanceDynamic> Material;
		FVector2f LocalSize = FVector2f::ZeroVector;
		float Scale = 0.f;
		/** Bumped when an inner mask is drawn or the inner shadows change; the texture is made again when it differs. */
		uint32 Revision = 1;
		uint32 DrawnRevision = 0;
		/** The mapping from screen pixels to the texture last given to the material, so it is set only when it moves. */
		FVector4f Origin = FVector4f::Zero();
		FVector4f PerPixel = FVector4f::Zero();
	};

	enum class EMaskProblem : uint8
	{
		None,
		TooLarge,
		NotGameThread,
		NoMaterial,
		NoRenderer
	};

	/** Makes the mask again if what it shows changed. False when it cannot be drawn (too large, nothing to draw on). */
	bool UpdateMask(FMask& Mask, const FPaintArgs& Args, const FGeometry& AllottedGeometry) const;
	bool IsMaskCurrent(const FMask& Mask, const FGeometry& AllottedGeometry, float Resolution) const;
	void DrawMask(FMask& Mask, const FPaintArgs& Args, const FGeometry& AllottedGeometry) const;
	EMaskProblem EnsureMaskResources(FMask& Mask, const FIntPoint& Size) const;
	void ReportMaskProblem(EMaskProblem Problem, const FIntPoint& Size) const;

	/** Makes the inner shadows' texture again when one of their masks or the widget changed, and keeps the mapping current. */
	void UpdateInnerShadows(const FPaintArgs& Args, const FGeometry& AllottedGeometry) const;
	void DrawInnerShadows(const FGeometry& AllottedGeometry) const;
	void UpdateInnerMapping(const FGeometry& AllottedGeometry) const;
	/** Makes the inner layer's material and a first, transparent texture, so the layer never reads a missing one. */
	void EnsureInnerResources();

	/** Resizes a texture to hold Size, in steps, so a text that changes a little keeps its texture. */
	static void FitTexture(UTextureRenderTarget2D& Texture, const FIntPoint& Size);
	static UTextureRenderTarget2D* MakeTexture(const FIntPoint& Size, EPixelFormat Format);

	/** Draws what was added to a draw buffer of the mask renderer into a texture. */
	void SubmitDraw(FSlateDrawBuffer& DrawBuffer, UTextureRenderTarget2D& Target) const;

	TArray<FPrismResolvedTextShadow> Shadows;
	/** Worked out when the shadows change, so painting allocates nothing. */
	TArray<FPass> Passes;
	TArray<FPass> InnerPasses;
	/** Painting makes them, so they change during a const paint. */
	mutable TArray<FMask> Masks;
	/** Textures of masks no shadow uses any more, kept for the next new mask. */
	TArray<FMaskResources> SpareMasks;
	mutable FInnerShadows Inner;
	uint32 LayoutRevision = 0;
	mutable int32 NumMaskDraws = 0;
	mutable int32 NumInnerDraws = 0;
	/** Draws the masks; made with the first soft shadow and released through the render thread. */
	mutable FWidgetRenderer* MaskRenderer = nullptr;
	mutable TSharedPtr<SVirtualWindow> MaskWindow;
	/** Scratch lists for drawing a mask, kept so painting does not allocate. */
	mutable TArray<FVector2f> CopyOffsets;
	mutable TArray<float> CopyLevels;
	mutable bool bReportedMaskProblem = false;
};
