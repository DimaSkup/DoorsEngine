/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: enum_dbg_shapes.h
    Desc:     enumeration + names of debug shapes 

    Created:  21.05.2026 by DimaSkup
\**********************************************************************************/
#pragma once

enum eDbgShape
{
    DBG_SHAPE_LINE_2D,
    DBG_SHAPE_LINE_3D,
    DBG_SHAPE_SPHERE,
    DBG_SHAPE_MODEL_AABB,
    DBG_SHAPE_TERRAIN_AABB,
    DBG_SHAPE_FRUSTUM,
    DBG_SHAPE_MODEL_WIREFRAME,
    DBG_SHAPE_PARTICLE_EMITTER,
    DBG_SHAPE_TRIGGER,
    DBG_SHAPE_OBB,

    //AXIS,
    //CROSS,
    //CIRCLE,
    //TRIANGLE,

    NUM_DBG_SHAPES,
};

static const char* s_DbgShapeNames[] =
{
    "line2d",
    "line3d",
    "sphere",
    "model_AABB",
    "terrain_AABB",
    "frustum",
    "model_wireframe",
    "particle_emitter",
    "trigger",
    "OBB",

    //"cross",
    //"circle",
    //"axis",
    //"triangle",
};
