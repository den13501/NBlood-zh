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
#include <stdlib.h>
#include <string.h>

#include "compat.h"
#include "build.h"
#include "osd.h"
#include "common_game.h"

#include "i18n.h"
#include "view.h"

int32_t gLanguage = 1;

// Tiles 26000..MAXUSERTILES-1 are unused by Blood and nblood.pk3 (highest
// used tile is ~9285); Chinese glyph tiles are created there on demand.
#define kI18nFirstTile 26000

#define kI18nStringFile "zh_tw.txt"
#define kI18nGlyphFile  "zh_tw.fnt"
#define kI18nMaxKey     512
#define kI18nMaxArgs    3
#define kI18nOutBuffers 8

struct I18NSTRING
{
    const char *key;   // normalized English text (see i18nNormalize)
    const char *value; // UTF-8 translation
};

// A table entry whose English side contains %s, e.g. "Picked up %s". The
// text matched by each %s is itself translated if possible and inserted
// where the translation has %s (in order) or %1..%3 (by position).
struct I18NPATTERN
{
    int nSegs;                      // literal segments = placeholders + 1
    char *seg[kI18nMaxArgs + 1];    // normalized literal text between %s
    int segLen[kI18nMaxArgs + 1];
    char *value;
};

struct I18NGLYPH
{
    uint32_t cp;
    uint8_t w, h;
    const uint8_t *data; // column-major, 0 = transparent, 1 = ink
};

static I18NSTRING *i18nStrings;
static int i18nStringCount;
static I18NPATTERN *i18nPatterns;
static int i18nPatternCount;

static uint8_t *i18nGlyphFileData;
static I18NGLYPH *i18nGlyphs;
static int i18nGlyphCount;
static int i18nCellHeight;

static int16_t *i18nGlyphTile[kFontNum]; // 0 = not created yet, -1 = failed
static int i18nNextFreeTile = kI18nFirstTile;

static bool i18nRampReady[kFontNum];
static uint8_t i18nRamp[kFontNum][256];
static int i18nRampHeight[kFontNum];
static int i18nShadow[kFontNum]; // drop shadow color, -1 = none
static int i18nScale[kFontNum];  // glyph draw scale, 16.16

static uint8_t *i18nReadFile(const char *pzFile, int *pSize)
{
    buildvfs_kfd fp = kopen4loadfrommod(pzFile, 0);
    if (fp == buildvfs_kfd_invalid)
        return NULL;
    int nSize = kfilelength(fp);
    uint8_t *pData = (uint8_t *)Xmalloc(nSize + 1);
    if (kread(fp, pData, nSize) != nSize)
    {
        kclose(fp);
        Xfree(pData);
        return NULL;
    }
    kclose(fp);
    pData[nSize] = 0;
    *pSize = nSize;
    return pData;
}

static char *i18nTrim(char *s)
{
    while (*s == ' ' || *s == '\t')
        s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r'))
        *--e = 0;
    return s;
}

static int i18nCompareStrings(const void *a, const void *b)
{
    return strcmp(((const I18NSTRING *)a)->key, ((const I18NSTRING *)b)->key);
}

static inline bool i18nIsSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// Upper-cases ASCII, drops leading/trailing whitespace and collapses inner
// runs of whitespace to one space. pMap (optional) receives, for every
// output byte, the offset of the source byte it came from. Returns the
// output length, or -1 if it does not fit.
static int i18nNormalize(const char *pSrc, char *pOut, int *pMap)
{
    int n = 0;
    bool bSpace = false;
    for (const char *s = pSrc; *s; s++)
    {
        if (i18nIsSpace(*s))
        {
            bSpace = true;
            continue;
        }
        if (bSpace && n > 0)
        {
            if (n >= kI18nMaxKey - 2)
                return -1;
            if (pMap)
                pMap[n] = (int)(s - pSrc) - 1;
            pOut[n++] = ' ';
        }
        bSpace = false;
        if (n >= kI18nMaxKey - 1)
            return -1;
        if (pMap)
            pMap[n] = (int)(s - pSrc);
        pOut[n++] = Btoupper((uint8_t)*s);
    }
    pOut[n] = 0;
    return n;
}

