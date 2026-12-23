// *********************************************************************************
// Filename:     Name.h
// Description:  an ECS component which contains names of some entities;
// 
// Created:      12.06.24
// *********************************************************************************
#pragma once

#include <types.h>
#include <cvector.h>
#include <string>

namespace ECS
{

struct Name
{
    Name()
    {
        // add invalid data; this data is returned when we ask for wrong entity
        ids.push_back(INVALID_ENTT_ID);
        names.push_back(EnttName());
        char* name = names.back().name;
        snprintf(name, MAX_LEN_ENTT_NAME, "invalid");
    }

	// both vectors have the same length because 
	// there is one to one records ['entity_id' => 'entity_name']
	cvector<EntityID> ids;
	cvector<EnttName> names;
};

}
