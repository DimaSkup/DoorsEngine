// ================================================================================
// Name:     str_helper.h
// Desc:     some helpers for work with strings
// Created:  byDimaSkup
// ================================================================================
#pragma once

void ConvStrToWide(const char* str, wchar_t* outWStr);
void ConvToStr(const wchar_t* wstr, char* outStr);

//-----------------------------------------------------
// Return true if input string is empty
//-----------------------------------------------------
inline bool IsStrEmpty(const char* str)
{
    return ((str == nullptr) || (str[0] == '\0'));
}

//-----------------------------------------------------
// Return true if input string is empty
//-----------------------------------------------------
inline bool IsStrEmpty(const wchar_t* wstr)
{
    return ((wstr == nullptr) || (wstr[0] == L'\0'));
}
