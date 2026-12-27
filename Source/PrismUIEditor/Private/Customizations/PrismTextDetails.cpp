#include "Customizations/PrismTextDetails.h"

#include "Components/TextBlock.h"
#include "Components/TextWidgetTypes.h"
#include "Customizations/PrismDetailsMark.h"
#include "Customizations/PrismEngineProperties.h"
#include "Widgets/PrismText.h"

namespace PrismTextDetailsPrivate
{
	// The engine's names; some of these members are deprecated for direct access, so GET_MEMBER_NAME_CHECKED would warn.
	const FName FontName(TEXT("Font"));
	const FName LineHeightPercentageName(TEXT("LineHeightPercentage"));
	const FName TextTransformPolicyName(TEXT("TextTransformPolicy"));
	const FName ColorAndOpacityName(TEXT("ColorAndOpacity"));
	const FName ShadowOffsetName(TEXT("ShadowOffset"));
	const FName ShadowColorAndOpacityName(TEXT("ShadowColorAndOpacity"));

	/** A rule about Prism Text; any other object keeps the row, as its effect is unknown. */
	PrismEngineProperties::FInEffect ForText(TFunction<bool(const UPrismText&)> Rule)
	{
		return [Rule = MoveTemp(Rule)](const UObject& Object)
		{
			const UPrismText* Text = Cast<UPrismText>(&Object);
			return !Text || Rule(*Text);
		};
	}
}

TSharedRef<IDetailCustomization> FPrismTextDetails::MakeInstance()
{
	return MakeShared<FPrismTextDetails>();
}

void FPrismTextDetails::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	PrismDetailsMark::Apply(DetailBuilder);
	using namespace PrismTextDetailsPrivate;
	using namespace PrismEngineProperties;

	const FInEffect FontInEffect = ForText([](const UPrismText& Text) { return !Text.IsTypographyActive(); });
	HideWhileUnused(DetailBuilder, UTextBlock::StaticClass(), FontName, FontInEffect);
	HideWhileUnused(DetailBuilder, UTextLayoutWidget::StaticClass(), LineHeightPercentageName, FontInEffect);
	HideWhileUnused(DetailBuilder, UTextBlock::StaticClass(), TextTransformPolicyName, FontInEffect);
	HideWhileUnused(DetailBuilder, UTextBlock::StaticClass(), ColorAndOpacityName, ForText([](const UPrismText& Text) { return !Text.IsColorSetByPrism(); }));

	// The engine's shadow still draws when set, so both rows show once either holds a value of its own.
	const FProperty* ShadowOffset = FindFProperty<FProperty>(UTextBlock::StaticClass(), ShadowOffsetName);
	const FProperty* ShadowColor = FindFProperty<FProperty>(UTextBlock::StaticClass(), ShadowColorAndOpacityName);
	const FInEffect ShadowInEffect = ForText([ShadowOffset, ShadowColor](const UPrismText& Text)
	{
		return (ShadowOffset && IsChangedFromPrismDefault(Text, *ShadowOffset)) || (ShadowColor && IsChangedFromPrismDefault(Text, *ShadowColor));
	});
	HideWhileUnused(DetailBuilder, UTextBlock::StaticClass(), ShadowOffsetName, ShadowInEffect, true);
	HideWhileUnused(DetailBuilder, UTextBlock::StaticClass(), ShadowColorAndOpacityName, ShadowInEffect, true);
}
