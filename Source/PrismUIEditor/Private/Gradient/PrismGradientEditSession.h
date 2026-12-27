#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "EditorUndoClient.h"
#include "Fill/PrismFillTab.h"
#include "Gradient/PrismGradientStopEdits.h"

class FPrismGradientEditSession;
class FPrismGradientModel;
class IPropertyHandle;
class SPrismGradientPanel;
class SWidget;
class SWindow;
class UPrismGradientPreset;
class UPrismTheme;
class UTexture2D;
struct FPrismPaint;

/** How a gradient lies on its box: what a fill or a text gradient has beside its stops, and a preset does not. */
struct FPrismGradientShape
{
	EPrismGradientType Type = EPrismGradientType::Linear;
	float Angle = 180.f;
	FVector2D Center = FVector2D(0.5, 0.5);
	FVector2D Radius = FVector2D(0.5, 0.5);

	bool operator==(const FPrismGradientShape& Other) const = default;
};

/** What one edit can change. */
struct FPrismGradientEdit
{
	TArray<FPrismGradientStop> Stops;
	FPrismGradientShape Shape;
	/** The selected stops, ascending. An edit that adds or removes stops says which are selected after it. */
	TArray<int32> Selected;
};

/**
 * What the gradient window and the line on the shape share. It outlives the session: the Details panel makes a new one
 * for the same gradient whenever it refreshes.
 */
struct FPrismGradientView
{
	TWeakPtr<FPrismGradientEditSession> Session;
	PrismGradientStopEdits::FSelection Selection;
	/** How many stops the selection is for. */
	int32 StopCount = 0;
	/** The open page of the window. */
	int32 Page = 0;
	/** What the edited fill was when the window last looked, and the kind asked for that needs an image first. */
	TOptional<EPrismFillTab> FillKind;
	TOptional<EPrismFillTab> AskedTab;
	/** A point the line of a linear gradient runs through, as a share of the box. Only the line is drawn by it: the gradient is the same along every parallel. */
	FVector2D LineAnchor = FVector2D(0.5, 0.5);
	/** The stop the colour picker is open for, and the colour its Cancel gives back. */
	int32 Picked = INDEX_NONE;
	FPrismColor ColorBeforePicker;
};

/**
 * Edits one gradient's stops (a TArray<FPrismGradientStop> property), and the type, angle, centre and radius beside them,
 * from a Details panel: a preview row in Details, a window (SPrismGradientPanel), and a line on the shape in the designer.
 *
 * Every change goes through the property handles inside a transaction, so undo, the asset's dirty state and the UMG
 * designer's copy from the preview widget to the Blueprint work as for any other field. Several selected objects are
 * edited together only while their stops are the same; when they differ, the first one is shown and editing is off.
 *
 * With a preset property (Preset on a fill or a text gradient), a preset set there is shown instead, read only: it is
 * detached (its colours copied in) to edit them here, or edited in its own asset. A gradient token the theme has
 * (Gradient Token) comes before both, and is shown and detached in the same way. The shape stays the gradient's own.
 *
 * A fill's session opens the fill window: the gradient is one of the kinds chosen there (FPrismFillEdit has the others).
 * There is one such window. The Details panel makes new rows (and a new session) when it refreshes, for example
 * after an undo in the UMG designer, which rebuilds the preview widgets: a session for the same property takes the
 * window over, and a window nobody takes over closes.
 */
class FPrismGradientEditSession : public TSharedFromThis<FPrismGradientEditSession>, public FSelfRegisteringEditorUndoClient
{
public:
	FPrismGradientEditSession(const TSharedRef<IPropertyHandle>& InStops, const TSharedPtr<IPropertyHandle>& InBlendInSrgb,
		const TSharedPtr<IPropertyHandle>& InPreset = nullptr, const TSharedPtr<IPropertyHandle>& InGradientToken = nullptr);
	virtual ~FPrismGradientEditSession() override;

