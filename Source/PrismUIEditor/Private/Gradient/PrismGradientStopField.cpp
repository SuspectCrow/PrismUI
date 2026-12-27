#include "Gradient/PrismGradientStopField.h"

#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/PrismGradientModel.h"
#include "PropertyHandle.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

TSharedPtr<FPrismGradientStopField> FPrismGradientStopField::Make(const TSharedRef<FPrismGradientView>& View, int32 Index)
{
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	const FProperty* Token = FPrismColor::StaticStruct()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(FPrismColor, Token));
	const FPrismTokenKind* Kind = Token ? PrismTokens::FindKind(*Token) : nullptr;
	return Session.IsValid() && ensure(Kind) ? MakeShared<FPrismGradientStopField>(*Kind, Session->GetStopsHandle(), View, Index).ToSharedPtr() : nullptr;
}

FPrismGradientStopField::FPrismGradientStopField(const FPrismTokenKind& InKind, const TSharedRef<IPropertyHandle>& InStops,
	const TSharedRef<FPrismGradientView>& InView, int32 InIndex)
	: FPrismTokenField(InKind, InStops)
	, View(InView)
	, Index(InIndex)
{
}

FPrismGradientStopField::~FPrismGradientStopField()
{
	// Here, not only in the base: by then PutBack is the base's.
	EndTry();
}

const FPrismGradientStop* FPrismGradientStopField::FindStop() const
{
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	return Session.IsValid() && Session->GetStops().IsValidIndex(Index) ? &Session->GetStops()[Index] : nullptr;
}

TOptional<FName> FPrismGradientStopField::GetToken() const
{
	const FPrismGradientStop* Stop = FindStop();
	return Stop ? Stop->Color.Token : NAME_None;
}

bool FPrismGradientStopField::CanEdit() const
{
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	return Session.IsValid() && Session->CanEdit();
}

void FPrismGradientStopField::WriteToken(FName InToken, uint32 Flags)
{
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	const auto Apply = [this, InToken](TArray<FPrismGradientStop>& Stops)
	{
		if (Stops.IsValidIndex(Index))
		{
			Stops[Index].Color.Token = InToken;
		}
	};
	if (!Session.IsValid())
	{
		return;
	}
	if (Flags & EPropertyValueSetFlags::NotTransactable)
	{
		TArray<FPrismGradientStop> Stops = Session->GetStops();
		Apply(Stops);
		Session->ShowStops(Stops);
	}
	else
	{
		Session->EditStops(LOCTEXT("SetToken", "Set Gradient Stop Token"), Apply);
	}
}

void FPrismGradientStopField::WriteDetached()
{
	if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
	{
		Session->EditStops(LOCTEXT("ClearToken", "Detach Gradient Stop from Token"), [this, &Session](TArray<FPrismGradientStop>& Stops)
		{
			if (Stops.IsValidIndex(Index))
			{
				FPrismColor& Color = Stops[Index].Color;
				Color = FPrismGradientModel::MakeStopColor(Session->GetModel()->ResolveBase(Color), Color.Opacity);
			}
		});
	}
}

TOptional<FLinearColor> FPrismGradientStopField::ReadColor() const
{
	const FPrismGradientStop* Stop = FindStop();
	return Stop ? Stop->Color.Value : TOptional<FLinearColor>();
}

bool FPrismGradientStopField::Remember()
{
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	StopsBefore = Session.IsValid() ? Session->GetStops() : TArray<FPrismGradientStop>();
	return !StopsBefore.IsEmpty();
}

void FPrismGradientStopField::PutBack()
{
	if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
	{
		Session->ShowStops(StopsBefore);
	}
}

#undef LOCTEXT_NAMESPACE
