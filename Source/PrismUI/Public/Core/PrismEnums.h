#pragma once

#include "CoreMinimal.h"
#include "PrismEnums.generated.h"

/** How a fill or a stroke gets its colour. */
UENUM(BlueprintType)
enum class EPrismFillType : uint8
{
	Solid,
	/** Along a line through the centre. Angle 0 points up, 90 right, 180 down (the CSS convention). */
	LinearGradient,
	/** From Center outward to Radius (both normalised to the shape bounds). */
	RadialGradient,
	/** Sweeps clockwise around Center, starting at Angle (0 = up). */
	AngularGradient,
	/** A texture or material brush, clipped to the shape. */
	Image
};

/** Where a Prism Slider shows its value. */
UENUM(BlueprintType)
enum class EPrismSliderValuePosition : uint8
{
	/** No value text. */
	None,
	/** Before the slider, with room for the widest value. */
	Left,
	/** After the slider, with room for the widest value. */
	Right,
	/** Over the thumb, moving with it. On a vertical slider, beside the thumb on its right. */
	AboveThumb,
	/** On the thumb itself, moving with it. Make the thumb big enough for the text. */
	InsideThumb
};

/** The outline of a shape's corners. Corner Radius sets their size, each corner its own. */
UENUM(BlueprintType)
enum class EPrismCornerShape : uint8
{
	/** A circle's arc. */
	Round,
	/** A straight cut. The radius is how much of each side it takes. */
	Cut,
	/** An arc that eases into the sides: Figma's corner smoothing, the squircle of app icons. */
	Smooth
};

/** Where a stroke sits relative to the shape edge. Same meaning as in Figma. */
UENUM(BlueprintType)
enum class EPrismStrokeAlignment : uint8
{
	Inside,
	Center,
	Outside
};

UENUM(BlueprintType)
enum class EPrismShadowType : uint8
{
	/** Drawn outside the shape. */
	Drop,
	/** Drawn inside the shape, above its fills and below its strokes. */
	Inner
};

/** How an image fill maps to the shape bounds. */
UENUM(BlueprintType)
enum class EPrismImageFit : uint8
{
	/** Covers the whole shape, cropping what does not fit. Keeps the aspect ratio. */
	Fill,
	/** Fits inside the shape, leaving empty bands. Keeps the aspect ratio. */
	Fit,
	/** Stretches to the shape bounds. */
	Stretch,
	/** Repeats at the brush's image size. */
	Tile,
	/** Keeps the image's corners at their size and stretches what is between them: frames and panels drawn as a texture. */
	NineSlice
};

UENUM(BlueprintType)
enum class EPrismLineHeightUnit : uint8
{
	/** The font's own line height. */
	Auto,
	/** Line height in pixels, as Figma shows it. */
	Pixels,
	/** Percent of the font size (150 = one and a half lines), as Figma shows it. */
	Percent
};

UENUM(BlueprintType)
enum class EPrismLetterSpacingUnit : uint8
{
	/** Pixels at the style's font size. */
	Pixels,
	/** Percent of the font size, as Figma shows it. */
	Percent
};

/** Easing curves for interaction animations. */
UENUM(BlueprintType)
enum class EPrismEasing : uint8
{
	Linear,
	EaseIn,
	EaseOut,
	EaseInOut,
	/** Starts fast, settles slowly. A good default for hover and focus. */
	EaseOutCubic,
	EaseInOutCubic,
	/** Overshoots slightly, then settles. */
	EaseOutBack,
	/** Uses the four control values of the easing (the CSS cubic-bezier form). */
	CubicBezier
};

/** Ready-made looks of a button, built from theme tokens. A style asset replaces them. */
UENUM(BlueprintType)
enum class EPrismButtonVariant : uint8
{
	/** The main action of a screen: filled with the Primary colour. */
	Primary,
	/** A neutral filled button for ordinary actions. */
	Secondary,
	/** A border and no fill. */
	Outline,
	/** No border and no fill until hovered. For toolbars and less important actions. */
	Ghost,
	/** A destructive action: filled with the Error colour. */
	Danger,
	/** A tab: no fill, and a line under it in the Primary colour while selected. */
	Tab
};

/** The three control sizes of the theme (Control.Height.Sm, .Md and .Lg). */
UENUM(BlueprintType)
enum class EPrismControlSize : uint8
{
	Small,
	Medium,
	Large
};

/** What a progress bar is drawn as. */
UENUM(BlueprintType)
enum class EPrismProgressShape : uint8
{
	/** A straight bar. */
	Bar,
	/** A ring that fills from the top. */
	Ring
};

