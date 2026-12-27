#include "Customizations/PrismRichTextDetails.h"

#include "CommonRichTextBlock.h"
#include "Components/RichTextBlock.h"
#include "Components/TextWidgetTypes.h"
#include "Customizations/PrismDetailsMark.h"
#include "Customizations/PrismEngineProperties.h"
#include "Widgets/PrismRichText.h"

namespace PrismRichTextDetailsPrivate
{
	// The engine's names; some are deprecated for direct access or private, so GET_MEMBER_NAME_CHECKED cannot be used.
	const FName OverrideDefaultStyleName(TEXT("bOverrideDefaultStyle"));
	const FName DefaultTextStyleOverrideName(TEXT("DefaultTextStyleOverride"));
	const FName DefaultTextStyleOverrideClassName(TEXT("DefaultTextStyleOverrideClass"));
	const FName TextTransformPolicyName(TEXT("TextTransformPolicy"));
	const FName LineHeightPercentageName(TEXT("LineHeightPercentage"));
}

TSharedRef<IDetailCustomization> FPrismRichTextDetails::MakeInstance()
{
	return MakeShared<FPrismRichTextDetails>();
}

void FPrismRichTextDetails::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	PrismDetailsMark::Apply(DetailBuilder);
	using namespace PrismRichTextDetailsPrivate;
	using namespace PrismEngineProperties;

	// Any other object keeps the rows, as their effect on it is unknown.
	const FInEffect DefaultStyleInEffect = [](const UObject& Object)
	{
		const UPrismRichText* Text = Cast<UPrismRichText>(&Object);
		return !Text || !Text->IsTypographyActive();
	};
	HideWhileUnused(DetailBuilder, URichTextBlock::StaticClass(), OverrideDefaultStyleName, DefaultStyleInEffect);
	HideWhileUnused(DetailBuilder, URichTextBlock::StaticClass(), DefaultTextStyleOverrideName, DefaultStyleInEffect);
	HideWhileUnused(DetailBuilder, UCommonRichTextBlock::StaticClass(), DefaultTextStyleOverrideClassName, DefaultStyleInEffect);
	HideWhileUnused(DetailBuilder, URichTextBlock::StaticClass(), TextTransformPolicyName, DefaultStyleInEffect);
	HideWhileUnused(DetailBuilder, UTextLayoutWidget::StaticClass(), LineHeightPercentageName, DefaultStyleInEffect);
}
