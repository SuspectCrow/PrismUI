#include "Layers/PrismPaintRows.h"

#include "Core/PrismTypes.h"
#include "DetailLayoutBuilder.h"
#include "Gradient/PrismGradientEditSession.h"
#include "IDetailChildrenBuilder.h"
#include "IDetailPropertyRow.h"
#include "Layout/PrismNumberBox.h"
#include "Layout/PrismRowParts.h"
#include "Layout/PrismStructEdit.h"
#include "PrismEditorStyle.h"
#include "PropertyHandle.h"
#include "Styling/SlateIconFinder.h"
#include "Tokens/PrismColorValue.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/PrismTokenKind.h"
#include "Tokens/PrismTokenParts.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismPaintRows"

namespace PrismPaintRowsPrivate
{
	constexpr float BoxHeight = 22.f;
	constexpr float IconSize = 14.f;
	constexpr float Gap = 6.f;

	TAttribute<EVisibility> ShowWhile(TFunction<bool()> Test)
	{
		return TAttribute<EVisibility>::CreateLambda([Test = MoveTemp(Test)]() { return Test() ? EVisibility::Visible : EVisibility::Collapsed; });
	}
}

TSharedPtr<FPrismPaintRows> FPrismPaintRows::Make(const TSharedRef<IPropertyHandle>& Fill)
{
	const TSharedRef<FPrismPaintRows> Rows = MakeShareable(new FPrismPaintRows(Fill));
	if (!Rows->Type.IsValid() || !Rows->Color.IsValid() || !Rows->Opacity.IsValid())
	{
		return nullptr;
	}
	Rows->Attach();
	return Rows;
}

FPrismPaintRows::FPrismPaintRows(const TSharedRef<IPropertyHandle>& InFill)
	: Fill(InFill)
	, Type(InFill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Type)))
	, Color(InFill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Color)))
	, Opacity(InFill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Opacity)))
{
}

void FPrismPaintRows::Attach()
{
	const TSharedPtr<IPropertyHandle> Stops = Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops));
	if (!Stops.IsValid())
	{
		return;
	}
	Session = MakeShared<FPrismGradientEditSession>(Stops.ToSharedRef(), Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma)),
		Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Preset)), Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, GradientToken)));
	Session->Attach();
	// Paste, reset to default and the other fields (Blend like Figma) change what the strip shows.
	const FSimpleDelegate Refresh = FSimpleDelegate::CreateSP(Session.ToSharedRef(), &FPrismGradientEditSession::Refresh);
	Fill->SetOnPropertyValueChanged(Refresh);
	Fill->SetOnChildPropertyValueChanged(Refresh);
	Type->SetOnPropertyValueChanged(FSimpleDelegate::CreateSPLambda(this, [this]()
	{
		if (IsGradient())
		{
			Session->AddDefaultStopsIfEmpty();
		}
	}));
}

TOptional<EPrismFillType> FPrismPaintRows::GetType() const
{
	uint8 Value = 0;
	return Type->GetValue(Value) == FPropertyAccess::Success ? static_cast<EPrismFillType>(Value) : TOptional<EPrismFillType>();
}

bool FPrismPaintRows::IsGradient() const
{
	const TOptional<EPrismFillType> Now = GetType();
	return Now == EPrismFillType::LinearGradient || Now == EPrismFillType::RadialGradient || Now == EPrismFillType::AngularGradient;
}

FText FPrismPaintRows::GetGradientName() const
{
	const TOptional<EPrismFillType> Now = GetType();
	if (Now == EPrismFillType::RadialGradient)
	{
		return LOCTEXT("Radial", "Radial");
	}
	const TSharedPtr<IPropertyHandle> Angle = Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Angle));
	const TOptional<float> Degrees = Angle.IsValid() ? PrismNumberBox::Read(*Angle) : TOptional<float>();
	const FText Name = Now == EPrismFillType::LinearGradient ? LOCTEXT("Linear", "Linear") : LOCTEXT("Angular", "Angular");
	return Degrees.IsSet() ? FText::Format(LOCTEXT("Degrees", "{0} {1}\u00B0"), Name, FText::AsNumber(FMath::RoundToInt(*Degrees))) : Name;
}

