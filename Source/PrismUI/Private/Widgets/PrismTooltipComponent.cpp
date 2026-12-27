#include "Widgets/PrismTooltipComponent.h"

#include "Blueprint/UserWidget.h"
#include "Components/PanelWidget.h"
#include "Components/Widget.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "Misc/DataValidation.h"

#define LOCTEXT_NAMESPACE "PrismUI"

TSharedRef<SWidget> UPrismTooltipComponent::RebuildWidgetWithContent(TSharedRef<SWidget> Content)
{
	UWidget* Host = GetOwner().Get();
	if (!Host || Host->IsDesignTime())
	{
		return Content;
	}
	if (!Presenter)
	{
		Presenter = NewObject<UPrismTooltipPresenter>(this, NAME_None, RF_Transient);
	}
	Presenter->SetSettings(Settings);
	Presenter->Attach(*Host, Content);

	Source = Content;
	Content->SetOnMouseEnter(FNoReplyPointerEventHandler::CreateUObject(this, &UPrismTooltipComponent::HandleMouseEnter));
	Content->SetOnMouseLeave(FSimpleNoReplyPointerEventHandler::CreateUObject(this, &UPrismTooltipComponent::HandleMouseLeave));
	return Content;
}

void UPrismTooltipComponent::OnConstruct()
{
	Super::OnConstruct();
	// Here and not where the Slate widget comes in: a screen that is shown again may still have its old ones.
	if (Presenter && !FocusHandle.IsValid() && FSlateApplication::IsInitialized())
	{
		// A Slate widget has no delegate of its own for focus.
		FocusHandle = FSlateApplication::Get().OnFocusChanging().AddUObject(this, &UPrismTooltipComponent::HandleFocusChanging);
	}
}

void UPrismTooltipComponent::HandleMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event)
{
	Presenter->SetHovered(true);
}

void UPrismTooltipComponent::HandleMouseLeave(const FPointerEvent& Event)
{
	Presenter->SetHovered(false);
}

void UPrismTooltipComponent::HandleFocusChanging(const FFocusEvent& Event, const FWeakWidgetPath& OldPath, const TSharedPtr<SWidget>& OldWidget, const FWidgetPath& NewPath, const TSharedPtr<SWidget>& NewWidget)
{
	const TSharedPtr<SWidget> MySource = Source.Pin();
	if (!MySource || !Presenter)
	{
		return;
	}
	// Every focus change of every player comes here: only one that touches this widget counts.
	const bool bNowWithin = NewPath.ContainsWidget(MySource.Get());
	if (bNowWithin || OldPath.ContainsWidget(MySource.Get()))
	{
		Presenter->SetFocus(bNowWithin, Event.GetCause());
	}
}

#if WITH_EDITOR
EDataValidationResult UPrismTooltipComponent::IsDataValidForOwner(const UWidget* OwnerWidget, FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValidForOwner(OwnerWidget, Context);
	const ESlateVisibility Visibility = OwnerWidget ? OwnerWidget->GetVisibility() : ESlateVisibility::Visible;
	// A panel or a user widget notices the pointer through what is inside it.
	const bool bHasInside = OwnerWidget && (OwnerWidget->IsA<UPanelWidget>() || OwnerWidget->IsA<UUserWidget>());
	if (Visibility == ESlateVisibility::HitTestInvisible || (Visibility == ESlateVisibility::SelfHitTestInvisible && !bHasInside))
	{
		Context.AddWarning(FText::Format(LOCTEXT("TooltipNeedsPointer", "{0} has a Prism Tooltip but does not notice the pointer: set its Visibility to Visible."), FText::FromString(OwnerWidget->GetName())));
	}
	return Result;
}
#endif

void UPrismTooltipComponent::OnDestruct()
{
	// The screen may be kept, to be shown again: its Slate widgets then outlive this.
	HideTooltip();
	if (FocusHandle.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnFocusChanging().Remove(FocusHandle);
	}
	FocusHandle.Reset();
	Super::OnDestruct();
}

void UPrismTooltipComponent::SetSettings(const FPrismTooltipSettings& InSettings)
{
	Settings = InSettings;
	if (Presenter)
	{
		Presenter->SetSettings(Settings);
	}
}

void UPrismTooltipComponent::SetTooltipContent(const FPrismTooltipContent& InContent)
{
	Settings.Content = InContent;
	if (Presenter)
	{
		Presenter->SetSettings(Settings);
	}
}

void UPrismTooltipComponent::ShowTooltip()
{
	if (Presenter)
	{
		Presenter->Show();
	}
}

void UPrismTooltipComponent::HideTooltip()
{
	if (Presenter)
	{
		Presenter->Hide();
	}
}

bool UPrismTooltipComponent::IsTooltipVisible() const
{
	return Presenter && Presenter->IsShown();
}

UPrismTooltipWidget* UPrismTooltipComponent::GetTooltipWidget() const
{
	return Presenter ? Presenter->GetTooltip() : nullptr;
}

#undef LOCTEXT_NAMESPACE
