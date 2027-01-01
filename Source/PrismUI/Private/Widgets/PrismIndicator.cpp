#include "Widgets/PrismIndicator.h"

#include "Core/PrismIcons.h"
#include "Core/PrismTheme.h"
#include "PrismUIModule.h"
#include "Slate/SPrismShape.h"
#include "Slate/SPrismToggleMark.h"
#include "Styles/PrismBuiltInStyles.h"
#include "Styles/PrismToggleStyle.h"

UPrismIndicator::UPrismIndicator(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ApplyKindDefaults();
}

void UPrismIndicator::ApplyKindDefaults()
{
	Look = PrismBuiltInStyles::GetIndicatorLook(Kind);

	const FVector2D FixedSize = PrismBuiltInStyles::GetIndicatorSize(Kind);
	Size.bOverrideWidth = true;
	Size.Width = static_cast<float>(FixedSize.X);
	Size.bOverrideHeight = true;
	Size.Height = static_cast<float>(FixedSize.Y);
}

TSharedRef<SWidget> UPrismIndicator::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	MyMark = SNew(SPrismToggleMark).Kind(Kind);
	MyShape->SetContent(MyMark.ToSharedRef());
	return Widget;
}

void UPrismIndicator::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyMark.Reset();
}

const FPrismInteractiveLook& UPrismIndicator::GetEffectiveLook() const
{
	return ToggleStyle ? ToggleStyle->Look : Super::GetEffectiveLook();
}

bool UPrismIndicator::HasOwnLook() const
{
	const FVector2D FixedSize = PrismBuiltInStyles::GetIndicatorSize(Kind);
	const bool bBuiltInSize = Size.bOverrideWidth && Size.bOverrideHeight
		&& FMath::IsNearlyEqual(Size.Width, static_cast<float>(FixedSize.X)) && FMath::IsNearlyEqual(Size.Height, static_cast<float>(FixedSize.Y));
	return Style || !bBuiltInSize || !FPrismInteractiveLook::StaticStruct()->CompareScriptStruct(&Look, &PrismBuiltInStyles::GetIndicatorLook(Kind), PPF_None);
}

void UPrismIndicator::SetToggleStyle(UPrismToggleStyle* InStyle)
{
	if (ToggleStyle != InStyle)
	{
		ToggleStyle = InStyle;
		RefreshAppearance(/*bAnimate*/ false);
	}
}

void UPrismIndicator::ApplyMarkLook()
{
	FPrismMarkLook MarkLook;
	FString Problem;
	if (ToggleStyle)
	{
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
		const auto SetIcon = [Theme, &Problem](FPrismMarkIcon& Icon, FName Name)
		{
			if (!Name.IsNone())
			{
				const PrismIcons::FResolved Resolved = PrismIcons::Resolve(*Theme, Name);
				Icon.Set(Resolved.bMissing ? nullptr : Resolved.Resource, Resolved.Aspect);
				Problem += Resolved.Problem;
			}
		};
		if (Kind == EPrismIndicatorKind::Switch)
		{
			SetIcon(MarkLook.ThumbOn, ToggleStyle->ThumbIconOn);
			SetIcon(MarkLook.ThumbOff, ToggleStyle->ThumbIconOff);
		}
		else
		{
			SetIcon(MarkLook.Mark, ToggleStyle->MarkIcon);
		}
		MarkLook.MarkSize = ToggleStyle->MarkIconSize;
		if (ToggleStyle->bSetThumbColor)
		{
			MarkLook.ThumbColor = ToggleStyle->ThumbColor.Resolve(Theme);
		}
		MarkLook.ThumbIconColor = ToggleStyle->ThumbIconColor.Resolve(Theme);
		MarkLook.ThumbIconSize = ToggleStyle->ThumbIconSize;
		MarkLook.ThumbInset = ToggleStyle->ThumbInset;
	}
	if (!Problem.IsEmpty() && Problem != ReportedProblem)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Indicator] Widget=%s Style=%s %s. It is drawn without the icon."), *GetName(), *ToggleStyle->GetName(), *Problem);
	}
	ReportedProblem = Problem;
	MyMark->SetLook(MarkLook);
}

void UPrismIndicator::ApplyAppearance(bool bAnimate)
{
	Super::ApplyAppearance(bAnimate);

	if (!bAnimate)
	{
		// Only another state animates: the size and the icons do not depend on it.
		FPrismSizeConstraints Constraints = Size;
		if (ToggleStyle)
		{
			Constraints.bOverrideWidth = Constraints.bOverrideHeight = true;
			Constraints.Width = static_cast<float>(ToggleStyle->Size.X);
			Constraints.Height = static_cast<float>(ToggleStyle->Size.Y);
		}
		MyShape->SetSizeConstraints(Constraints);
	}
	if (MyMark.IsValid())
	{
		MyMark->SetKind(Kind);
		if (!bAnimate)
		{
			ApplyMarkLook();
		}

		// The mark moves with the same timing as the shape around it.
		FPrismResolvedTransition Transition;
		if (bAnimate)
		{
			GetEffectiveLook().Transition.Resolve(FPrismThemeRegistry::ResolveTheme(this), Transition);
		}
		MyMark->SetAmount(EnumHasAnyFlags(States, EPrismWidgetState::Selected) ? 1.f : 0.f, Transition);
	}
}

void UPrismIndicator::SetKind(EPrismIndicatorKind InKind)
{
	if (Kind != InKind)
	{
		Kind = InKind;
		ApplyKindDefaults();
		RefreshAppearance(/*bAnimate*/ false);
	}
}

#if WITH_EDITOR
void UPrismIndicator::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(UPrismIndicator, Kind))
	{
		ApplyKindDefaults();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif
