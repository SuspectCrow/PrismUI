#include "Widgets/PrismIcon.h"

#include "Core/PrismIcons.h"
#include "Core/PrismTheme.h"
#include "PrismUIModule.h"
#include "Slate/SPrismIcon.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismIcon::UPrismIcon(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// An icon shows something; it is not something to click.
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

TSharedRef<SWidget> UPrismIcon::RebuildWidget()
{
	MyIcon = SNew(SPrismIcon);
	ThemeBinding.Bind(this);
	return MyIcon.ToSharedRef();
}

void UPrismIcon::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyIcon();
}

void UPrismIcon::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
	MyIcon.Reset();
}

void UPrismIcon::HandleThemeChanged()
{
	ApplyIcon();
}

void UPrismIcon::ApplyIcon()
{
	if (!MyIcon.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	MyIcon->SetTint(Color.Resolve(Theme), bUseContentColor);

	PrismIcons::FResolved Resolved;
	if (Asset)
	{
		Resolved = PrismIcons::ResolveAsset(Asset);
	}
	else if (!Icon.IsNone())
	{
		Resolved = PrismIcons::Resolve(*Theme, Icon);
	}
	else if (IsDesignTime())
	{
		// Something to see and select in the designer; not a mistake.
		Resolved.bMissing = true;
	}
	else
	{
		MyIcon->SetIcon(nullptr, FVector2f::ZeroVector, false);
		return;
	}

	// A missing icon keeps the size asked for: fixing the theme moves nothing around it.
	const float Height = FMath::Max(Size.Resolve(Theme), 0.f);
	MyIcon->SetIcon(Resolved.Resource, FVector2f(Height * Resolved.Aspect, Height), Resolved.bMissing);
	if (!Resolved.Problem.IsEmpty() && ReportedProblem != Resolved.Problem)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Icon] Resolve Widget=%s %s"), *GetName(), *Resolved.Problem);
	}
	ReportedProblem = Resolved.Problem;
}

void UPrismIcon::SetIcon(FName InIcon)
{
	if (Icon != InIcon)
	{
		Icon = InIcon;
		ApplyIcon();
	}
}

void UPrismIcon::SetAsset(UObject* InAsset)
{
	if (Asset != InAsset)
	{
		Asset = InAsset;
		ApplyIcon();
	}
}

void UPrismIcon::SetSize(const FPrismScalar& InSize)
{
	Size = InSize;
	ApplyIcon();
}

void UPrismIcon::SetColor(const FPrismColor& InColor)
{
	Color = InColor;
	bUseContentColor = false;
	ApplyIcon();
}

void UPrismIcon::SetUseContentColor(bool bInUseContentColor)
{
	if (bUseContentColor != bInUseContentColor)
	{
		bUseContentColor = bInUseContentColor;
		ApplyIcon();
	}
}

#if WITH_EDITOR
const FText UPrismIcon::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