/** The side a progress bar fills from. A ring turns clockwise for Left To Right and Top To Bottom, the other way for the rest. */
UENUM(BlueprintType)
enum class EPrismProgressDirection : uint8
{
	LeftToRight,
	RightToLeft,
	BottomToTop,
	TopToBottom
};

/** How a layer of a Prism Layered Bar gets its range on the bar. */
UENUM(BlueprintType)
enum class EPrismBarLayerKind : uint8
{
	/** From the start of the bar to its value. Health, stamina. */
	Fill,
	/** A length taken from the end of its target layer, inward or outward. Poison eating into health, healing over time. */
	Attached,
	/** Its value, taken off the end of the bar. Caps stack in list order, and no Fill or Attached layer reaches past them. */
	Cap,
	/** Follows its target's end: when the target shrinks it waits, then catches up at its own speed. Damage just taken. */
	Trail
};

/** Where a Prism Layered Bar layer's icon sits, centred on the layer's range. On a vertical bar Above is the left side. */
UENUM(BlueprintType)
enum class EPrismBarIconPlacement : uint8
{
	Above,
	Below,
	/** On the bar itself. */
	Inside
};

/** Which way an Attached layer grows from its target's end. */
UENUM(BlueprintType)
enum class EPrismBarAttachSide : uint8
{
	/** Inside the target: the last part of it. */
	Inward,
	/** Past the target's end, up to the caps. */
	Outward
};

/** What a Prism Indicator draws to show "on". */
UENUM(BlueprintType)
enum class EPrismIndicatorKind : uint8
{
	/** A box with a check mark. */
	Check,
	/** A circle with a dot. */
	Radio,
	/** A track with a thumb that slides across. */
	Switch,
	/** A downward arrow head with no box around it, which turns to point up when on. For things that open. */
	Chevron
};

/** Where a Prism Button's icons and label stand when the button is wider than they are. */
UENUM(BlueprintType)
enum class EPrismContentAlignment : uint8
{
	Left,
	Center,
	Right
};

/** What a Prism Spinner draws. */
UENUM(BlueprintType)
enum class EPrismSpinnerKind : uint8
{
	/** An arc turning around a faint full circle. */
	Ring,
	/** Three dots that light up one after another. */
	Dots,
	/** A piece running around the outline of a rectangle or a polygon. */
	Outline,
	/** A piece running along a straight bar, from one end to the other. */
	Bar
};

/** The shape a Prism Spinner of kind Outline runs around. */
UENUM(BlueprintType)
enum class EPrismOutlineShape : uint8
{
	/** Width and height of their own, corners rounded by Corner Radius. */
	Rectangle,
	/** A regular polygon (Sides), stretched to the width and height, corners rounded by Corner Radius. */
	Polygon
};

/** The line a Prism Spinner of kind Bar runs along. */
UENUM(BlueprintType)
enum class EPrismBarShape : uint8
{
	Straight,
	/** Up and down like a wave: Wave Height and Wave Count. */
	Wave,
	/** One curve from end to end: Bend. */
	Arc
};

/** How the moving piece of a Ring, Outline or Bar spinner changes as it goes. */
UENUM(BlueprintType)
enum class EPrismArcMotion : uint8
{
	/** The piece keeps its length (Arc Length). */
	Fixed,
	/** The piece grows from Min Arc Length to Arc Length and shrinks back, its tail chasing its head. */
	Grow
};

/** How a Prism Spinner's dots move. */
UENUM(BlueprintType)
enum class EPrismDotsMotion : uint8
{
	/** Each dot jumps up and brightens in turn. */
	Bounce,
	/** Each dot grows and brightens in place, so nothing leaves its line: for dots inside text. */
	Fade
};

/** What a Prism Button shows while it is loading, on top of its look's Loading state. */
UENUM(BlueprintType)
enum class EPrismButtonBusyMode : uint8
{
	/** The label makes way for a turning ring; the button keeps its size. */
	Replace,
	/** The label stays and dots appear after it. Without room in its Min Width the button grows by them. */
	Beside,
	/** The button fills from the left as Set Loading Progress goes from 0 to 1. */
	Fill,
	/** Only the look's Loading state. */
	LookOnly
};

/** How a Prism Skeleton shows that something is on its way. */
UENUM(BlueprintType)
enum class EPrismSkeletonMotion : uint8
{
	/** A soft light sweeps across the screen; every skeleton on screen shares one sweep. */
	Shimmer,
	/** The blocks slowly brighten and dim, all together. */
	Pulse,
	/** Still blocks. */
	None
};

/** The outline of a Prism Skeleton's block. */
UENUM(BlueprintType)
enum class EPrismSkeletonShape : uint8
{
	/** A rectangle with the look's corner radius: text, buttons, pictures. */
	Rounded,
	/** Round at its ends: a circle when square, such as an avatar. */
	Circle
};

