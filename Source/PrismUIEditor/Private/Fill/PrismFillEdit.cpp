#include "Fill/PrismFillEdit.h"

#include "Components/Widget.h"
#include "Core/PrismTypes.h"
#include "Editor.h"
#include "Engine/Texture.h"
#include "Fill/PrismUIMaterials.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Layout/PrismStructEdit.h"
#include "Materials/MaterialInstanceConstant.h"
#include "PropertyHandle.h"
#include "ScopedTransaction.h"
#include "Slate/SlateTextureAtlasInterface.h"
#include "Tokens/PrismDragEdit.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/PrismTokenKind.h"

#define LOCTEXT_NAMESPACE "PrismFillEdit"

namespace PrismFillEditPrivate
{
	/** One tile of a noise: small enough to repeat on a panel, large enough to see its cells. */
	const FVector2f NoiseTile(256.f, 256.f);
	const FVector2D UsualShape(280.0, 160.0);

	bool IsStruct(const TSharedPtr<IPropertyHandle>& Handle, const UScriptStruct* Struct)
	{
		const FStructProperty* Property = Handle.IsValid() && Handle->IsValidHandle() ? CastField<FStructProperty>(Handle->GetProperty()) : nullptr;
		return Property && Property->Struct == Struct;
	}

	FVector2f GetSourceSize(UObject* Image, const FVector2f& Fallback)
	{
		if (UTexture* Texture = Cast<UTexture>(Image))
		{
			Texture->BlockOnAnyAsyncBuild();
			return FVector2f(Texture->GetSurfaceWidth(), Texture->GetSurfaceHeight());
		}
		if (const ISlateTextureAtlasInterface* Atlas = Cast<ISlateTextureAtlasInterface>(Image))
		{
			return FVector2f(Atlas->GetSlateAtlasData().GetSourceDimensions());
		}
		return Fallback;
	}
}

TSharedPtr<FPrismFillEdit> FPrismFillEdit::Make(const FPrismGradientEditSession& Session)
{
	const TSharedPtr<IPropertyHandle> Fill = Session.GetStopsHandle()->GetParentHandle();
	if (!PrismFillEditPrivate::IsStruct(Fill, FPrismFill::StaticStruct()))
	{
		return nullptr;
	}
	const TSharedRef<FPrismFillEdit> Edit = MakeShareable(new FPrismFillEdit(Fill.ToSharedRef(), Session.GetView()));
	const bool bComplete = Edit->Type.IsValid() && Edit->ColorField.IsValid() && Edit->ColorOpacity.IsValid() && Edit->ImageFit.IsValid() && Edit->Slice.IsValid()
		&& Edit->SizeDrag.IsValid();
	return bComplete ? Edit.ToSharedPtr() : nullptr;
}

FPrismFillEdit::FPrismFillEdit(const TSharedRef<IPropertyHandle>& InFill, const TSharedRef<FPrismGradientView>& InView)
	: Fill(InFill)
	, View(InView)
	, Type(InFill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Type)))
	, ImageFit(InFill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, ImageFit)))
	, Slice(InFill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Slice)))
	, bStroke(PrismFillEditPrivate::IsStruct(InFill->GetParentHandle(), FPrismStroke::StaticStruct()))
{
	if (const TSharedPtr<IPropertyHandle> Color = Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Color)))
	{
		ColorValue = Color->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Value));
		ColorOpacity = Color->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Opacity));
		const TSharedPtr<IPropertyHandle> Token = Color->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismColor, Token));
		const FPrismTokenKind* Kind = Token.IsValid() ? PrismTokens::FindKind(*Token->GetProperty()) : nullptr;
		if (Kind && ColorValue.IsValid())
		{
			ColorField = MakeShared<FPrismTokenField>(*Kind, Token.ToSharedRef(), ColorValue);
			ColorDrag = MakeShared<FPrismDragEdit>(ColorValue.ToSharedRef());
		}
	}
	const TSharedPtr<IPropertyHandle> Image = Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Image));
	if (const TSharedPtr<IPropertyHandle> Size = Image.IsValid() ? Image->GetChildHandle(GET_MEMBER_NAME_CHECKED(FSlateBrush, ImageSize)) : nullptr)
	{
		SizeDrag = MakeShared<FPrismDragEdit>(Size.ToSharedRef());
	}
}