static const char *i18nLookup(const char *pKey)
{
    I18NSTRING find = { pKey, NULL };
    I18NSTRING *pFound = (I18NSTRING *)bsearch(&find, i18nStrings, i18nStringCount, sizeof(I18NSTRING), i18nCompareStrings);
    return pFound ? pFound->value : NULL;
}

static bool i18nAddPattern(const char *pKey, const char *pValue)
{
    I18NPATTERN pattern = {};
    const char *s = pKey;
    bool bLiteral = false;
    for (;;)
    {
        const char *pArg = strstr(s, "%S");
        int nLen = pArg ? (int)(pArg - s) : (int)strlen(s);
        if (pattern.nSegs > kI18nMaxArgs || (pattern.nSegs > 0 && pArg && nLen == 0))
            return false; // too many or adjacent placeholders
        pattern.seg[pattern.nSegs] = (char *)Xmalloc(nLen + 1);
        memcpy(pattern.seg[pattern.nSegs], s, nLen);
        pattern.seg[pattern.nSegs][nLen] = 0;
        pattern.segLen[pattern.nSegs++] = nLen;
        bLiteral |= nLen > 0;
        if (!pArg)
            break;
        s = pArg + 2;
    }
    if (!bLiteral)
        return false;
    pattern.value = Xstrdup(pValue);
    i18nPatterns[i18nPatternCount++] = pattern;
    return true;
}

static void i18nLoadStrings(void)
{
    int nSize;
    char *pText = (char *)i18nReadFile(kI18nStringFile, &nSize);
    if (!pText)
        return;

    int nLines = 1;
    for (int i = 0; i < nSize; i++)
        if (pText[i] == '\n')
            nLines++;
    i18nStrings = (I18NSTRING *)Xcalloc(nLines, sizeof(I18NSTRING));
    i18nPatterns = (I18NPATTERN *)Xcalloc(nLines, sizeof(I18NPATTERN));

    char *pLine = pText;
    if ((uint8_t)pLine[0] == 0xEF && (uint8_t)pLine[1] == 0xBB && (uint8_t)pLine[2] == 0xBF)
        pLine += 3; // UTF-8 BOM
    while (pLine && *pLine)
    {
        char *pNext = strchr(pLine, '\n');
        if (pNext)
            *pNext++ = 0;
        char *pLineTrim = i18nTrim(pLine);
        char *pEq = strchr(pLineTrim, '=');
        if (pLineTrim[0] != '#' && pEq)
        {
            *pEq = 0;
            char *pKey = i18nTrim(pLineTrim);
            char *pValue = i18nTrim(pEq + 1);
            char key[kI18nMaxKey];
            if (*pValue && i18nNormalize(pKey, key, NULL) > 0)
            {
                if (strstr(key, "%S"))
                {
                    if (!i18nAddPattern(key, pValue))
                        LOG_F(WARNING, "%s: bad pattern \"%s\"", kI18nStringFile, pKey);
                }
                else
                {
                    i18nStrings[i18nStringCount].key = Xstrdup(key);
                    i18nStrings[i18nStringCount].value = Xstrdup(pValue);
                    i18nStringCount++;
                }
            }
        }
        pLine = pNext;
    }
    Xfree(pText);
    qsort(i18nStrings, i18nStringCount, sizeof(I18NSTRING), i18nCompareStrings);
    for (int i = 1; i < i18nStringCount; i++)
        if (!strcmp(i18nStrings[i - 1].key, i18nStrings[i].key))
            LOG_F(WARNING, "%s: duplicate entry \"%s\"", kI18nStringFile, i18nStrings[i].key);
}

