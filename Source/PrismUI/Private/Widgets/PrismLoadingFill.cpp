#include "Widgets/PrismLoadingFill.h"

#include "Slate/SPrismLoadingFill.h"
#include "Slate/SPrismShape.h"
#include "Widgets/PrismShapeBase.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismLoadingFill::UPrismLoadingFill(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

TSharedRef<SWidget> UPrismLoadingFill::RebuildWidget()
{
	MyFill = SNew(SPrismLoadingFill);
	return MyFill.ToSharedRef();
}

void UPrismLoadingFill::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (!MyFill.IsValid())
	{
		return;
	}
	MyFill->SetProgress(Progress);
	ApplyLook();
	MyFill->SetShapeSource(ShapeSource.IsValid() ? ShapeSource->GetSlateShape() : nullptr);
}

void UPrismLoadingFill::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyFill.Reset();
}

void UPrismLoadingFill::SetProgress(float InProgress)
{
	Progress = FMath::Clamp(InProgress, 0.f, 1.f);
	if (MyFill.IsValid())
	{
		MyFill->SetProgress(Progress);
	}
}

void UPrismLoadingFill::SetLookOverride(const TOptional<FLinearColor>& InColor, float InOpacity)
{
	ColorOverride = InColor;
	OpacityOverride = InOpacity;
	ApplyLook();
}

void UPrismLoadingFill::ClearLookOverride()
{
	ColorOverride.Reset();
	OpacityOverride.Reset();
	ApplyLook();
}

void UPrismLoadingFill::ApplyLook()
{
	if (MyFill.IsValid())
	{
		MyFill->SetColor(ColorOverride);
		MyFill->SetOpacity(OpacityOverride.Get(Opacity));
	}
}

void UPrismLoadingFill::SetShapeSource(UPrismShapeBase* InShape)
{
	ShapeSource = InShape;
	if (MyFill.IsValid())
	{
		MyFill->SetShapeSource(InShape ? InShape->GetSlateShape() : nullptr);
	}
}

#if WITH_EDITOR
const FText UPrismLoadingFill::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