	/** Reads the property and takes the window over if it shows this property. Call once, after MakeShared. */
	void Attach();
	/** The gradient as a strip, with the preset picker beside it when there is a preset property; a click on the strip opens the window. */
	TSharedRef<SWidget> MakePreviewRow(bool bWithPreset = true);
	/** Parent: a widget of the window it opens over, when not the preview row's. */
	void OpenWindow(const TSharedPtr<SWidget>& Parent = nullptr);
	/** The session the gradient window shows, or null while it is closed. */
	static TSharedPtr<FPrismGradientEditSession> GetOpen();
	/** Reads the property again, after a change made anywhere (undo, paste, the window, the line on the shape). */
	void Refresh();

	const TArray<FPrismGradientStop>& GetStops() const;
	const TSharedRef<FPrismGradientModel>& GetModel() const { return Model; }
	const TSharedRef<FPrismGradientView>& GetView() const { return View; }
	/** The property the stops are in: a fill, a text gradient or a preset asset. */
	const TSharedRef<IPropertyHandle>& GetStopsHandle() const { return StopsHandle; }
	/** Unset for a preset asset, which has none, and while the selected objects differ. */
	const TOptional<FPrismGradientShape>& GetShape() const { return Shape; }
	bool HasMultipleValues() const { return bMultipleValues; }
	/** The stops are this gradient's own and the same on every object: neither a preset's nor several. */
	bool CanEdit() const { return !bMultipleValues && !Preset.IsValid(); }

	/** The preset every edited object uses, the theme's or one picked here, or null: none, or not the same one on all of them. */
	UPrismGradientPreset* GetPreset() const { return Preset.Get(); }
	/** The gradient token the preset comes from, or None when it was picked here. */
	FName GetThemeGradient() const { return ThemeGradient; }
	bool HasPresetProperty() const { return PresetHandle.IsValid(); }
	bool HasTokenProperty() const { return TokenHandle.IsValid(); }
	/** Draws a preset instead of the stops, one undo step. A gradient token would come before it, so that goes. */
	void UsePreset(UPrismGradientPreset* NewPreset);
	/** Draws one of the theme's gradients instead of the preset and the stops, one undo step. */
	void UseThemeGradient(FName Token);
	/** Copies the preset's stops and blend into the edited objects and clears their preset and gradient token, as one undo step. */
	void DetachPreset();
	/**
	 * Makes a preset asset of these stops and this blend (unsaved, as the Content Browser makes one) and uses it, as
	 * one undo step; making the asset itself is not undone. Null when it cannot be made.
	 */
	UPrismGradientPreset* SaveAsPreset(const FString& PackagePath, const FString& AssetName);

	/**
	 * The gradient as it is drawn: its stops (or its preset's), type, angle, centre and radius, in the edited object's
	 * theme. A preset's own stops, which have no shape, run left to right. False when there is nothing to draw.
	 */
	bool MakePaint(FPrismPaint& OutPaint) const;
	const UPrismTheme* FindTheme() const;
	/** Where a bake of this gradient goes: the edited asset's folder, or its Widget Blueprint's for a widget in the designer. */
	void GetBakeTarget(FString& OutFolder, FString& OutBaseName) const;
	/** The package of the edited asset, or of the Widget Blueprint of a widget in the designer. None for an object in no asset. */
	FName GetAssetPackage() const;
	/** Bakes the gradient as drawn into a new, unsaved Size x Size texture (T_<asset>_Gradient_<size>) beside the edited asset. */
	UTexture2D* BakeToTexture(int32 Size) const;

	/**
	 * Changes every edited object as one undo step. False when nothing changed. What cannot be edited stays as it is:
	 * the stops while a preset is drawn, the shape where there is none. Stops that moved are put in the order of their
	 * positions, and the selection follows them.
	 */
	bool Edit(const FText& Description, TFunctionRef<void(FPrismGradientEdit&)> Change);
	/** Edit for the stops alone. */
	bool EditStops(const FText& Description, TFunctionRef<void(TArray<FPrismGradientStop>&)> Change);
	/** A gradient without stops gets black to white, so a fill switched to a gradient shows one. */
	void AddDefaultStopsIfEmpty();
	/** Adds a stop in the middle of the widest gap, with the colour the gradient already has there. */
	void AddStop();
	/** For an edit: adds a stop at a position, with the colour the gradient already has there, and selects it. */
	void AddStopTo(FPrismGradientEdit& Gradient, float Position) const;
	/** Does nothing when no stop would be left. */
	void RemoveStops(const TArray<int32>& Indices);