static void i18nLoadGlyphs(void)
{
    int nSize;
    uint8_t *pData = i18nReadFile(kI18nGlyphFile, &nSize);
    if (!pData)
        return;
    if (nSize < 12 || memcmp(pData, "BZHF", 4) != 0 || (pData[4] | (pData[5] << 8)) != 1)
    {
        LOG_F(WARNING, "%s: unsupported glyph file", kI18nGlyphFile);
        Xfree(pData);
        return;
    }
    int nCount = pData[6] | (pData[7] << 8);
    if (12 + nCount * 12 > nSize)
    {
        LOG_F(WARNING, "%s: truncated glyph table", kI18nGlyphFile);
        Xfree(pData);
        return;
    }
    i18nCellHeight = pData[8];
    i18nGlyphs = (I18NGLYPH *)Xcalloc(max(nCount, 1), sizeof(I18NGLYPH));
    for (int i = 0; i < nCount; i++)
    {
        const uint8_t *e = pData + 12 + i * 12;
        I18NGLYPH *pGlyph = &i18nGlyphs[i18nGlyphCount];
        pGlyph->cp = e[0] | (e[1] << 8) | (e[2] << 16) | ((uint32_t)e[3] << 24);
        pGlyph->w = e[4];
        pGlyph->h = e[5];
        uint32_t nOffset = e[8] | (e[9] << 8) | (e[10] << 16) | ((uint32_t)e[11] << 24);
        if (pGlyph->w == 0 || pGlyph->h == 0 || nOffset + pGlyph->w * pGlyph->h > (uint32_t)nSize)
            continue;
        pGlyph->data = pData + nOffset;
        i18nGlyphCount++;
    }
    i18nGlyphFileData = pData;
    for (int i = 0; i < kFontNum; i++)
        i18nGlyphTile[i] = (int16_t *)Xcalloc(max(i18nGlyphCount, 1), sizeof(int16_t));
}

void i18nInit(void)
{
    i18nLoadStrings();
    i18nLoadGlyphs();
    if (i18nStringCount || i18nGlyphCount)
        LOG_F(INFO, "zh-TW: loaded %d strings, %d patterns, %d glyphs (cell %dpx)",
              i18nStringCount, i18nPatternCount, i18nGlyphCount, i18nCellHeight);
}

// Matches a normalized key against a pattern; on success fills the key
// ranges [start, end) captured by each %s.
static bool i18nMatchPattern(const I18NPATTERN *pPattern, const char *pKey, int nKey, int *pStart, int *pEnd)
{
    if (strncmp(pKey, pPattern->seg[0], pPattern->segLen[0]))
        return false;
    int nPos = pPattern->segLen[0];
    for (int i = 1; i < pPattern->nSegs; i++)
    {
        const char *pSeg = pPattern->seg[i];
        int nSegLen = pPattern->segLen[i];
        int nFound;
        if (i == pPattern->nSegs - 1)
        {
            // Last literal is anchored at the end of the string.
            nFound = nKey - nSegLen;
            if (nFound <= nPos || strcmp(pKey + nFound, pSeg))
                return false;
        }
        else
        {
            const char *f = strstr(pKey + nPos + 1, pSeg);
            if (!f)
                return false;
            nFound = (int)(f - pKey);
        }
        pStart[i - 1] = nPos;
        pEnd[i - 1] = nFound;
        nPos = nFound + nSegLen;
    }
    return true;
}

static void i18nAppend(char *pOut, int *pLen, int nMax, const char *pText, int nText)
{
    nText = min(nText, nMax - 1 - *pLen);
    if (nText > 0)
    {
        memcpy(pOut + *pLen, pText, nText);
        *pLen += nText;
    }
}

static const char *i18nApplyPattern(const I18NPATTERN *pPattern, const char *pString, const int *pMap,
                                    const int *pStart, const int *pEnd)
{
    static char outBuf[kI18nOutBuffers][kI18nMaxKey];
    static int nOutBuf;
    char *pOut = outBuf[nOutBuf++ % kI18nOutBuffers];
    int nOut = 0;
    int nNextArg = 0;
    int const nArgs = pPattern->nSegs - 1;

    for (const char *v = pPattern->value; *v;)
    {
        int nArg = -1;
        if (v[0] == '%' && v[1] == 's')
            nArg = nNextArg++, v += 2;
        else if (v[0] == '%' && v[1] >= '1' && v[1] <= '0' + kI18nMaxArgs)
            nArg = v[1] - '1', v += 2;
        else if (v[0] == '%' && v[1] == '%')
        {
            i18nAppend(pOut, &nOut, kI18nMaxKey, "%", 1);
            v += 2;
            continue;
        }
        if (nArg < 0)
        {
            i18nAppend(pOut, &nOut, kI18nMaxKey, v, 1);
            v++;
            continue;
        }
        if (nArg >= nArgs)
            continue;

        // Original text of the argument (keeps player names' case).
        int a = pMap[pStart[nArg]], b = pMap[pEnd[nArg] - 1] + 1;
        char arg[kI18nMaxKey], argKey[kI18nMaxKey];
        int nArgLen = min(b - a, kI18nMaxKey - 1);
        memcpy(arg, pString + a, nArgLen);
        arg[nArgLen] = 0;
        const char *pArgText = arg;
        if (i18nNormalize(arg, argKey, NULL) > 0)
        {
            const char *pTrans = i18nLookup(argKey);
            if (pTrans)
                pArgText = pTrans;
        }
        i18nAppend(pOut, &nOut, kI18nMaxKey, pArgText, (int)strlen(pArgText));
    }
    pOut[nOut] = 0;
    return pOut;
}

