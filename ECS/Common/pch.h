// Desc:     precompiled header for ECS (Entity-Component-System)
// Created:  by DimaSkup
#pragma once

#include <inttypes.h> // For PRIu32

//#include "CAssert.h"
//#include "engine_exception.h"
#include <types.h>
#include <log.h>
#include <mem_helpers.h>
#include <str_helper.h>
#include <cvector.h>
#include <assert.h>
#include "ECSTypes.h"

#include <math/vec_functions.h>
#include <math/plane3d_functions.h>
#include <math/rect3d_functions.h>
#include <math/sphere_functions.h>

#define NEW new(std::nothrow)
