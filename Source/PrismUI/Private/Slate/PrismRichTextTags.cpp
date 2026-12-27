#include "Slate/PrismRichTextTags.h"

#include "Core/PrismIcons.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Core/PrismThemeRegistry.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Text/ITextDecorator.h"
#include "Framework/Text/SlateTextRun.h"
#include "Framework/Text/SlateWidgetRun.h"
#include "Rendering/SlateRenderer.h"
#include "Slate/SPrismIcon.h"
#include "Slate/SPrismRichTextLink.h"
#include "Styles/PrismBuiltInStyles.h"
#include "Styling/CoreStyle.h"
#include "Styling/ISlateStyle.h"
#include "Widgets/PrismRichText.h"

namespace PrismRichTextTags
{
	namespace Private
	{
		const FString Bold = TEXT("b");
		const FString Italic = TEXT("i");
		const FString ColorOnly = TEXT("c");
		const FString ColorAttribute = TEXT("color");
		const FName BoldTypeface = TEXT("Bold");
		const FName ItalicTypeface = TEXT("Italic");

		void ApplyTypeface(FResolvedTag& Result, FName Typeface, const FString& Name)
		{
			if (!HasTypeface(Result.Style.Font, Typeface))
			{
				Result.Problems.Add(FString::Printf(TEXT("Tag=%s Typeface=%s Result=UnknownTypeface"), *Name, *Typeface.ToString()));
				return;
			}
			Result.Style.SetTypefaceFontName(Typeface);
		}
	}

	bool ResolveColor(const UPrismTheme& Theme, const FString& Value, FLinearColor& OutColor, FString& OutProblem)
	{
		if (!Value.StartsWith(TEXT("#")))
		{
			if (Theme.FindColor(FName(*Value), OutColor))
			{
				return true;
			}
			OutProblem = FString::Printf(TEXT("Color=%s Result=UnknownColorToken: not a colour token of the theme, nor a hex colour (#RGB, #RRGGBB, #RRGGBBAA)"), *Value);
			return false;
		}
		// FColor::FromHex reads a digit it does not know as 0 and any other length as black: check first.
		const FString Digits = Value.RightChop(1);
		bool bHex = Digits.Len() == 3 || Digits.Len() == 6 || Digits.Len() == 8;
		for (const TCHAR Digit : Digits)
		{
			bHex &= FChar::IsHexDigit(Digit);
		}
		if (!bHex)
		{
			OutProblem = FString::Printf(TEXT("Color=%s Result=InvalidHexColor: use #RGB, #RRGGBB or #RRGGBBAA"), *Value);
			return false;
		}
		OutColor = UPrismThemeLibrary::ColorFromHex(Value);
		return true;
	}

	FResolvedTag Resolve(const UPrismTheme& Theme, const ISlateStyle* StyleSet, const FTextBlockStyle& Default, const FString& Name,
		const TMap<FString, FString>& Attributes)
	{
		using namespace Private;
		FResolvedTag Result;
		Result.Style = Default;

		FPrismResolvedTypography Typography;
		const FName TagName(*Name);
		if (Theme.ResolveTypography(TagName, Typography))
		{
			Result.Style.SetFont(Typography.Font);
			if (Typography.bHasColor)
			{
				Result.Style.SetColorAndOpacity(Typography.Color);
			}
			Result.Transform = Typography.Transform;
		}
		else if (StyleSet && StyleSet->HasWidgetStyle<FTextBlockStyle>(TagName))
		{
			Result.Style = StyleSet->GetWidgetStyle<FTextBlockStyle>(TagName);
		}
		else if (Name == Bold)
		{
			ApplyTypeface(Result, BoldTypeface, Name);
		}
		else if (Name == Italic)
		{
			ApplyTypeface(Result, ItalicTypeface, Name);
		}
		else if (Name != ColorOnly)
		{
			Result.Problems.Add(FString::Printf(TEXT("Tag=%s Result=UnknownTag: not a text style of the theme, a row of the Text Style Set, b, i or c"), *Name));
		}

		for (const TPair<FString, FString>& Attribute : Attributes)
		{
			if (Attribute.Key != ColorAttribute)
			{
				Result.Problems.Add(FString::Printf(TEXT("Tag=%s Attribute=%s Result=UnknownAttribute"), *Name, *Attribute.Key));
				continue;
			}
			FLinearColor Color;
			FString Problem;
			if (ResolveColor(Theme, Attribute.Value, Color, Problem))
			{
				Result.Style.SetColorAndOpacity(Color);
			}
			else
			{
				Result.Problems.Add(FString::Printf(TEXT("Tag=%s %s"), *Name, *Problem));
			}
		}
		return Result;
	}

