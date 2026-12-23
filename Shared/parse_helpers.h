/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: parse_helpers.h
    Desc:     helpers for parsing values from char buffer or from file

    Created:  02.12.2025  by DimaSkup
\**********************************************************************************/
#pragma once
#include <stdio.h>

void ReadInt       (const char* buf, const char* fmt, int* outInt);
void ReadStr       (const char* buf, const char* fmt, char* outStr);

void ReadFloat     (const char* buf, const char* fmt, float* outFloat);
void ReadFloat2    (const char* buf, const char* fmt, float* vec2);
void ReadFloat3    (const char* buf, const char* fmt, float* vec3);
void ReadFloat4    (const char* buf, const char* fmt, float* vec4);

void FileReadStr   (FILE* fp, const char* key, char* outStr);

void FileReadInt   (FILE* fp, const char* key, int* outInt);
void FileReadInt2  (FILE* fp, const char* key, int* v);

void FileReadUint4 (FILE* fp, const char* key, unsigned int* v);

void FileReadFloat (FILE* fp, const char* key, float* outFlt);
void FileReadFloat2(FILE* fp, const char* key, float* vec2);
void FileReadFloat3(FILE* fp, const char* key, float* vec3);
void FileReadFloat4(FILE* fp, const char* key, float* vec4);


float FileReadFloat(FILE* fp, const char* key);
int   FileReadInt  (FILE* fp, const char* key);