bool i18nActive(void)
{
    return gLanguage == 1 && (i18nStringCount > 0 || i18nPatternCount > 0);
}

const char *i18nTranslate(const char *pString)
{
    if (gLanguage != 1 || (i18nStringCount == 0 && i18nPatternCount == 0) || !pString)
        return pString;

    char key[kI18nMaxKey];
    int map[kI18nMaxKey];
    int nKey = i18nNormalize(pString, key, map);
    if (nKey <= 0)
        return pString;

    const char *pFound = i18nLookup(key);
    if (pFound)
        return pFound;

    int start[kI18nMaxArgs], end[kI18nMaxArgs];
    for (int i = 0; i < i18nPatternCount; i++)
        if (i18nMatchPattern(&i18nPatterns[i], key, nKey, start, end))
            return i18nApplyPattern(&i18nPatterns[i], pString, map, start, end);

    return pString;
}

// Decodes one UTF-8 sequence; returns its length, or 0 if s does not start
// with a valid multi-byte sequence.
static int i18nDecodeUTF8(const uint8_t *s, uint32_t *pCp)
{
    int nLen;
    uint32_t cp;
    if (s[0] >= 0xC2 && s[0] <= 0xDF)
        nLen = 2, cp = s[0] & 0x1F;
    else if (s[0] >= 0xE0 && s[0] <= 0xEF)
        nLen = 3, cp = s[0] & 0x0F;
    else if (s[0] >= 0xF0 && s[0] <= 0xF4)
        nLen = 4, cp = s[0] & 0x07;
    else
        return 0;
    for (int i = 1; i < nLen; i++)
    {
        if ((s[i] & 0xC0) != 0x80)
            return 0;
        cp = (cp << 6) | (s[i] & 0x3F);
    }
    *pCp = cp;
    return nLen;
}