	bool HasTypeface(const FSlateFontInfo& Font, FName Typeface)
	{
		const FCompositeFont* CompositeFont = Font.GetCompositeFont();
		if (!CompositeFont || CompositeFont->DefaultTypeface.Fonts.IsEmpty())
		{
			return true;
		}
		return CompositeFont->DefaultTypeface.Fonts.ContainsByPredicate([Typeface](const FTypefaceEntry& Entry) { return Entry.Name == Typeface; });
	}

	class FStyleDecorator : public ITextDecorator
	{
	public:
		explicit FStyleDecorator(const UPrismRichText& InOwner)
			: Owner(&InOwner)
		{
		}

		virtual bool Supports(const FTextRunParseResults& RunParseResult, const FString& Text) const override
		{
			// Last in the list: every tag the decorators before it did not take. Untagged text is asked too, with no
			// name: it stays with the block's default style.
			return !RunParseResult.Name.IsEmpty();
		}

		virtual TSharedRef<ISlateRun> Create(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult,
			const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style) override
		{
			FRunInfo RunInfo(RunParseResult.Name);
			for (const TPair<FString, FTextRange>& Pair : RunParseResult.MetaData)
			{
				RunInfo.MetaData.Add(Pair.Key, OriginalText.Mid(Pair.Value.BeginIndex, Pair.Value.Len()));
			}
			FString Content = OriginalText.Mid(RunParseResult.ContentRange.BeginIndex, RunParseResult.ContentRange.Len());

			FTextBlockStyle TextStyle = FTextBlockStyle::GetDefault();
			if (const UPrismRichText* Text = Owner.Get())
			{
				FResolvedTag Resolved = Resolve(*FPrismThemeRegistry::ResolveTheme(Text), Style, Text->GetPrismDefaultStyle(), RunParseResult.Name, RunInfo.MetaData);
				for (const FString& Problem : Resolved.Problems)
				{
					Text->ReportMarkupProblem(Problem);
				}
				TextStyle = MoveTemp(Resolved.Style);
				// A run's own transform: the block's applies to the whole text, so a style's has to be done here.
				if (Resolved.Transform == ETextTransformPolicy::ToUpper)
				{
					Content = FText::FromString(Content).ToUpper().ToString();
				}
				else if (Resolved.Transform == ETextTransformPolicy::ToLower)
				{
					Content = FText::FromString(Content).ToLower().ToString();
				}
			}

			FTextRange ModelRange;
			ModelRange.BeginIndex = InOutModelText->Len();
			*InOutModelText += Content;
			ModelRange.EndIndex = InOutModelText->Len();
			return FSlateTextRun::Create(RunInfo, InOutModelText, TextStyle, ModelRange);
		}

	private:
		TWeakObjectPtr<const UPrismRichText> Owner;
	};

	TSharedRef<ITextDecorator> MakeStyleDecorator(const UPrismRichText& Owner)
	{
		return MakeShared<FStyleDecorator>(Owner);
	}

	class FLinkDecorator : public ITextDecorator
	{
	public:
		explicit FLinkDecorator(UPrismRichText& InOwner)
			: Owner(&InOwner)
		{
		}

		virtual bool Supports(const FTextRunParseResults& RunParseResult, const FString& Text) const override
		{
			return RunParseResult.Name == TEXT("a");
		}

