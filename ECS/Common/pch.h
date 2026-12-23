#pragma once

#include <fstream>
#include <string>
#include <cassert>
#include <algorithm>
#include <unordered_map>
#include <sstream>
#include <map>
#include <new>
#include <inttypes.h> // For PRIu32

#include "log.h"
#include "CAssert.h"
#include "engine_exception.h"
#include "mem_helpers.h"
#include "str_helper.h"
#include "cvector.h"
#include "types.h"
#include "ECSTypes.h"

#include <math/vec_functions.h>
#include <math/plane3d_functions.h>
#include <math/rect3d_functions.h>
#include <math/sphere_functions.h>

#pragma warning (disable : 4996)

#define NEW new(std::nothrow)