static int i18nFindGlyph(uint32_t cp)
{
    int lo = 0, hi = i18nGlyphCount - 1;
    while (lo <= hi)
    {
        int mid = (lo + hi) >> 1;
        if (i18nGlyphs[mid].cp == cp)
            return mid;
        if (i18nGlyphs[mid].cp < cp)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return -1;
}

static int i18nLuma(int nColor)
{
    return palette[nColor * 3] * 3 + palette[nColor * 3 + 1] * 6 + palette[nColor * 3 + 2];
}

// Samples the font's letter and digit tiles: the most common bright color of
// each pixel row gives the vertical color gradient for Chinese glyphs, and a
// common near-black color (Blood's small fonts have a 1px drop shadow) is
// reproduced as a drop shadow.
static void i18nBuildRamp(int nFont)
{
    FONT *pFont = &gFont[nFont];
    int nHeight = clamp(pFont->ySize, 1, 255);
    int16_t rowColor[256];
    int darkHist[256] = {};
    int nDark = 0, nTotal = 0;

    for (int y = 0; y < nHeight; y++)
    {
        int hist[256] = {};
        for (int c = '0'; c <= 'Z'; c++)
        {
            if (c > '9' && c < 'A')
                continue;
            int nTile = pFont->tile + c - ' ';
            if (!waloff[nTile])
                tileLoad(nTile);
            const uint8_t *p = (const uint8_t *)waloff[nTile];
            int w = tilesiz[nTile].x, h = tilesiz[nTile].y;
            if (!p || y >= h)
                continue;
            for (int x = 0; x < w; x++)
            {
                uint8_t idx = p[x * h + y];
                if (idx == 255)
                    continue;
                nTotal++;
                if (i18nLuma(idx) < 400) // near black
                    darkHist[idx]++, nDark++;
                else
                    hist[idx]++;
            }
        }
        int nBest = -1;
        for (int i = 0; i < 255; i++)
            if (hist[i] > 0 && (nBest < 0 || hist[i] > hist[nBest]))
                nBest = i;
        rowColor[y] = nBest;
    }
    // Fill rows without samples from the nearest sampled row.
    for (int y = 0; y < nHeight; y++)
    {
        if (rowColor[y] >= 0)
            continue;
        for (int d = 1; d < nHeight; d++)
        {
            if (y - d >= 0 && rowColor[y - d] >= 0) { rowColor[y] = rowColor[y - d]; break; }
            if (y + d < nHeight && rowColor[y + d] >= 0) { rowColor[y] = rowColor[y + d]; break; }
        }
        if (rowColor[y] < 0)
            rowColor[y] = whitecol;
    }
    for (int y = 0; y < nHeight; y++)
        i18nRamp[nFont][y] = (uint8_t)rowColor[y];
    i18nRampHeight[nFont] = nHeight;

    i18nShadow[nFont] = -1;
    if (nTotal > 0 && nDark * 10 > nTotal)
    {
        int nBest = 0;
        for (int i = 1; i < 255; i++)
            if (darkHist[i] > darkHist[nBest])
                nBest = i;
        i18nShadow[nFont] = nBest;
    }

    // Shrink glyphs that are noticeably taller than the font they replace,
    // so menus with tight line spacing do not overlap.
    int nGlyphHeight = i18nCellHeight + (i18nShadow[nFont] >= 0 ? 1 : 0);
    int nTarget = pFont->ySize + 1;
    i18nScale[nFont] = nGlyphHeight > nTarget ? divscale16(nTarget, nGlyphHeight) : 65536;

    i18nRampReady[nFont] = true;
}

static int i18nGetGlyphTile(int nFont, int nGlyph)
{
    int16_t &nTile = i18nGlyphTile[nFont][nGlyph];
    if (nTile)
        return nTile;
    if (i18nNextFreeTile >= MAXUSERTILES)
        return nTile = -1;
    if (!i18nRampReady[nFont])
        i18nBuildRamp(nFont);

    I18NGLYPH *pGlyph = &i18nGlyphs[nGlyph];
    int const gw = pGlyph->w, gh = pGlyph->h;
    int const nShadow = i18nShadow[nFont];
    int const w = gw + (nShadow >= 0), h = gh + (nShadow >= 0);
    uint8_t *p = (uint8_t *)tileCreate(i18nNextFreeTile, w, h);
    if (!p)
        return nTile = -1;
    Bmemset(p, 255, w * h);
    int nRampHeight = i18nRampHeight[nFont];
    for (int x = 0; x < gw; x++)
    {
        for (int y = 0; y < gh; y++)
        {
            if (!pGlyph->data[x * gh + y])
                continue;
            p[x * h + y] = i18nRamp[nFont][y * nRampHeight / gh];
            if (nShadow >= 0 && p[(x + 1) * h + y + 1] == 255)
                p[(x + 1) * h + y + 1] = nShadow;
        }
    }
    // A shadow pixel written before the ink pixel that covers it is fixed here.
    if (nShadow >= 0)
        for (int x = 0; x < gw; x++)
            for (int y = 0; y < gh; y++)
                if (pGlyph->data[x * gh + y])
                    p[x * h + y] = i18nRamp[nFont][y * nRampHeight / gh];
    return nTile = i18nNextFreeTile++;
}

int i18nNextTile(int nFont, const char **ppString, int *pYOff, int *pScale)
{
    const uint8_t *s = (const uint8_t *)*ppString;
    FONT *pFont = &gFont[nFont];
    *pYOff = 0;
    *pScale = 65536;

    uint32_t cp;
    int nLen = s[0] >= 0x80 ? i18nDecodeUTF8(s, &cp) : 0;
    if (nLen == 0)
    {
        // ASCII, or a legacy 8-bit character: original behaviour.
        *ppString += 1;
        return ((*(const char *)s - ' ') & 127) + pFont->tile;
    }
    *ppString += nLen;

    int nGlyph = i18nFindGlyph(cp);
    int nTile = nGlyph >= 0 ? i18nGetGlyphTile(nFont, nGlyph) : -1;
    if (nTile < 0)
        return ('?' - ' ') + pFont->tile;
    *pScale = i18nScale[nFont];
    *pYOff = ((pFont->ySize << 16) - tilesiz[nTile].y * *pScale) / 2;
    return nTile;
}