		virtual TSharedRef<ISlateRun> Create(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult,
			const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style) override
		{
			FRunInfo RunInfo(RunParseResult.Name);
			for (const TPair<FString, FTextRange>& Pair : RunParseResult.MetaData)
			{
				RunInfo.MetaData.Add(Pair.Key, OriginalText.Mid(Pair.Value.BeginIndex, Pair.Value.Len()));
			}
			const FText Content = FText::FromString(OriginalText.Mid(RunParseResult.ContentRange.BeginIndex, RunParseResult.ContentRange.Len()));

			UPrismRichText* Text = Owner.Get();
			FTextBlockStyle TextStyle = Text ? Text->GetPrismDefaultStyle() : FTextBlockStyle::GetDefault();
			FName LinkId;
			if (Text)
			{
				for (const TPair<FString, FString>& Attribute : RunInfo.MetaData)
				{
					if (Attribute.Key == TEXT("id"))
					{
						LinkId = FName(*Attribute.Value);
					}
					else
					{
						Text->ReportMarkupProblem(FString::Printf(TEXT("Tag=a Attribute=%s Result=UnknownAttribute"), *Attribute.Key));
					}
				}
				if (LinkId.IsNone())
				{
					Text->ReportMarkupProblem(TEXT("Tag=a Result=MissingId: On Link Clicked gets None"));
				}
				if (Text->GetUnderlineLinks())
				{
					TextStyle.SetUnderlineBrush(*FCoreStyle::Get().GetBrush(TEXT("DefaultTextUnderline")));
				}
			}

			const TWeakObjectPtr<UPrismRichText> WeakText = Text;
			const TSharedRef<SWidget> Link = SNew(SPrismRichTextLink)
				.Text(Content)
				.TextStyle(TextStyle)
				.Look(Text ? Text->GetLinkLook() : PrismBuiltInStyles::GetLinkLook())
				.Theme(Text ? FPrismThemeRegistry::ResolveTheme(Text) : nullptr)
				.OnClicked(FSimpleDelegate::CreateLambda([WeakText, LinkId]()
				{
					if (UPrismRichText* Clicked = WeakText.Get())
					{
						Clicked->HandleLinkClicked(LinkId);
					}
				}));

			// As the engine's inline widgets do: one zero-width space stands for the widget in the text.
			FTextRange ModelRange;
			ModelRange.BeginIndex = InOutModelText->Len();
			*InOutModelText += TEXT('​');
			ModelRange.EndIndex = InOutModelText->Len();

			// The link's text sits on the line's baseline; asked for when laid out, as the font may load later.
			const FSlateFontInfo Font = TextStyle.Font;
			const float ShadowOffsetY = FMath::Min(0.f, static_cast<float>(TextStyle.ShadowOffset.Y));
			const TAttribute<int16> Baseline = TAttribute<int16>::CreateLambda([Font, ShadowOffsetY]()
			{
				const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
				return static_cast<int16>(FontMeasure->GetBaseline(Font) - ShadowOffsetY);
			});
			return FSlateWidgetRun::Create(TextLayout, RunInfo, InOutModelText, FSlateWidgetRun::FWidgetRunInfo(Link, Baseline), ModelRange);
		}

	private:
		TWeakObjectPtr<UPrismRichText> Owner;
	};

	TSharedRef<ITextDecorator> MakeLinkDecorator(UPrismRichText& Owner)
	{
		return MakeShared<FLinkDecorator>(Owner);
	}

	FResolvedIcon ResolveIcon(const UPrismTheme& Theme, const FSlateFontInfo& Font, const TMap<FString, FString>& Attributes)
	{
		FResolvedIcon Result;
		FName Id;
		// FSlateFontInfo sizes are points at Slate's render DPI; the icon's default height is that size in pixels.
		float Height = Font.Size * static_cast<float>(FontConstants::RenderDPI) / 72.f;
		for (const TPair<FString, FString>& Attribute : Attributes)
		{
			if (Attribute.Key == TEXT("id"))
			{
				Id = FName(*Attribute.Value);
			}
			else if (Attribute.Key == TEXT("size"))
			{
				float Value = 0.f;
				const bool bNumber = LexTryParseString(Value, *Attribute.Value);
				if ((bNumber || Theme.FindNumber(FName(*Attribute.Value), Value)) && Value > 0.f)
				{
					Height = Value;
				}
				else
				{
					Result.Problems.Add(FString::Printf(TEXT("Tag=icon Size=%s Result=%s"), *Attribute.Value, bNumber ? TEXT("NotPositive") : TEXT("UnknownNumberToken")));
				}
			}
			else if (Attribute.Key == Private::ColorAttribute)
			{
				FString Problem;
				if (!ResolveColor(Theme, Attribute.Value, Result.Tint, Problem))
				{
					Result.Problems.Add(FString::Printf(TEXT("Tag=icon %s"), *Problem));
				}
			}
			else
			{
				Result.Problems.Add(FString::Printf(TEXT("Tag=icon Attribute=%s Result=UnknownAttribute"), *Attribute.Key));
			}
		}

		PrismIcons::FResolved Icon;
		if (Id.IsNone())
		{
			Icon.bMissing = true;
			Icon.Problem = TEXT("Result=MissingId: drawn as a checkerboard");
		}
		else
		{
			Icon = PrismIcons::Resolve(Theme, Id);
		}
		Result.Resource = Icon.Resource;
		Result.bMissing = Icon.bMissing;
		if (!Icon.Problem.IsEmpty())
		{
			Result.Problems.Add(FString::Printf(TEXT("Tag=icon %s"), *Icon.Problem));
		}
		// An icon still loading keeps its space, and the theme's load tells the text to lay out again when it arrives.

		if (!Result.bMissing)
		{
			Result.Size = FVector2f(Height * Icon.Aspect, Height);
		}
		return Result;
	}

