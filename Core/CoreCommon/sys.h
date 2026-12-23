#pragma once

#include <types.h>
#include <math/vec2.h>
#include <math/vec3.h>

Vec2i              Sys_GetMousePos();
bool               Sys_IsGameMode();
Vec2i              Sys_GetWndSize();
int                Sys_GetFps();
float              Sys_GetDeltaTime();
float              Sys_GetFrameTimeMs();
float              Sys_GetGameTime();
Vec3               Sys_GetCameraPos();
Vec3               Sys_GetCameraDir();

EntityID           Sys_EdGetSelectedEnttId();
eEnttTransformMode Sys_EdGetSelectedEnttTransformMode();
Vec3               Sys_EdGetSelectedEnttOrigPos();
Vec3               Sys_EdGetSelectedEnttCurrPos();