FPrismFillEdit::~FPrismFillEdit()
{
	EndColor();
}

const FPrismFill* FPrismFillEdit::GetFill() const
{
	if (!Fill->IsValidHandle())
	{
		return nullptr;
	}
	const TArray<const FPrismFill*> Fills = PrismStructEdit::Read<FPrismFill>(*Fill);
	return Fills.IsEmpty() ? nullptr : Fills[0];
}

EPrismFillTab FPrismFillEdit::FindKind() const
{
	const FPrismFill* First = GetFill();
	if (!First || First->Type == EPrismFillType::Solid)
	{
		return EPrismFillTab::Solid;
	}
	if (First->Type != EPrismFillType::Image)
	{
		return EPrismFillTab::Gradient;
	}
	return GetMaterial() ? EPrismFillTab::Material : EPrismFillTab::Image;
}

EPrismFillTab FPrismFillEdit::GetTab() const
{
	const EPrismFillTab Kind = FindKind();
	if (View->FillKind != Kind)
	{
		// Changed here, in the Details panel or by an undo: the window shows what is drawn. The page is another kind's then.
		if (View->FillKind.IsSet() && View->AskedTab != Kind)
		{
			View->Page = 0;
		}
		View->FillKind = Kind;
		View->AskedTab.Reset();
	}
	return View->AskedTab.Get(Kind);
}

bool FPrismFillEdit::HasTab(EPrismFillTab Tab) const
{
	return !bStroke || Tab == EPrismFillTab::Solid || Tab == EPrismFillTab::Gradient || FindKind() == Tab;
}

void FPrismFillEdit::SetTab(EPrismFillTab Tab)
{
	const EPrismFillTab Kind = FindKind();
	const TArray<const FPrismFill*> Fills = PrismStructEdit::Read<FPrismFill>(*Fill);
	const bool bSameType = !Fills.ContainsByPredicate([&Fills](const FPrismFill* Other) { return Other->Type != Fills[0]->Type; });
	View->AskedTab.Reset();
	View->FillKind = Kind;
	View->Page = 0;
	if (Tab == Kind && bSameType)
	{
		return;
	}
	const FScopedTransaction Transaction(LOCTEXT("SetKind", "Change Fill Type"));
	const auto SetType = [this](EPrismFillType NewType) { Type->SetValue(static_cast<uint8>(NewType)); };
	switch (Tab)
	{
	case EPrismFillTab::Solid:
		SetType(EPrismFillType::Solid);
		break;
	case EPrismFillTab::Gradient:
		SetType(EPrismFillType::LinearGradient);
		if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
		{
			Session->AddDefaultStopsIfEmpty();
		}
		break;
	default:
		// The fill keeps its image while it is a colour or a gradient: back on this tab it is drawn again.
		if (GetImage() && (GetMaterial() != nullptr) == (Tab == EPrismFillTab::Material))
		{
			SetType(EPrismFillType::Image);
		}
		else
		{
			View->AskedTab = Tab;
			// A material is picked from the second page, by its picture.
			View->Page = Tab == EPrismFillTab::Material ? 1 : 0;
		}
		break;
	}
}

TOptional<FLinearColor> FPrismFillEdit::GetColor() const
{
	if (const TOptional<FLinearColor> OfToken = ColorField->GetShownColor())
	{
		return OfToken;
	}
	FString Text;
	FLinearColor Color;
	const bool bRead = ColorField->GetToken().IsSet() && ColorValue->GetValueAsFormattedString(Text, PPF_None) == FPropertyAccess::Success && Color.InitFromString(Text);
	return bRead ? Color : TOptional<FLinearColor>();
}

