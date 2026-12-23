#include "str_helper.h"
#include "log.h"
#include <stdlib.h>
#include <string.h>
#pragma warning (disable : 4996)

//-----------------------------------------------------
// Desc:  convert input char string into wide string
// Args:  - str:      input source string of chars
//        - outWStr:  output string of wide chars
//-----------------------------------------------------
void ConvStrToWide(const char* str, wchar_t* outWStr)
{
    if (outWStr == nullptr)
    {
        LogErr(LOG, "in-out wide str == NULL");
        return;
    }

    if ((str == nullptr) || (str[0] == '\0'))
    {
        LogErr(LOG, "input string is empty");
        outWStr[0] = L'\0';
        return;
    }

    const size_t sz = strlen(str) + 1;
    mbstowcs(outWStr, str, sz);
}

//-----------------------------------------------------
 // Desc:  convert input wide string into char string
 // Args:  - wstr:    input source string of wide chars
 //        - outStr:  output string of chars
 //-----------------------------------------------------
void ConvToStr(const wchar_t* wstr, char* outStr)
{
    if (outStr == nullptr)
    {
        LogErr(LOG, "in-out str == NULL");
        return;
    }

    if ((wstr == nullptr) || (wstr[0] == L'\0'))
    {
        outStr[0] = '\0';
        return;
    }

    // calculating the length of the multibyte string
    size_t len = wcstombs(nullptr, wstr, 0) + 1;

    if (len == 0)
    {
        outStr[0] = '\0';
        return;
    }

    // convert wstring to string
    size_t sz = wcstombs(outStr, wstr, len);

    // if we got some err
    if (sz == (size_t)-1)
    {
        LogErr(LOG, "failed to convert wstr => str");
        outStr[0] = '\0';
        return;
    }
}
