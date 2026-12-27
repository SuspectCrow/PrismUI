#include "Gradient/PrismGradientCustomization.h"

#include "Core/PrismTypes.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "Gradient/PrismGradientEditSession.h"
#include "IDetailChildrenBuilder.h"
#include "PropertyHandle.h"
#include "Styles/PrismTextStyle.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientCustomizationPrivate
{
	constexpr float PreviewMinWidth = 200.f;
	/** The text effects beside a text gradient, as Prism Text and Text Style name them. */
	const FName EffectsPropertyName(TEXT("Effects"));
}

TSharedRef<IPropertyTypeCustomization> FPrismGradientCustomization::MakeInstance()
{
	return MakeShared<FPrismGradientCustomization>();
}

bool FPrismGradientCustomization::HasEffectsMaterial(const UObject& Object)
{
	// Read in place: Prism Text keeps its effects protected, and this is asked on every frame the row is shown.
	const FStructProperty* Effects = FindFProperty<FStructProperty>(Object.GetClass(), PrismGradientCustomizationPrivate::EffectsPropertyName);
	if (!Effects || Effects->Struct != FPrismTextEffects::StaticStruct())
	{
		return false;
	}
	return Effects->ContainerPtrToValuePtr<FPrismTextEffects>(&Object)->Material != nullptr;
}

void FPrismGradientCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils)
{
	using namespace PrismGradientCustomizationPrivate;
	GradientHandle = StructHandle;
	const TSharedPtr<IPropertyHandle> StopsHandle = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismGradient, Stops));
	const TSharedPtr<IPropertyHandle> BlendHandle = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismGradient, bBlendLikeFigma));
	const TSharedPtr<IPropertyHandle> PresetHandle = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismGradient, Preset));
	const TSharedPtr<IPropertyHandle> TokenHandle = StructHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismGradient, GradientToken));
	if (!StopsHandle.IsValid())
	{
		HeaderRow
		.NameContent()
		[
			StructHandle->CreatePropertyNameWidget()
		];
		return;
	}

	Session = MakeShared<FPrismGradientEditSession>(StopsHandle.ToSharedRef(), BlendHandle, PresetHandle, TokenHandle);
	Session->Attach();
	// Paste, reset to default and the other fields (Blend like Figma) change what the strip shows.
	const FSimpleDelegate Refresh = FSimpleDelegate::CreateSP(Session.ToSharedRef(), &FPrismGradientEditSession::Refresh);
	StructHandle->SetOnPropertyValueChanged(Refresh);
	StructHandle->SetOnChildPropertyValueChanged(Refresh);

	// Open: the shape and its angle are what one changes next to the colours.
	HeaderRow
	.ShouldAutoExpand(true)
	.NameContent()
	[
		StructHandle->CreatePropertyNameWidget()
	]
	.ValueContent()
	.MinDesiredWidth(PreviewMinWidth)
	[
		Session->MakePreviewRow()
	];
}

void FPrismGradientCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils)
{
	ChildBuilder.AddCustomRow(LOCTEXT("EffectsNoteSearch", "Material"))
	.Visibility(TAttribute<EVisibility>::CreateSP(this, &FPrismGradientCustomization::GetEffectsNoteVisibility))
	.WholeRowContent()
	[
		SNew(STextBlock)
		.Font(IDetailLayoutBuilder::GetDetailFontItalic())
		.AutoWrapText(true)
		.Text(LOCTEXT("EffectsNote", "Effects > Material is not drawn: the gradient takes its place. Clear it, or set Color Mode to another mode to see it."))
	];

	uint32 NumChildren = 0;
	StructHandle->GetNumChildren(NumChildren);
	for (uint32 Index = 0; Index < NumChildren; ++Index)
	{
		const TSharedPtr<IPropertyHandle> Child = StructHandle->GetChildHandle(Index);
		if (!Child.IsValid())
		{
			continue;
		}
		// The stops are the strip on the row above, and the preset is picked beside it.
		const FName Name = Child->GetProperty()->GetFName();
		if (!(Session.IsValid() && (Name == GET_MEMBER_NAME_CHECKED(FPrismGradient, Stops) || Name == GET_MEMBER_NAME_CHECKED(FPrismGradient, Preset))))
		{
			ChildBuilder.AddProperty(Child.ToSharedRef());
		}
	}
}

EVisibility FPrismGradientCustomization::GetEffectsNoteVisibility() const
{
	if (!GradientHandle.IsValid() || !GradientHandle->IsValidHandle())
	{
		return EVisibility::Collapsed;
	}
	TArray<UObject*> Objects;
	GradientHandle->GetOuterObjects(Objects);
	for (const UObject* Object : Objects)
	{
		if (Object && HasEffectsMaterial(*Object))
		{
			return EVisibility::Visible;
		}
	}
	return EVisibility::Collapsed;
}

#undef LOCTEXT_NAMESPACE