	int16 GetIconBaseline(const FSlateFontInfo& Font, float Height)
	{
		// The layout puts a run's bottom -Baseline below the line's baseline. A text run of Font is MaxCharacterHeight
		// tall with its bottom -TextBaseline below; the icon takes the same centre.
		const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		const float TextBaseline = FontMeasure->GetBaseline(Font);
		const float TextHeight = FontMeasure->GetMaxCharacterHeight(Font);
		return static_cast<int16>(FMath::RoundToInt(TextBaseline + (TextHeight - Height) * 0.5f));
	}

	class FIconDecorator : public ITextDecorator
	{
	public:
		explicit FIconDecorator(const UPrismRichText& InOwner)
			: Owner(&InOwner)
		{
		}

		virtual bool Supports(const FTextRunParseResults& RunParseResult, const FString& Text) const override
		{
			return RunParseResult.Name == TEXT("icon");
		}

		virtual TSharedRef<ISlateRun> Create(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult,
			const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style) override
		{
			FRunInfo RunInfo(RunParseResult.Name);
			for (const TPair<FString, FTextRange>& Pair : RunParseResult.MetaData)
			{
				RunInfo.MetaData.Add(Pair.Key, OriginalText.Mid(Pair.Value.BeginIndex, Pair.Value.Len()));
			}

			// Tags do not nest, so an icon sits on a line of the untagged style.
			const UPrismRichText* Text = Owner.Get();
			const FSlateFontInfo Font = Text ? Text->GetPrismDefaultStyle().Font : FTextBlockStyle::GetDefault().Font;
			FResolvedIcon Icon;
			Icon.bMissing = true;
			if (Text)
			{
				Icon = ResolveIcon(*FPrismThemeRegistry::ResolveTheme(Text), Font, RunInfo.MetaData);
				for (const FString& Problem : Icon.Problems)
				{
					Text->ReportMarkupProblem(Problem);
				}
			}

			const TSharedRef<SWidget> Widget = SNew(SPrismIcon)
				.Resource(Icon.Resource)
				.Size(Icon.Size)
				.Tint(Icon.Tint)
				.bMissing(Icon.bMissing);

			// As the engine's inline widgets do: one zero-width space stands for the widget in the text.
			FTextRange ModelRange;
			ModelRange.BeginIndex = InOutModelText->Len();
			*InOutModelText += TEXT('​');
			ModelRange.EndIndex = InOutModelText->Len();

			// Asked for when laid out, as the font may load later.
			const float Height = Icon.Size.Y;
			const TAttribute<int16> Baseline = TAttribute<int16>::CreateLambda([Font, Height]() { return GetIconBaseline(Font, Height); });
			return FSlateWidgetRun::Create(TextLayout, RunInfo, InOutModelText, FSlateWidgetRun::FWidgetRunInfo(Widget, Baseline), ModelRange);
		}

	private:
		TWeakObjectPtr<const UPrismRichText> Owner;
	};

	TSharedRef<ITextDecorator> MakeIconDecorator(const UPrismRichText& Owner)
	{
		return MakeShared<FIconDecorator>(Owner);
	}
}