TSharedRef<SWidget> FPrismPaintRows::MakeImage() const
{
	using namespace PrismPaintRowsPrivate;
	const auto FindImage = [Fill = Fill]() -> UObject*
	{
		const TArray<const FPrismFill*> Fills = PrismStructEdit::Read<FPrismFill>(*Fill);
		UObject* First = Fills.IsEmpty() ? nullptr : Fills[0]->Image.GetResourceObject();
		return Fills.ContainsByPredicate([First](const FPrismFill* Other) { return Other->Image.GetResourceObject() != First; }) ? nullptr : First;
	};
	// Drawn itself: a texture and an interface material both can be, and there is no thumbnail to wait for.
	const TSharedRef<FSlateBrush> Picture = MakeShared<FSlateBrush>();
	const TSharedRef<TWeakPtr<SWidget>> Weak = MakeShared<TWeakPtr<SWidget>>();
	const TSharedRef<SWidget> Box = SNew(SBox)
		.HeightOverride(BoxHeight)
		.Cursor(EMouseCursor::Hand)
		.ToolTipText(LOCTEXT("ImageTip", "The image or material. Click to pick another and to set it up in the fill window."))
		[
			SNew(SBorder)
			.OnMouseButtonDown_Lambda([Session = Session, Weak](const FGeometry&, const FPointerEvent& Event)
			{
				if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Session.IsValid())
				{
					return FReply::Unhandled();
				}
				Session->OpenWindow(Weak->Pin());
				return FReply::Handled();
			})
			.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::Field))
			.Padding(FMargin(Gap, 0.f))
			.VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.f, 0.f, Gap, 0.f)
				[
					SNew(SImage)
					.DesiredSizeOverride(FVector2D(IconSize))
					.Image_Lambda([FindImage, Picture]() -> const FSlateBrush*
					{
						UObject* Image = FindImage();
						if (!Image)
						{
							return FSlateIconFinder::FindIconBrushForClass(UTexture2D::StaticClass());
						}
						if (Picture->GetResourceObject() != Image)
						{
							Picture->SetResourceObject(Image);
						}
						return &*Picture;
					})
				]
				+ SHorizontalBox::Slot()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					.Text_Lambda([FindImage]()
					{
						const UObject* Image = FindImage();
						return Image ? FText::FromString(Image->GetName()) : LOCTEXT("NoImage", "No image");
					})
				]
			]
		];
	*Weak = Box;
	return Box;
}

TSharedRef<SWidget> FPrismPaintRows::MakePaint()
{
	using namespace PrismPaintRowsPrivate;
	const auto MakeSolid = [Color = Color, Session = Session]() -> TSharedRef<SWidget>
	{
		const auto OpenWindow = [Session](const TSharedRef<SWidget>& Parent)
		{
			if (Session.IsValid())
			{
				Session->OpenWindow(Parent);
			}
		};
		const TSharedPtr<IPropertyHandle> Token = Color->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Token));
		const TSharedPtr<IPropertyHandle> Value = Color->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Value));
		const FPrismTokenKind* Kind = Token.IsValid() ? PrismTokens::FindKind(*Token->GetProperty()) : nullptr;
		return Kind && Value.IsValid()
			? PrismTokenParts::MakeRow(MakeShared<FPrismTokenField>(*Kind, Token.ToSharedRef(), Value), PrismColorValue::MakeColorBox(Value.ToSharedRef(), OpenWindow), nullptr, OpenWindow)
			: Color->CreatePropertyValueWidget(false);
	};
	const auto MakeStrip = [Session = Session, Weak = AsWeak()]() -> TSharedRef<SWidget>
	{
		if (!Session.IsValid())
		{
			return SNullWidget::NullWidget;
		}
		return SNew(SOverlay)
			+ SOverlay::Slot()
			[
				Session->MakePreviewRow(/*bWithPreset*/ false)
			]
			+ SOverlay::Slot()
			.VAlign(VAlign_Center)
			.Padding(Gap + Gap, 0.f)
			[
				SNew(STextBlock)
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.ColorAndOpacity(FLinearColor::White)
				.ShadowOffset(FVector2D(1.0, 1.0))
				.ShadowColorAndOpacity(FLinearColor::Black)
				.Visibility(EVisibility::HitTestInvisible)
				.Text_Lambda([Weak]()
				{
					const TSharedPtr<FPrismPaintRows> Rows = Weak.Pin();
					return Rows.IsValid() ? Rows->GetGradientName() : FText::GetEmpty();
				})
			];
	};
	return SNew(SWidgetSwitcher)
		.WidgetIndex_Lambda([this, Keep = AsShared()]()
		{
			const TOptional<EPrismFillType> Now = GetType();
			return !Now.IsSet() ? 3 : Now == EPrismFillType::Solid ? 0 : IsGradient() ? 1 : 2;
		})
		+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[SNew(SPrismLazy, MakeSolid)]
		+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[SNew(SPrismLazy, MakeStrip)]
		+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[SNew(SPrismLazy, [Keep = AsShared()]() { return Keep->MakeImage(); })]
		+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			.Text(LOCTEXT("SeveralTypes", "Different types"))
		];
}

