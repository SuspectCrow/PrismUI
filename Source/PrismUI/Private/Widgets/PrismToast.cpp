#include "Widgets/PrismToast.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/PrismTheme.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismProgressBar.h"
#include "Widgets/PrismRichText.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismToastPrivate
{
	void SetShown(UWidget* Widget, bool bShown)
	{
		if (Widget)
		{
			Widget->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}

	bool IsShown(const UWidget* Widget)
	{
		return Widget && Widget->GetVisibility() != ESlateVisibility::Collapsed;
	}

	void SetSlotPadding(UWidget* Widget, const FMargin& Padding)
	{
		UPanelSlot* PanelSlot = Widget ? Widget->Slot : nullptr;
		if (UVerticalBoxSlot* Vertical = Cast<UVerticalBoxSlot>(PanelSlot))
		{
			Vertical->SetPadding(Padding);
		}
		else if (UHorizontalBoxSlot* Horizontal = Cast<UHorizontalBoxSlot>(PanelSlot))
		{
			Horizontal->SetPadding(Padding);
		}
	}
}

UPrismToast::UPrismToast(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetVisibilityInternal(ESlateVisibility::HitTestInvisible);
}

bool UPrismToast::Initialize()
{
	if (PrismNativeTree::CreateIfNative(*this))
	{
		BuildDefaultWidgetTree();
	}
	return Super::Initialize();
}

void UPrismToast::BuildDefaultWidgetTree()
{
	// The look (ApplyLook) gives these parts their appearance and spacing.
	Panel = WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("Panel"));
	WidgetTree->RootWidget = Panel;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Panel->SetContent(Column);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	Column->AddChildToVerticalBox(Row);

	Strip = WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("Strip"));
	Row->AddChildToHorizontalBox(Strip);

	Icon = WidgetTree->ConstructWidget<UPrismIcon>(UPrismIcon::StaticClass(), TEXT("Icon"));
	Row->AddChildToHorizontalBox(Icon)->SetVerticalAlignment(VAlign_Center);

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Texts"));
	UHorizontalBoxSlot* TextsSlot = Row->AddChildToHorizontalBox(Texts);
	TextsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TextsSlot->SetVerticalAlignment(VAlign_Center);

	TitleText = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("TitleText"));
	TitleText->SetAutoWrapText(true);
	Texts->AddChildToVerticalBox(TitleText);

	BodyText = WidgetTree->ConstructWidget<UPrismRichText>(UPrismRichText::StaticClass(), TEXT("BodyText"));
	BodyText->SetAutoWrapText(true);
	Texts->AddChildToVerticalBox(BodyText);

	TimeBar = WidgetTree->ConstructWidget<UPrismProgressBar>(UPrismProgressBar::StaticClass(), TEXT("TimeBar"));
	Column->AddChildToVerticalBox(TimeBar);
}

TSharedRef<SWidget> UPrismToast::RebuildWidget()
{
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	ThemeBinding.Bind(this);
	ApplyNotification();
	return Result;
}

void UPrismToast::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyLook();
}

void UPrismToast::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

void UPrismToast::SetStyle(UPrismToastStyle* InStyle)
{
	Style = InStyle;
	ApplyLook();
}

void UPrismToast::SetLook(const FPrismToastLook& InLook)
{
	Look = InLook;
	ApplyLook();
}

const FPrismToastLook& UPrismToast::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

void UPrismToast::SetNotification(const FPrismNotification& InNotification)
{
	Notification = InNotification;
	ApplyNotification();
	if (!IsDesignTime())
	{
		OnNotificationChanged(Notification);
	}
}

void UPrismToast::ApplyNotification()
{
	using namespace PrismToastPrivate;
	FText Title = Notification.Title;
	FText Body = Notification.Body;
	if (IsDesignTime() && Title.IsEmpty() && Body.IsEmpty())
	{
		// Something to design with.
		Title = INVTEXT("Title");
		Body = INVTEXT("What the notification says.");
	}
	if (TitleText)
	{
		TitleText->SetText(Title);
		SetShown(TitleText, !Title.IsEmpty());
	}
	if (BodyText)
	{
		BodyText->SetText(Body);
		SetShown(BodyText, !Body.IsEmpty());
	}
	ApplyLook();
}

void UPrismToast::SetTimeLeftShare(float Share)
{
	const bool bBarChanges = (Share < 0.f) != (TimeLeftShare < 0.f);
	TimeLeftShare = Share;
	if (bBarChanges)
	{
		ApplyLook();
	}
	else if (TimeBar)
	{
		// It moves a little every frame already.
		TimeBar->SetPercent(FMath::Max(Share, 0.f), /*bAnimate*/ false);
	}
}