/** Where a tooltip appears. */
UENUM(BlueprintType)
enum class EPrismTooltipPlacement : uint8
{
	/** Above the widget, centred on it. */
	Top,
	Bottom,
	/** To the left of the widget, centred on it. */
	Left,
	Right,
	/** Beside the pointer, following it. A tooltip shown for keyboard or gamepad focus goes below the widget instead. */
	Cursor
};

/** How a tooltip lines up with its widget along the side it is on. */
UENUM(BlueprintType)
enum class EPrismTooltipAlignment : uint8
{
	/** The left edges line up, or the top edges for a tooltip to the left or right. */
	Start,
	/** Centred on the widget. */
	Center,
	/** The right (or bottom) edges line up. */
	End
};

/** Where a Prism Text takes its colour from. */
UENUM(BlueprintType)
enum class EPrismTextColorMode : uint8
{
	/** The colour of the text style, or Text.Primary when the style has none. */
	Theme,
	/** The colour set on the widget (a token or a fixed value). */
	Custom,
	/** The content colour of the widget it sits in: a button's label follows the button's states this way. */
	Inherit,
	/** A gradient over the whole text box (Text Gradient), every line included; its stops can be theme tokens. */
	Gradient
};

/** The shapes of a gradient that is not a shape's fill (a Prism Text's Text Gradient). The same as the fill types. */
UENUM(BlueprintType)
enum class EPrismGradientType : uint8
{
	/** Along a line through the centre. Angle 0 points up, 90 right, 180 down (the CSS convention). */
	Linear,
	/** From Center outward to Radius (both a share of the box). */
	Radial,
	/** Sweeps clockwise around Center, starting at Angle (0 = up). */
	Angular
};

/** The kinds of shadow a Prism Text draws. Shapes have their own list (EPrismShadowType), which has no Long. */
UENUM(BlueprintType)
enum class EPrismTextShadowType : uint8
{
	/** Under the letters and around them, as CSS text-shadow: a drop shadow, a glow, or with spread an outline. */
	Drop,
	/** Inside the letters, fading in from their edges (pressed or engraved text); with no offset an inner glow. */
	Inner,
	/** A flat shadow stretching from the letters in one direction, solid or fading towards its end. */
	Long
};

/** What scrolled content does at an edge that has more beyond it. */
UENUM(BlueprintType)
enum class EPrismScrollEdgeEffect : uint8
{
	/** A strip is drawn over it, by default a dark one. */
	Shadow,
	/** The content fades out, and what is behind the scroll box shows: a picture, a gradient, the game. */
	Fade
};

/** When a Prism scroll bar shows. */
UENUM(BlueprintType)
enum class EPrismScrollBarVisibility : uint8
{
	/** Always there. With nothing to scroll it shows only its track. */
	Always,
	/** Only while there is something to scroll. */
	WhenNeeded,
	/** Only while there is something to scroll, and then only after a scroll or under the pointer: it fades out after a short wait. */
	AutoHide
};

/** Where a Prism scroll bar sits relative to the content it scrolls. */
UENUM(BlueprintType)
enum class EPrismScrollBarPlacement : uint8
{
	/** Beside the content, which gets narrower to make room. */
	Beside,
	/** Over the edge of the content, which keeps its full size. */
	Overlay
};

/** Which keys a Prism Key Selector takes. */
UENUM(BlueprintType)
enum class EPrismAcceptedKeys : uint8
{
	/** Keyboard keys, mouse buttons and the mouse wheel. */
	KeyboardAndMouse UMETA(DisplayName = "Keyboard and Mouse"),
	/** Gamepad buttons, triggers and stick directions. */
	Gamepad,
	Any
};

/** What a notification is about. A Prism Toast's look gives each its colour, icon and sound. */
UENUM(BlueprintType)
enum class EPrismNotificationKind : uint8
{
	Info,
	Success,
	Warning,
	Error
};

/** Where a Prism Toast Host shows notifications, in the area it has. */
UENUM(BlueprintType)
enum class EPrismToastPlacement : uint8
{
	TopLeft,
	Top,
	TopRight,
	BottomLeft,
	Bottom,
	BottomRight
};

/** Interaction states a Prism widget can be in. Several can be active at once. */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EPrismWidgetState : uint8
{
	None = 0 UMETA(Hidden),
	Hovered = 1 << 0,
	Pressed = 1 << 1,
	Focused = 1 << 2,
	Selected = 1 << 3,
	Disabled = 1 << 4,
	Loading = 1 << 5,
	Error = 1 << 6
};
ENUM_CLASS_FLAGS(EPrismWidgetState);
