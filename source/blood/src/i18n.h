//-------------------------------------------------------------------------
/*
Copyright (C) 2026 NBlood-zh contributors

This file is part of NBlood.

NBlood is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License version 2
as published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the GNU General Public License for more details.
*/
//-------------------------------------------------------------------------

// Traditional Chinese (zh-TW) text support.
//
// Strings are translated at draw time: viewDrawText()/viewGetFontInfo() pass
// every string through i18nTranslate(), which looks it up (case-insensitive,
// whole string) in zh_tw.txt. Translated strings are UTF-8; ASCII characters
// keep using the game's own font tiles, everything else is drawn with glyphs
// from zh_tw.fnt that are turned into tiles on first use and colored with the
// palette ramp of the font they stand in for.

#pragma once

#include "compat.h"

extern int32_t gLanguage; // cvar cl_language: 0 = English, 1 = Traditional Chinese

void i18nInit(void);

// True when translated text is being drawn (Chinese selected and table loaded).
bool i18nActive(void);

// Returns the translation of pString for the current language, or pString.
const char *i18nTranslate(const char *pString);

// Returns the tile for the next character of *ppString in font nFont and
// advances *ppString past it. *pYOff (16.16 pixels) is added to the draw
// position and *pScale (16.16) is the draw scale; both are only non-trivial
// for Chinese glyphs.
int i18nNextTile(int nFont, const char **ppString, int *pYOff, int *pScale);
