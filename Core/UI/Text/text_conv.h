//*****************************************************************************
// helpers for characters encoding convertation
//*****************************************************************************
#pragma once
#include <types.h>
#include <log.h>
#include <assert.h>
#include <string.h>

//---------------------------------------------------------
// Desc:  convert UTF-16 character into Windows-1251 character
//---------------------------------------------------------
uint8 CharUtf16ToWin1251(const wchar_t src)
{
    // character set (0-127)
    if (src < 128)
        return (uint8)src;

    // character set (128-255)
    switch (src)
    {
        // cyrillic upper case
        case 0x0410:    return 0xC0;
        case 0x0411:    return 0xC1;
        case 0x0412:    return 0xC2;
        case 0x0413:    return 0xC3;
        case 0x0414:    return 0xC4;
        case 0x0415:    return 0xC5;
        case 0x0416:    return 0xC6;
        case 0x0417:    return 0xC7;
        case 0x0418:    return 0xC8;
        case 0x0419:    return 0xC9;
        case 0x041A:    return 0xCA;
        case 0x041B:    return 0xCB;
        case 0x041C:    return 0xCC;
        case 0x041D:    return 0xCD;
        case 0x041E:    return 0xCE;
        case 0x041F:    return 0xCF;

        case 0x0420:    return 0xD0;
        case 0x0421:    return 0xD1;
        case 0x0422:    return 0xD2;
        case 0x0423:    return 0xD3;
        case 0x0424:    return 0xD4;
        case 0x0425:    return 0xD5;
        case 0x0426:    return 0xD6;
        case 0x0427:    return 0xD7;
        case 0x0428:    return 0xD8;
        case 0x0429:    return 0xD9;
        case 0x042A:    return 0xDA;
        case 0x042B:    return 0x9B;
        case 0x042C:    return 0xDC;
        case 0x042D:    return 0xDD;
        case 0x042E:    return 0xDE;
        case 0x042F:    return 0xDF;

        // cyrillic lower case
        case 0x0430:    return 0xE0;
        case 0x0431:    return 0xE1;
        case 0x0432:    return 0xE2;
        case 0x0433:    return 0xE3;
        case 0x0434:    return 0xE4;
        case 0x0435:    return 0xE5;
        case 0x0436:    return 0xE6;
        case 0x0437:    return 0xE7;
        case 0x0438:    return 0xE8;
        case 0x0439:    return 0xE9;
        case 0x043A:    return 0xEA;
        case 0x043B:    return 0xEB;
        case 0x043C:    return 0xEC;
        case 0x043D:    return 0xED;
        case 0x043E:    return 0xEE;
        case 0x043F:    return 0xEF;

        case 0x0440:    return 0xF0;
        case 0x0441:    return 0xF1;
        case 0x0442:    return 0xF2;
        case 0x0443:    return 0xF3;
        case 0x0444:    return 0xF4;
        case 0x0445:    return 0xF5;
        case 0x0446:    return 0xF6;
        case 0x0447:    return 0xF7;
        case 0x0448:    return 0xF8;
        case 0x0449:    return 0xF9;
        case 0x044A:    return 0xFA;
        case 0x044B:    return 0xFB;
        case 0x044C:    return 0xFC;
        case 0x044D:    return 0xFD;
        case 0x044E:    return 0xFE;
        case 0x044F:    return 0xFF;

        // cyrillic IO (upper/lower)
        case 0x0401:    return 0xA8;
        case 0x0451:    return 0xB8;

        // cyrillic ukrainian IE (upper/lower)
        case 0x0404:    return 0xAA;
        case 0x0454:    return 0xBA;

        // cyrillic YI (upper/lower)
        case 0x0407:    return 0xAF;
        case 0x0457:    return 0xBF;

        // cyrillic letter Byelorussian-Ukrainian I
        case 0x0406:    return 0xB2;
        case 0x0456:    return 0xB3;
    }

    LogErr(LOG, "can't convert a symbol (%C) from utf-16 into Windows-1251", src);
    
    // space
    return 0x20;
}

//---------------------------------------------------------
// Desc:  convert UTF-16 string into Windows-1251 string
// Args:  src    - an original string
//        dst    - an output converted string
//        maxLen - a limit for dst
//---------------------------------------------------------
void Utf16ToWin1251(const wchar_t* src, uint8* dst, size_t maxLen)
{
    assert(src && src[0] != L'\0');
    assert(dst);
    assert(maxLen > 0 && maxLen > wcslen(src));

    const size_t len = wcslen(src);

    for (size_t i = 0; i < len; ++i)
        dst[i] = CharUtf16ToWin1251(src[i]);

    dst[len] = '\0';
}