TSharedRef<SWidget> FPrismPaintRows::MakeOpacity()
{
	const TSharedPtr<IPropertyHandle> OfColor = Color->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Opacity));
	if (!OfColor.IsValid())
	{
		return PrismColorValue::MakePercentBox(Opacity.ToSharedRef());
	}
	return SNew(SWidgetSwitcher)
		.WidgetIndex_Lambda([Keep = AsShared()]() { return Keep->GetType() == EPrismFillType::Solid ? 0 : 1; })
		+ SWidgetSwitcher::Slot()[PrismColorValue::MakePercentBox(OfColor.ToSharedRef())]
		+ SWidgetSwitcher::Slot()[PrismColorValue::MakePercentBox(Opacity.ToSharedRef())];
}

void FPrismPaintRows::AddRows(IDetailChildrenBuilder& Builder, const TFunction<bool()>& IsShown, bool bOpacityAbove)
{
	using namespace PrismPaintRowsPrivate;
	const TSharedRef<FPrismPaintRows> Keep = AsShared();
	Builder.AddProperty(Type.ToSharedRef()).Visibility(ShowWhile(IsShown));
	// A plain colour is in the line above; an image has one as its tint.
	Builder.AddProperty(Color.ToSharedRef()).Visibility(ShowWhile([IsShown, Keep]() { return IsShown() && Keep->GetType() == EPrismFillType::Image; }));
	const TSharedPtr<IPropertyHandle> OfColor = Color->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Opacity));
	if (!bOpacityAbove && OfColor.IsValid())
	{
		PrismRowParts::AddRow(Builder, OfColor.ToSharedRef(), PrismColorValue::MakePercentBox(OfColor.ToSharedRef()), LOCTEXT("ColorOpacity", "Color Opacity"))
			.Visibility(ShowWhile([IsShown, Keep]() { return IsShown() && Keep->GetType() == EPrismFillType::Solid; }));
	}
	// Each of these hides itself by the type it belongs to.
	const FName Others[] = { GET_MEMBER_NAME_CHECKED(FPrismFill, Preset), GET_MEMBER_NAME_CHECKED(FPrismFill, GradientToken), GET_MEMBER_NAME_CHECKED(FPrismFill, Angle),
		GET_MEMBER_NAME_CHECKED(FPrismFill, Center), GET_MEMBER_NAME_CHECKED(FPrismFill, Radius), GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma),
		GET_MEMBER_NAME_CHECKED(FPrismFill, Image), GET_MEMBER_NAME_CHECKED(FPrismFill, ImageFit), GET_MEMBER_NAME_CHECKED(FPrismFill, Slice) };
	for (const FName Name : Others)
	{
		if (const TSharedPtr<IPropertyHandle> Other = Fill->GetChildHandle(Name))
		{
			Builder.AddProperty(Other.ToSharedRef()).Visibility(ShowWhile(IsShown));
		}
	}
	PrismRowParts::AddRow(Builder, Opacity.ToSharedRef(), PrismColorValue::MakePercentBox(Opacity.ToSharedRef()), LOCTEXT("PaintOpacity", "Paint Opacity"))
		.Visibility(ShowWhile([IsShown, Keep, bOpacityAbove]() { return IsShown() && (!bOpacityAbove || Keep->GetType() == EPrismFillType::Solid); }));
}

#undef LOCTEXT_NAMESPACE