void FPrismFillEdit::SetColor(const FLinearColor& NewColor)
{
	const FScopedTransaction Transaction(LOCTEXT("SetColor", "Change Fill Color"));
	if (ColorField->HasToken())
	{
		ColorField->SetToken(NAME_None);
	}
	ColorDrag->Set(NewColor.ToString());
}

void FPrismFillEdit::BeginColor()
{
	if (!bColorDragging && GEditor)
	{
		bColorDragging = true;
		GEditor->BeginTransaction(LOCTEXT("SetColor", "Change Fill Color"));
		ColorDrag->Begin();
	}
}

void FPrismFillEdit::EndColor()
{
	if (bColorDragging)
	{
		bColorDragging = false;
		ColorDrag->End();
		GEditor->EndTransaction();
	}
}

UObject* FPrismFillEdit::GetImage() const
{
	const FPrismFill* First = GetFill();
	return First ? First->Image.GetResourceObject() : nullptr;
}

UMaterialInterface* FPrismFillEdit::GetMaterial() const
{
	return Cast<UMaterialInterface>(GetImage());
}

void FPrismFillEdit::SetImage(UObject* NewImage)
{
	using namespace PrismFillEditPrivate;
	const UMaterialInterface* const NewMaterial = Cast<UMaterialInterface>(NewImage);
	const bool bNoise = NewMaterial && PrismUIMaterials::IsNoise(*NewMaterial);
	PrismStructEdit::Edit<FPrismFill>(Fill, LOCTEXT("SetImage", "Change Fill Image"), [&](FPrismFill& Value, int32)
	{
		UObject* const Old = Value.Image.GetResourceObject();
		if (NewImage)
		{
			Value.Type = EPrismFillType::Image;
		}
		if (Old == NewImage)
		{
			return;
		}
		Value.Image.SetResourceObject(NewImage);
		if (!NewMaterial)
		{
			Value.Image.ImageSize = GetSourceSize(NewImage, FVector2f(Value.Image.GetImageSize()));
		}
		else if (!Cast<UMaterialInterface>(Old))
		{
			Value.ImageFit = bNoise ? EPrismImageFit::Tile : EPrismImageFit::Stretch;
			Value.Image.ImageSize = NoiseTile;
		}
	});
}

bool FPrismFillEdit::IsMaterialShared() const
{
	const UMaterialInterface* Material = GetMaterial();
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	return Material && Session.IsValid() && PrismUIMaterials::IsShared(*Material, Session->GetAssetPackage());
}

UMaterialInterface* FPrismFillEdit::MakeOwnCopy()
{
	UMaterialInterface* Material = GetMaterial();
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	if (!Material || !Session.IsValid())
	{
		return nullptr;
	}
	FString Folder;
	FString BaseName;
	Session->GetBakeTarget(Folder, BaseName);
	UMaterialInterface* Copy = PrismUIMaterials::MakeOwnCopy(*Material, Folder, BaseName);
	if (Copy)
	{
		SetImage(Copy);
	}
	return Copy;
}

FVector2D FPrismFillEdit::GetImageSize() const
{
	const FPrismFill* First = GetFill();
	return First ? FVector2D(First->Image.GetImageSize()) : FVector2D::ZeroVector;
}

void FPrismFillEdit::SetImageSize(const FVector2D& Size)
{
	SizeDrag->Set(FString::Printf(TEXT("(X=%f,Y=%f)"), Size.X, Size.Y));
}

void FPrismFillEdit::BeginImageSize()
{
	SizeDrag->Begin();
}

void FPrismFillEdit::EndImageSize()
{
	SizeDrag->End();
}

FVector2D FPrismFillEdit::GetShapeSize() const
{
	TArray<UObject*> Objects;
	Fill->GetOuterObjects(Objects);
	const UWidget* Widget = Objects.IsEmpty() ? nullptr : Cast<UWidget>(Objects[0]);
	const FVector2D Size = Widget ? FVector2D(Widget->GetCachedGeometry().GetLocalSize()) : FVector2D::ZeroVector;
	return Size.X >= 1.0 && Size.Y >= 1.0 ? Size : PrismFillEditPrivate::UsualShape;
}

#undef LOCTEXT_NAMESPACE
