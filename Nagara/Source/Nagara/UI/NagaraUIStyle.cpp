// NAGARA - menu style helpers that need config or asset loading. See NagaraUIStyle.h.

#include "NagaraUIStyle.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "UObject/SoftObjectPath.h"

namespace
{
	const TCHAR* StyleSection = TEXT("NagaraMenuStyle");

	struct FStyleCache
	{
		bool bLoaded = false;
		// rooted on load (a function-static strong pointer could outlive the object system at exit)
		TWeakObjectPtr<UObject> Font;
		TWeakObjectPtr<UTexture2D> Haze;
	};

	template <typename T>
	T* LoadOptional(const TCHAR* Key)
	{
		FString Path;
		if (GConfig && GConfig->GetString(StyleSection, Key, Path, GGameIni) && !Path.IsEmpty())
		{
			if (T* Obj = Cast<T>(FSoftObjectPath(Path).TryLoad()))
			{
				Obj->AddToRoot();
				return Obj;
			}
		}
		return nullptr;
	}

	FStyleCache& Cache()
	{
		static FStyleCache C;
		if (!C.bLoaded && GConfig)
		{
			C.bLoaded = true;
			C.Font = LoadOptional<UFont>(TEXT("MenuFont"));
			C.Haze = LoadOptional<UTexture2D>(TEXT("HazeTexture"));
		}
		return C;
	}
}

namespace NagaraUI
{
	static UTexture2D* LoadArt(const TCHAR* Name)
	{
		static TMap<FName, TWeakObjectPtr<UTexture2D>> Loaded;
		const FName Key(Name);
		if (TWeakObjectPtr<UTexture2D>* Found = Loaded.Find(Key))
		{
			return Found->Get();
		}
		UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/UI/Textures/T_UI_%s.T_UI_%s"), Name, Name));
		if (Tex) { Tex->AddToRoot(); }
		Loaded.Add(Key, Tex);
		return Tex;
	}

	FSlateBrush ArtBrush(const TCHAR* Name)
	{
		FSlateBrush B;
		if (UTexture2D* Tex = LoadArt(Name))
		{
			B.SetResourceObject(Tex);
			B.ImageSize = FVector2D(Tex->GetSizeX(), Tex->GetSizeY());
			B.DrawAs = ESlateBrushDrawType::Image;
		}
		else
		{
			B.DrawAs = ESlateBrushDrawType::NoDrawType;
		}
		return B;
	}

	FVector2D ArtSize(const TCHAR* Name)
	{
		const UTexture2D* Tex = LoadArt(Name);
		return Tex ? FVector2D(Tex->GetSizeX(), Tex->GetSizeY()) : FVector2D::ZeroVector;
	}

	FSlateFontInfo Font(float Size, bool bBold, float TextScale, int32 LetterSpacing)
	{
		const int32 Px = FMath::Max(FMath::RoundToInt(MinTextSize), FMath::RoundToInt(Size * FMath::Clamp(TextScale, 0.5f, 2.f)));
		FSlateFontInfo F;
		if (UObject* MenuFont = Cache().Font.Get())
		{
			F = FSlateFontInfo(MenuFont, Px, bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
		}
		else
		{
			F = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Px);
		}
		F.LetterSpacing = LetterSpacing;
		return F;
	}

	FSlateBrush SoftBrush(const FLinearColor& Tint)
	{
		FSlateBrush B;
		B.TintColor = FSlateColor(Tint);
		if (UTexture2D* Tex = Cache().Haze.Get())
		{
			B.SetResourceObject(Tex);
			B.DrawAs = ESlateBrushDrawType::Image;
		}
		else
		{
			// no texture: a fully rounded box (a soft-edged sprite is the TODO art)
			B.DrawAs = ESlateBrushDrawType::RoundedBox;
			B.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
		}
		return B;
	}

	FSlateBrush SolidBrush(const FLinearColor& Tint)
	{
		FSlateBrush B;
		B.TintColor = FSlateColor(Tint);
		B.DrawAs = ESlateBrushDrawType::Image; // no resource: a flat white quad tinted
		return B;
	}
}