void UPrismToast::ApplyLook()
{
	using namespace PrismToastPrivate;
	const FPrismToastLook& Effective = GetEffectiveLook();
	const FPrismToastKindLook& Kind = Effective.GetKind(Notification.Kind);
	const FPrismCornerRadius Pill(FName(TEXT("Radius.Full")));

	if (Panel)
	{
		Panel->SetAppearance(Effective.Panel);
		Panel->SetContentPadding(Effective.PanelPadding, Effective.PanelPaddingTokens);
		FPrismSizeConstraints Size = Panel->GetSizeConstraints();
		Size.bOverrideWidth = Effective.PanelWidth > 0.f;
		Size.Width = Effective.PanelWidth;
		Panel->SetSizeConstraints(Size);
	}
	if (Strip)
	{
		Strip->SetAppearance(FPrismShapeAppearance::MakeSolid(Kind.Color, Pill));
		FPrismSizeConstraints Size = Strip->GetSizeConstraints();
		Size.bOverrideWidth = true;
		Size.Width = Effective.StripWidth;
		Strip->SetSizeConstraints(Size);
		SetShown(Strip, Effective.StripWidth > 0.f);
		SetSlotPadding(Strip, FMargin(0.f, 0.f, Effective.ColumnSpacing, 0.f));
	}
	if (Icon)
	{
		const FName IconName = Notification.Icon.IsNone() ? Kind.Icon : Notification.Icon;
		Icon->SetIcon(IconName);
		Icon->SetSize(Effective.IconSize);
		Icon->SetUseContentColor(false);
		Icon->SetColor(Kind.Color);
		SetShown(Icon, !IconName.IsNone());
		SetSlotPadding(Icon, FMargin(0.f, 0.f, Effective.ColumnSpacing, 0.f));
	}
	if (TitleText)
	{
		TitleText->SetTypography(Effective.TitleTypography);
	}
	if (BodyText)
	{
		BodyText->SetTypography(Effective.BodyTypography);
		SetSlotPadding(BodyText, FMargin(0.f, IsShown(TitleText) ? Effective.TitleSpacing : 0.f, 0.f, 0.f));
	}
	if (TimeBar)
	{
		FPrismProgressBarLook Bar = TimeBar->GetEffectiveLook();
		Bar.Track = FPrismShapeAppearance::MakeSolid(Effective.TimeBarTrack, Pill);
		Bar.Fill = FPrismShapeAppearance::MakeSolid(Kind.Color, Pill);
		Bar.Thickness = FPrismScalar(Effective.TimeBarThickness);
		TimeBar->SetLook(Bar);
		TimeBar->SetPercent(FMath::Max(TimeLeftShare, 0.f), /*bAnimate*/ false);
		SetShown(TimeBar, Effective.TimeBarThickness > 0.f && TimeLeftShare >= 0.f);
		SetSlotPadding(TimeBar, FMargin(0.f, Effective.TimeBarSpacing, 0.f, 0.f));
	}
}

FPrismResolvedTransition UPrismToast::StartMotion(bool bIn, const FVector2D& Direction, bool bAnimate)
{
	Motion = FPrismResolvedTransition();
	if (bAnimate)
	{
		GetEffectiveLook().Transition.Resolve(FPrismThemeRegistry::ResolveTheme(this), Motion);
	}
	if (bIn)
	{
		MotionProgress = 0.f;
	}
	bMotionIn = bIn;
	MotionDirection = Direction;
	MotionStartProgress = MotionProgress;
	MotionElapsed = 0.f;
	AdvanceMotion(0.f);
	return Motion;
}

bool UPrismToast::AdvanceMotion(float DeltaSeconds)
{
	MotionElapsed += DeltaSeconds;
	const float Target = bMotionIn ? 1.f : 0.f;
	const bool bDone = Motion.IsFinished(MotionElapsed);
	const float NewProgress = bDone ? Target : FMath::Lerp(MotionStartProgress, Target, Motion.Evaluate(MotionElapsed));
	if (NewProgress != MotionProgress || MotionElapsed == 0.f)
	{
		MotionProgress = NewProgress;
		ApplyMotionProgress();
	}
	return bDone;
}

void UPrismToast::ApplyMotionProgress()
{
	SetRenderOpacity(MotionProgress);
	SetRenderTranslation(MotionDirection * (GetEffectiveLook().SlideDistance * (1.f - MotionProgress)));
}

#undef LOCTEXT_NAMESPACE
