#pragma once

#include <cassert>
#include <memory>   // for using std::construct_at
#include <utility>  // for using std::exchange
#include <stdexcept>
#include <algorithm>
#include <fstream>
#include <filesystem>
#include <thread>
#include <chrono>
#include <map>
#include <string>
#include <new>          // std::nothrow
#include <stdlib.h>
#include <inttypes.h>

#include <timer.h>
#include "types.h"
#include "raw_file.h"
#include "log.h"
#include "CAssert.h"
#include "engine_exception.h"
#include "mem_helpers.h"
#include "str_helper.h"
#include "cvector.h"
#include "file_system.h"
#include "math/math_helpers.h"
#include "math/dx_math_helpers.h"

#include <math/vec_functions.h>
#include <math/plane3d_functions.h>
#include <math/rect3d_functions.h>
#include <math/sphere_functions.h>

#include <math_dx_converters.h>

#include "sys.h"



#pragma warning (disable : 4996)
