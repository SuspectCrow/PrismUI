#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTypes.h"
#include "PrismLook.generated.h"

class UPrismTheme;
struct FPrismVisualState;

/** The look of a widget in one state: its shape, the colour of its content and a render transform. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismLook
{
	GENERATED_BODY()

	/** The background: fills, corner radii, strokes and shadows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	FPrismShapeAppearance Shape;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look", meta = (InlineEditConditionToggle))
	bool bSetContentColor = false;

	/** Colour of the text and icons inside. Prism Text widgets set to "Inherit" follow it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look", meta = (EditCondition = "bSetContentColor"))
	FPrismColor ContentColor = FPrismColor(FName(TEXT("Text.Primary")));

	/** Size multiplier around the centre. It does not change layout, so neighbours stay where they are. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look", meta = (ClampMin = "0", UIMin = "0.5", UIMax = "1.5"))
	float Scale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	FVector2D Translation = FVector2D::ZeroVector;

	/** Degrees, clockwise. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look", AdvancedDisplay)
	float Rotation = 0.f;

	void Resolve(const UPrismTheme* Theme, FPrismVisualState& OutState) const;

	/** The same, with the adjustments of the active states put on top of the shape's own Color Adjust. */
	void Resolve(const UPrismTheme* Theme, const FPrismResolvedColorAdjust& StateAdjust, FPrismVisualState& OutState) const;
};

/**
 * What one interaction state changes. Tick only what differs: everything else stays as the states below it left it.
 * "Hovered" is then usually one ticked box (the fill) instead of a second copy of the whole look.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismLookOverride
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (InlineEditConditionToggle))
	bool bOverrideFills = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (EditCondition = "bOverrideFills", HideEditConditionToggle))
	TArray<FPrismFill> Fills;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (InlineEditConditionToggle))
	bool bOverrideStrokes = false;

	/** Replaces the strokes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (EditCondition = "bOverrideStrokes", HideEditConditionToggle))
	TArray<FPrismStroke> Strokes;

	/** Strokes added on top of the ones already there. This is how a focus ring is made. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override")
	TArray<FPrismStroke> AddedStrokes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (InlineEditConditionToggle))
	bool bOverrideShadows = false;

	/** Replaces the shadow preset and the shadow list. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (EditCondition = "bOverrideShadows", HideEditConditionToggle, GetOptions = "PrismUI.PrismThemeLibrary.GetShadowTokenOptions"))
	FName ShadowPreset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (EditCondition = "bOverrideShadows", HideEditConditionToggle))
	TArray<FPrismShadow> Shadows;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (InlineEditConditionToggle))
	bool bOverrideCornerRadius = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (EditCondition = "bOverrideCornerRadius", HideEditConditionToggle))
	FPrismCornerRadius CornerRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (InlineEditConditionToggle))
	bool bOverrideOpacity = false;

	/** Opacity of the shape (not of its content). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (EditCondition = "bOverrideOpacity", HideEditConditionToggle, ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Opacity = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (InlineEditConditionToggle))
	bool bOverrideContentColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (EditCondition = "bOverrideContentColor", HideEditConditionToggle))
	FPrismColor ContentColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (InlineEditConditionToggle))
	bool bOverrideScale = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (EditCondition = "bOverrideScale", HideEditConditionToggle, ClampMin = "0", UIMin = "0.5", UIMax = "1.5"))
	float Scale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (InlineEditConditionToggle))
	bool bOverrideTranslation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (EditCondition = "bOverrideTranslation", HideEditConditionToggle))
	FVector2D Translation = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", meta = (InlineEditConditionToggle))
	bool bOverrideRotation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override", AdvancedDisplay, meta = (EditCondition = "bOverrideRotation", HideEditConditionToggle))
	float Rotation = 0.f;

	/**
	 * Changes the colours of the fills and strokes this state ends up with, for example a little lighter on hover or
	 * grey when disabled. Unlike the overrides above it does not replace what the states below set: the adjustments
	 * of every active state add up (brightness and hue add, saturation multiplies, the latest tint wins).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Override")
	FPrismColorAdjust ColorAdjust;

	/** Applies every override except Color Adjust, which only combines once its tokens are resolved. */
	void ApplyTo(FPrismLook& Look) const;
};

/**
 * The looks of an interactive widget: one resting look and what each state changes.
 *
 * States stack in a fixed order, later ones winning where they override the same thing:
 * Normal, Selected, Error, Loading, Hovered, Pressed, Focused, Disabled. A disabled widget ignores hover and press.
 * Colour adjustments are the exception: those of all active states combine.
 * Buttons, input frames, list rows, tabs, radio entries and check boxes all use this one struct.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismInteractiveLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States")
	FPrismLook Normal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States")
	FPrismLookOverride Hovered;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States")
	FPrismLookOverride Pressed;

	/** Keyboard or gamepad focus. Usually an added stroke (a focus ring), so it combines with every other state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States")
	FPrismLookOverride Focused;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States")
	FPrismLookOverride Selected;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States")
	FPrismLookOverride Disabled;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States", AdvancedDisplay)
	FPrismLookOverride Error;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "States", AdvancedDisplay)
	FPrismLookOverride Loading;

	/** How the widget moves from one state's look to the next. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion")
	FPrismTransition Transition;

	/**
	 * The look for a set of active states, before theme tokens are resolved. The states' Color Adjusts are not in it:
	 * they combine only once resolved, so use Resolve for the colours a widget shows.
	 */
	void BuildLook(EPrismWidgetState States, FPrismLook& OutLook) const;

	/** The look for a set of active states, resolved against a theme. */
	void Resolve(EPrismWidgetState States, const UPrismTheme* Theme, FPrismVisualState& OutState) const;
};
