#include "Customizations/SPrismCategoryHeader.h"

#include "PrismEditorStyle.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismCategoryHeader"

namespace PrismCategoryHeaderPrivate
{
	constexpr float MarkSize = 14.f;
	constexpr float LineWidth = 3.f;
	constexpr float DividerHeight = 1.f;
	const FLinearColor Tint(0.29f, 0.24f, 0.72f, 0.16f);
	const FLinearColor DividerShade(0.f, 0.f, 0.f, 0.4f);

	/**
	 * The row of the Details panel around a header. The engine gives a header's content the space after the arrow only; the
	 * row's own geometry lets it colour the rest. Without one (an engine that changed) it colours its own space.
	 */
	FGeometry FindRowGeometry(const SWidget& Header, const FGeometry& Own)
	{
		static const FName RowType(TEXT("SDetailCategoryTableRow"));
		for (TSharedPtr<SWidget> Parent = Header.GetParentWidget(); Parent.IsValid(); Parent = Parent->GetParentWidget())
		{
			if (Parent->GetType() == RowType)
			{
				return Parent->GetPaintSpaceGeometry();
			}
		}
		return Own;
	}

	void DrawBox(FSlateWindowElementList& Elements, int32 LayerId, const FPaintGeometry& Geometry, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(Elements, LayerId, Geometry, PrismEditorStyle::GetBrush(PrismEditorStyle::Solid), ESlateDrawEffect::None, Color);
	}
}

void SPrismCategoryHeader::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(4.f, 0.f, 6.f, 0.f)
		[
			SNew(SImage)
			.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::Mark))
			.DesiredSizeOverride(FVector2D(PrismCategoryHeaderPrivate::MarkSize))
			.ColorAndOpacity(PrismEditorStyle::Purple)
			.ToolTipText(LOCTEXT("MarkTip", "Settings of Prism UI"))
		]
		+ SHorizontalBox::Slot()
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(InArgs._Title)
			.TextStyle(FAppStyle::Get(), "DetailsView.CategoryTextStyle")
		]
	];
}

int32 SPrismCategoryHeader::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& Elements,
	int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const
{
	using namespace PrismCategoryHeaderPrivate;
	const FGeometry Row = FindRowGeometry(*this, Geometry);
	DrawBox(Elements, LayerId, Row.ToPaintGeometry(), Tint);
	DrawBox(Elements, LayerId + 1, Row.ToPaintGeometry(FVector2f(LineWidth, Row.GetLocalSize().Y), FSlateLayoutTransform()), PrismEditorStyle::Purple);
	return SCompoundWidget::OnPaint(Args, Geometry, CullingRect, Elements, LayerId + 1, Style, bParentEnabled);
}

void SPrismCategoryDivider::Construct(const FArguments& InArgs)
{
	using namespace PrismCategoryHeaderPrivate;
	ChildSlot
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(InArgs._Title.ToUpper())
			.TextStyle(FAppStyle::Get(), "DetailsView.CategoryTextStyle")
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
		]
		+ SHorizontalBox::Slot()
		.VAlign(VAlign_Center)
		.Padding(10.f, 0.f)
		[
			SNew(SBox)
			.HeightOverride(DividerHeight)
			[
				SNew(SImage)
				.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::Solid))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			]
		]
	];
}

int32 SPrismCategoryDivider::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& Elements,
	int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const
{
	using namespace PrismCategoryHeaderPrivate;
	DrawBox(Elements, LayerId, FindRowGeometry(*this, Geometry).ToPaintGeometry(), DividerShade);
	return SCompoundWidget::OnPaint(Args, Geometry, CullingRect, Elements, LayerId + 1, Style, bParentEnabled);
}

#undef LOCTEXT_NAMESPACE
