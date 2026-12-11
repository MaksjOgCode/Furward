// Copyright © 2026 Maksj.OG

/**
 * @file
 * @brief Применяет авторские настройки текста кулдауна к виджетам панели.
 */

#include "Combat/UI/CombatCooldownAppearance.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"

void FCombatCooldownTextStyle::ApplyTo(UTextBlock& Label, FSlateFontInfo DefaultFont) const
{
	if (FontOverride)
	{
		DefaultFont.FontObject = FontOverride;
		DefaultFont.TypefaceFontName = NAME_None;
	}
	DefaultFont.Size = FontSize;
	Label.SetFont(DefaultFont);
	Label.SetColorAndOpacity(FSlateColor(TextColor));
	Label.SetShadowColorAndOpacity(ShadowColor);
	Label.SetShadowOffset(ShadowOffset);
}
