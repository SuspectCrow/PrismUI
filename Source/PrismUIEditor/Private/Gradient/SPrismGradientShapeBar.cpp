#include "Gradient/SPrismGradientShapeBar.h"

#include "DetailLayoutBuilder.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Layout/PrismNumberBox.h"
#include "Layout/PrismRowParts.h"
#include "PrismEditorStyle.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientShapeBarPrivate
{
	constexpr float TypeWidth = 104.f;
	constexpr float AngleWidth = 64.f;
	constexpr float Gap = 6.f;
	constexpr float QuarterTurn = 90.f;
	constexpr float FullTurn = 360.f;

	FText GetTypeName(EPrismGradientType Type)
	{
		switch (Type)
		{
		case EPrismGradientType::Radial:
			return LOCTEXT("Radial", "Radial");
		case EPrismGradientType::Angular:
			return LOCTEXT("Angular", "Angular");
		default:
			return LOCTEXT("Linear", "Linear");
		}
	}

	FText GetTypeTip(EPrismGradientType Type)
	{
		switch (Type)
		{
		case EPrismGradientType::Radial:
			return LOCTEXT("RadialTip", "From the centre outward.");
		case EPrismGradientType::Angular:
			return LOCTEXT("AngularTip", "Once around the centre, clockwise.");
		default:
			return LOCTEXT("LinearTip", "Along a line.");
		}
	}
}

void SPrismGradientShapeBar::Construct(const FArguments&, const TSharedRef<FPrismGradientEditSession>& InSession)
{
	using namespace PrismGradientShapeBarPrivate;
	View = InSession->GetView();
	const auto ShowShape = [this](bool bAngle)
	{
		return TAttribute<EVisibility>::CreateSPLambda(this, [this, bAngle]() { return GetShape().IsSet() && (!bAngle || HasAngle()) ? EVisibility::Visible : EVisibility::Collapsed; });
	};

	ChildSlot
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.f, 0.f, Gap, 0.f)
		[
			SNew(SBox)
			.WidthOverride(TypeWidth)
			.Visibility(ShowShape(false))
			[
				SNew(SComboButton)
				.ToolTipText(LOCTEXT("TypeTip", "How the gradient runs over the shape"))
				.OnGetMenuContent(this, &SPrismGradientShapeBar::MakeTypeMenu)
				.ButtonContent()
				[
					SNew(STextBlock)
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.Text_Lambda([this]()
					{
						const TOptional<FPrismGradientShape> Shape = GetShape();
						return Shape.IsSet() ? GetTypeName(Shape->Type) : FText::GetEmpty();
					})
				]
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(AngleWidth)
			.Visibility(ShowShape(true))
			[
				MakeAngle()
			]
		]
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.IsEnabled_Lambda([this]()
			{
				const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
				return Session.IsValid() && Session->CanEdit();
			})
			[
				PrismRowParts::MakeIconButton(PrismEditorStyle::GetBrush(PrismEditorStyle::Reverse),
					LOCTEXT("ReverseTip", "Turns the gradient round: its end colour comes first"), [this]() { Reverse(); })
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(Gap, 0.f, 0.f, 0.f)
		[
			SNew(SBox)
			.Visibility(ShowShape(true))
			[
				PrismRowParts::MakeIconButton(PrismEditorStyle::GetBrush(PrismEditorStyle::Rotate),
					LOCTEXT("RotateTip", "Turns the gradient by 90 degrees, clockwise"), [this]() { Rotate(); })
			]
		]
	];
}

TOptional<FPrismGradientShape> SPrismGradientShapeBar::GetShape() const
{
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	return Session.IsValid() ? Session->GetShape() : TOptional<FPrismGradientShape>();
}

bool SPrismGradientShapeBar::HasAngle() const
{
	const TOptional<FPrismGradientShape> Shape = GetShape();
	return Shape.IsSet() && Shape->Type != EPrismGradientType::Radial;
}

TSharedRef<SWidget> SPrismGradientShapeBar::MakeTypeMenu()
{
	using namespace PrismGradientShapeBarPrivate;
	FMenuBuilder Menu(true, nullptr);
	for (const EPrismGradientType Type : { EPrismGradientType::Linear, EPrismGradientType::Radial, EPrismGradientType::Angular })
	{
		Menu.AddMenuEntry(GetTypeName(Type), GetTypeTip(Type), FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([View = View, Type]()
		{
			if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
			{
				Session->SetShape(LOCTEXT("SetType", "Change Gradient Type"), [Type](FPrismGradientShape& Shape) { Shape.Type = Type; });
			}
		})));
	}
	return Menu.MakeWidget();
}

TSharedRef<SWidget> SPrismGradientShapeBar::MakeAngle()
{
	const FText Description = LOCTEXT("SetAngle", "Change Gradient Angle");
	FPrismNumberBoxArgs Args;
	Args.Tooltip = LOCTEXT("AngleTip", "The direction, as in CSS: 0 runs up, 90 to the right, 180 down. An angular gradient starts there.");
	Args.Trail = SNew(STextBlock).Font(IDetailLayoutBuilder::GetDetailFont()).ColorAndOpacity(FSlateColor::UseSubduedForeground()).Text(INVTEXT("\u00B0"));
	Args.Value = TAttribute<TOptional<float>>::CreateSPLambda(this, [this]()
	{
		const TOptional<FPrismGradientShape> Shape = GetShape();
		return Shape.IsSet() ? Shape->Angle : TOptional<float>();
	});
	Args.Begin = [View = View, Description]()
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->BeginDrag(Description);
		}
	};
	Args.End = [View = View]()
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->EndDrag();
		}
	};
	Args.Set = [View = View, Description](float Angle)
	{
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->SetShape(Description, [Angle](FPrismGradientShape& Shape) { Shape.Angle = Angle; });
		}
	};
	return PrismNumberBox::Make(MoveTemp(Args));
}

void SPrismGradientShapeBar::Reverse()
{
	if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
	{
		Session->Edit(LOCTEXT("Reverse", "Reverse Gradient"), [](FPrismGradientEdit& Gradient)
		{
			PrismGradientStopEdits::Reverse(Gradient.Stops);
			// The same stops stay selected.
			for (int32& Index : Gradient.Selected)
			{
				Index = Gradient.Stops.Num() - 1 - Index;
			}
		});
	}
}

void SPrismGradientShapeBar::Rotate()
{
	if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
	{
		Session->SetShape(LOCTEXT("Rotate", "Rotate Gradient"), [](FPrismGradientShape& Shape)
		{
			using namespace PrismGradientShapeBarPrivate;
			Shape.Angle = FMath::Fmod(FMath::Fmod(Shape.Angle + QuarterTurn, FullTurn) + FullTurn, FullTurn);
		});
	}
}

#undef LOCTEXT_NAMESPACE
