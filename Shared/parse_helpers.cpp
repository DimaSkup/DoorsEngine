/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Name:     parse_helpers.cpp
    Desc:     helpers for parsing values from char buffer or from file
    Created:  02.12.2025  by DimaSkup
\**********************************************************************************/
#include "parse_helpers.h"
#include "log.h"
#include <assert.h>
#include <string.h>
#pragma warning (disable : 4996)


// errors
static const char* ERR_READ_FROM_FILE = "err read '%s' by key '%s'";
static const char* INVALID_KEY        = "inv key (expect: %s, got: %s)";

//---------------------------------------------------------
// Desc:  extract float value from str buffer
//---------------------------------------------------------
void ReadFloat(const char* buf, const char* fmt, float* v)
{
    assert(buf && fmt && v);

    if (sscanf(buf, fmt, v) != 1)
        LogErr(LOG, buf);
}

//---------------------------------------------------------
// Desc:  extract vec2 from str buffer
//---------------------------------------------------------
void ReadFloat2(const char* buf, const char* fmt, float* v)
{
    assert(buf && fmt && v);

    if (sscanf(buf, fmt, v, v+1) != 2)
        LogErr(LOG, buf);
}

//---------------------------------------------------------
// Desc:  extract vec3 from str buffer
//---------------------------------------------------------
void ReadFloat3(const char* buf, const char* fmt, float* v)
{
    assert(buf && fmt && v);

    if (sscanf(buf, fmt, v, v+1, v+2) != 3)
        LogErr(LOG, buf);
}

//---------------------------------------------------------
// Desc:  extract vec4 from str buffer
//---------------------------------------------------------
void ReadFloat4(const char* buf, const char* fmt, float* v)
{
    assert(buf && fmt && v);

    if (sscanf(buf, fmt, v, v+1, v+2, v+3) != 4)
        LogErr(LOG, buf);
}

//---------------------------------------------------------
// Desc:  extract a string value from str buffer (key => value)
//---------------------------------------------------------
void ReadStr(const char* buf, const char* fmt, char* outStr)
{
    assert(buf && fmt && outStr);

    if (sscanf(buf, fmt, outStr) != 1)
        LogErr(LOG, buf);
}

//---------------------------------------------------------
// Desc:  extract an integer from str buffer
//---------------------------------------------------------
void ReadInt(const char* buf, const char* fmt, int* outInt)
{
    assert(buf && fmt && outInt);

    if (sscanf(buf, fmt, outInt) != 1)
        LogErr(LOG, buf);
}

//---------------------------------------------------------
// Desc:  read a string value from a file
// Args:  key    - we expect a value by this key 
//---------------------------------------------------------
void FileReadStr(FILE* fp, const char* key, char* outStr)
{
    assert(fp && key && outStr);

    char buf[64]{'\0'};

    if (fscanf(fp, "%s %s\n", buf, outStr) != 2)
        LogErr(LOG, ERR_READ_FROM_FILE, "str", key);

    if (strcmp(buf, key) != 0)
        LogErr(LOG, INVALID_KEY, key, buf);
}

//---------------------------------------------------------
// Desc:  read an integer value from a file
// Args:  key    - we expect a value by this key 
//---------------------------------------------------------
void FileReadInt(FILE* fp, const char* key, int* outInt)
{
    assert(fp && key && outInt);

    char buf[64]{'\0'};

    if (fscanf(fp, "%s %d\n", buf, outInt) != 2)
        LogErr(LOG, ERR_READ_FROM_FILE, "int", key);

    if (strcmp(buf, key) != 0)
        LogErr(LOG, INVALID_KEY, key, buf);
}

//---------------------------------------------------------
// Desc:  read an integer value from a file
// Args:  key    - we expect a value by this key 
//---------------------------------------------------------
int FileReadInt(FILE* fp, const char* key)
{
    int i;
    FileReadInt(fp, key, &i);
    return i;
}

