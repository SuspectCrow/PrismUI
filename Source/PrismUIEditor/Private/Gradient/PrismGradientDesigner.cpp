#include "Gradient/PrismGradientDesigner.h"

#include "Core/PrismTypes.h"
#include "DesignerExtension.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/PrismGradientLine.h"
#include "Gradient/SPrismGradientLine.h"
#include "IHasDesignerExtensibility.h"
#include "IUMGDesigner.h"
#include "Modules/ModuleManager.h"
#include "PropertyHandle.h"
#include "UMGEditorModule.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"

namespace PrismGradientDesignerPrivate
{
	const FName UMGEditorName(TEXT("UMGEditor"));

	/** The property of a widget whose gradients span the whole widget, or None. */
	FName FindLookProperty(const UWidget& Widget)
	{
		// The names of protected members.
		return Widget.IsA<UPrismShape>() ? FName(TEXT("Appearance"))
			: Widget.IsA<UPrismStateShape>() ? FName(TEXT("Look"))
			: Widget.IsA<UPrismText>() ? FName(TEXT("TextGradient")) : FName();
	}

	class FExtension : public FDesignerExtension
	{
	public:
		FExtension()
		{
			ExtensionId = TEXT("PrismGradientLine");
		}

		virtual bool CanExtendSelection(const TArray<FWidgetReference>& Selection) const override
		{
			const UWidget* Widget = Selection.Num() == 1 ? Selection[0].GetPreview() : nullptr;
			return Widget && !FindLookProperty(*Widget).IsNone();
		}

		virtual void ExtendSelection(const TArray<FWidgetReference>& Selection, TArray<TSharedRef<FDesignerSurfaceElement>>& SurfaceElements) override
		{
			// Always there for such a widget: the gradient window can open later, and the designer asks only when the selection changes.
			Selected = Selection[0];
			const TSharedRef<SWidget> Line = SNew(SPrismGradientLine)
				.Session(this, &FExtension::FindSession)
				.Box(this, &FExtension::FindBox)
				.SurfaceSize(this, &FExtension::GetSurfaceSize);
			SurfaceElements.Add(MakeShared<FDesignerSurfaceElement>(Line, EExtensionLayoutLocation::RelativeFromParent,
				TAttribute<FVector2D>::CreateSP(this, &FExtension::GetOffset)));
		}

	private:
		TSharedPtr<FPrismGradientEditSession> FindSession() const
		{
			const TSharedPtr<FPrismGradientEditSession> Session = FPrismGradientEditSession::GetOpen();
			const UWidget* Widget = Selected.GetPreview();
			return Designer && Widget && Session.IsValid() && PrismGradientDesigner::IsOn(*Session, *Widget) ? Session : nullptr;
		}

		FPrismGradientBox FindBox() const
		{
			const TSharedPtr<FPrismGradientEditSession> Session = FindSession();
			FGeometry Geometry;
			if (Session.IsValid() && Designer->GetWidgetGeometry(Selected, Geometry))
			{
				return PrismGradientDesigner::MakeBox(*Session, Geometry, Designer->GetDesignerGeometry());
			}
			FPrismGradientBox Nothing;
			Nothing.Size = FVector2D::ZeroVector;
			return Nothing;
		}

		FVector2D GetSurfaceSize() const
		{
			return Designer ? FVector2D(Designer->GetDesignerGeometry().GetLocalSize()) : FVector2D::ZeroVector;
		}

		/** From the selected widget's parent, where the designer puts it, back to the corner of the designer. */
		FVector2D GetOffset() const
		{
			FGeometry Parent;
			return Designer && Designer->GetWidgetParentGeometry(Selected, Parent)
				? -FVector2D(Designer->GetDesignerGeometry().AbsoluteToLocal(Parent.LocalToAbsolute(FVector2f::ZeroVector))) : FVector2D::ZeroVector;
		}

		FWidgetReference Selected;
	};

	class FFactory : public IDesignerExtensionFactory
	{
	public:
		virtual TSharedRef<FDesignerExtension> CreateDesignerExtension() const override { return MakeShared<FExtension>(); }
	};

	TSharedPtr<FFactory> Factory;
}

void PrismGradientDesigner::Startup()
{
	using namespace PrismGradientDesignerPrivate;
	Factory = MakeShared<FFactory>();
	FModuleManager::LoadModuleChecked<IUMGEditorModule>(UMGEditorName).GetDesignerExtensibilityManager()->AddDesignerExtensionFactory(Factory.ToSharedRef());
}

void PrismGradientDesigner::Shutdown()
{
	using namespace PrismGradientDesignerPrivate;
	if (IUMGEditorModule* UMGEditor = FModuleManager::GetModulePtr<IUMGEditorModule>(UMGEditorName); UMGEditor && Factory.IsValid())
	{
		UMGEditor->GetDesignerExtensibilityManager()->RemoveDesignerExtensionFactory(Factory.ToSharedRef());
	}
	Factory.Reset();
}

bool PrismGradientDesigner::IsOn(const FPrismGradientEditSession& Session, const UWidget& Widget)
{
	const TSharedRef<IPropertyHandle>& Stops = Session.GetStopsHandle();
	if (!Session.GetShape().IsSet() || !Stops->IsValidHandle())
	{
		return false;
	}
	TArray<UObject*> Objects;
	Stops->GetOuterObjects(Objects);
	const FString Path = Stops->GeneratePathToProperty();
	const FName Look = PrismGradientDesignerPrivate::FindLookProperty(Widget);
	return Objects.Num() == 1 && Objects[0] == &Widget && !Look.IsNone() && Path.StartsWith(Look.ToString() + TEXT("."));
}

FPrismGradientBox PrismGradientDesigner::MakeBox(const FPrismGradientEditSession& Session, const FGeometry& Widget, const FGeometry& Surface)
{
	const auto ToSurface = [&](const FVector2f& Point) { return FVector2D(Surface.AbsoluteToLocal(Widget.LocalToAbsolute(Point))); };
	FMargin Padding;
	const TSharedPtr<IPropertyHandle> Fill = Session.GetStopsHandle()->GetParentHandle();
	const TSharedPtr<IPropertyHandle> Outer = Fill.IsValid() ? Fill->GetParentHandle() : nullptr;
	const auto IsStruct = [](const TSharedPtr<IPropertyHandle>& Handle, const UScriptStruct* Struct)
	{
		const FStructProperty* Property = Handle.IsValid() ? CastField<FStructProperty>(Handle->GetProperty()) : nullptr;
		return Property && Property->Struct == Struct;
	};
	// A stroke's colour is laid over the whole shape, whatever its Padding says.
	if (IsStruct(Fill, FPrismFill::StaticStruct()) && !IsStruct(Outer, FPrismStroke::StaticStruct()))
	{
		void* Data = nullptr;
		if (Fill->GetValueData(Data) == FPropertyAccess::Success && Data)
		{
			Padding = static_cast<const FPrismFill*>(Data)->Padding.Resolve(Session.FindTheme());
		}
	}
	const FVector2f Corner(Padding.Left, Padding.Top);
	FPrismGradientBox Box;
	Box.Size = FVector2D(Widget.GetLocalSize() - Corner - FVector2f(Padding.Right, Padding.Bottom));
	Box.Origin = ToSurface(Corner);
	Box.AxisX = ToSurface(Corner + FVector2f(1.f, 0.f)) - Box.Origin;
	Box.AxisY = ToSurface(Corner + FVector2f(0.f, 1.f)) - Box.Origin;
	return Box;
}