	/** A drag is one undo step: the transaction opens when it starts and closes when it ends. The stops keep their order until then. */
	void BeginDrag(FText Description);
	/** One step of the drag. Does nothing outside a drag: a typed value comes through Edit. */
	void Drag(TFunctionRef<void(FPrismGradientEdit&)> Change);
	void DragStop(int32 Index, TFunctionRef<void(FPrismGradientStop&)> Change);
	/** A step of the drag that goes on, or else a finished change of its own: what a number box needs, which is dragged and typed into. */
	void SetStop(const FText& Description, int32 Index, TFunctionRef<void(FPrismGradientStop&)> Change);
	void SetShape(const FText& Description, TFunctionRef<void(FPrismGradientShape&)> Change);
	void EndDrag();
	bool IsDragging() const { return bDragOpen; }

	/** Shows these stops without an undo step, as a token is tried from its list. Give the old ones back the same way. */
	void ShowStops(const TArray<FPrismGradientStop>& Stops);

	/** Opens the colour picker for a stop. A picked colour takes the place of its token. */
	void PickColor(int32 Index, const TSharedRef<SWidget>& Parent);

	//~ Begin FEditorUndoClient
	virtual void PostUndo(bool bSuccess) override { Refresh(); }
	virtual void PostRedo(bool bSuccess) override { Refresh(); }
	//~ End FEditorUndoClient

private:
	enum class EWrite : uint8
	{
		/** A finished change. */
		Final,
		/** A step of a drag; a final write follows. */
		Drag,
		/** Tried: neither an undo step nor a final write. */
		Try
	};

	FPrismGradientEdit Read() const;
	TOptional<FPrismGradientShape> ReadShape() const;
	/** Puts the stops in order; the selection and the colour picker's stop follow. */
	void Settle(FPrismGradientEdit& Gradient);
	void Write(const FPrismGradientEdit& Gradient, EWrite Mode);
	/** Writes one property of every edited object, unless they all have the value and no drag of it is open. */
	template <typename ValueType>
	void WriteProperty(const TSharedPtr<IPropertyHandle>& Handle, const ValueType& Value, EWrite Mode);
	void ApplyPickedColor(const FLinearColor& Color);
	void ShowInWindow(const TSharedRef<SWindow>& Window);
	/** An edit of the preset in its own asset, or of a theme, changes what this session shows. */
	void OnObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);

	TSharedRef<IPropertyHandle> StopsHandle;
	TSharedPtr<IPropertyHandle> BlendHandle;
	TSharedPtr<IPropertyHandle> PresetHandle;
	TSharedPtr<IPropertyHandle> TokenHandle;
	/** Beside the stops, or null in a preset asset. */
	TSharedPtr<IPropertyHandle> TypeHandle;
	TSharedPtr<IPropertyHandle> AngleHandle;
	TSharedPtr<IPropertyHandle> CenterHandle;
	TSharedPtr<IPropertyHandle> RadiusHandle;
	/** Type is a fill's, which has plain colours and images too. */
	bool bFill = false;
	TWeakObjectPtr<UPrismGradientPreset> Preset;
	FName ThemeGradient;
	FDelegateHandle ObjectChangedHandle;
	TSharedRef<FPrismGradientModel> Model;
	TSharedRef<FPrismGradientView> View;
	TOptional<FPrismGradientShape> Shape;
	/** The property path and the objects' names: what a new session compares to take the window over. */
	FString Key;
	FText Title;
	TWeakPtr<SWidget> PreviewWidget;
	TWeakPtr<SPrismGradientPanel> Panel;
	bool bMultipleValues = false;
	/** This session is writing: the stops change by an edit that takes care of the selection. */
	bool bWriting = false;
	/** Properties with drag steps written and the final write still to come. */
	TSet<const IPropertyHandle*> OpenWrites;
	/** BeginDrag opened a transaction that EndDrag closes. */
	bool bDragOpen = false;
	/** The drag moved or added stops. */
	bool bDragMoved = false;
};