//---------------------------------------------------------
// Desc:  read an integer value from a file
// Args:  key    - we expect a value by this key 
//---------------------------------------------------------
void FileReadInt2(FILE* fp, const char* key, int* v)
{
    assert(fp && key && v);

    char buf[64]{ '\0' };

    if (fscanf(fp, "%s %d %d\n", buf, v, v+1) != 3)
        LogErr(LOG, ERR_READ_FROM_FILE, "int2", key);

    if (strcmp(buf, key) != 0)
        LogErr(LOG, INVALID_KEY, key, buf);
}

//---------------------------------------------------------
// Desc:  read a 4 unsigned integer values from a file
// Args:  key   - we expect a value by this key
//---------------------------------------------------------
void FileReadUint4(FILE* fp, const char* key, unsigned int* v)
{
    assert(fp && key && v);

    char buf[64]{ '\0' };

    if (fscanf(fp, "%s %u %u %u %u\n", buf, v, v+1, v+2, v+3) != 5)
        LogErr(LOG, ERR_READ_FROM_FILE, "Uint4", key);

    if (strcmp(buf, key) != 0)
        LogErr(LOG, INVALID_KEY, key, buf);
}


//---------------------------------------------------------
// Desc:  read a float value from a file
// Args:  key    - we expect a value by this key 
//---------------------------------------------------------
void FileReadFloat(FILE* fp, const char* key, float* outFlt)
{
    assert(fp && key && outFlt);

    char buf[64]{ '\0' };

    if (fscanf(fp, "%s %f\n", buf, outFlt) != 2)
        LogErr(LOG, ERR_READ_FROM_FILE, "float", key);

    if (strcmp(buf, key) != 0)
        LogErr(LOG, INVALID_KEY, key, buf);
}

//---------------------------------------------------------
// Desc:  read a float value from a file
// Args:  key    - we expect a value by this key 
//---------------------------------------------------------
float FileReadFloat(FILE* fp, const char* key)
{
    float f;
    FileReadFloat(fp, key, &f);
    return f;
}

//---------------------------------------------------------
// Desc:  read a vec2 value from a file
// Args:  key    - we expect a value by this key 
// Out:   v      - a ptr to vec2
//---------------------------------------------------------
void FileReadFloat2(FILE* fp, const char* key, float* v)
{
    assert(fp && key && v);

    char buf[64]{ '\0' };

    if (fscanf(fp, "%s %f %f\n", buf, v+0, v+1) != 3)
        LogErr(LOG, ERR_READ_FROM_FILE, "vec2", key);

    if (strcmp(buf, key) != 0)
        LogErr(LOG, INVALID_KEY, key, buf);
}

//---------------------------------------------------------
// Desc:  read a vec3 value from a file
// Args:  key    - we expect a value by this key 
// Out:   v      - a ptr to vec3
//---------------------------------------------------------
void FileReadFloat3(FILE* fp, const char* key, float* v)
{
    assert(fp && key && v);

    char buf[64]{ '\0' };

    if (fscanf(fp, "%s %f %f %f\n", buf, v+0, v+1, v+2) != 4)
        LogErr(LOG, ERR_READ_FROM_FILE, "vec3", key);

    if (strcmp(buf, key) != 0)
        LogErr(LOG, INVALID_KEY, key, buf);
}

//---------------------------------------------------------
// Desc:  read a vec4 value from a file
// Args:  key    - we expect a value by this key 
// Out:   v      - a ptr to vec4
//---------------------------------------------------------
void FileReadFloat4(FILE* fp, const char* key, float* v)
{
    assert(fp && key && v);

    char buf[64]{ '\0' };

    if (fscanf(fp, "%s %f %f %f %f\n", buf, v+0, v+1, v+2, v+3) != 5)
        LogErr(LOG, ERR_READ_FROM_FILE, "vec4", key);

    if (strcmp(buf, key) != 0)
        LogErr(LOG, INVALID_KEY, key, buf);
}
