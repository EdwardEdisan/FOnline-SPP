#define FOCLASSIC_EXTENSION

#include "../reloaded.h"
#pragma warning(disable: 4005)
#include "../../../../Scripts/Mapper/_mapper_defines.fos"

CritterCl* GetCritterCl(MapObject& mobj)
{
	if(mobj.MapObjType!=MAP_OBJECT_CRITTER) return NULL;
	Field* field=GetField(mobj.MapX,mobj.MapY);
	if(!field) return NULL;
	if(field->Crit && mobj.RunTime.MapObjId==field->Crit->Id) return const_cast<CritterCl*>(field->Crit);
	else for(CrClVecIt it=field->DeadCrits.begin(),end=field->DeadCrits.end();it!=end;++it)
		if(mobj.RunTime.MapObjId==(*it)->Id) return *it;

	return NULL;
}

EXPORT void MapObject_CritterCl_SetParam(MapObject& mobj, uint16 param, int val)
{
	CritterCl* cr=GetCritterCl(mobj);
	if(!cr) return;
	const_cast<int*>(cr->Params)[param]=val;
}

EXPORT int MapObject_CritterCl_GetParam(MapObject& mobj, uint16 param)
{
	CritterCl* cr=GetCritterCl(mobj);
	if(!cr) return 0;
	return cr->Params[param];
}

EXPORT void MapObject_CritterCl_SetBaseType(MapObject& mobj, uint crtype)
{
	CritterCl* cr=GetCritterCl(mobj);
	if(!cr) return;
    const_cast<uint&>(cr->BaseType) = crtype;
	// todo: alias ctype
}

EXPORT uint MapObject_CritterCl_GetBaseType(MapObject& mobj)
{
	CritterCl* cr=GetCritterCl(mobj);
	if(!cr) return 0;
	return cr->BaseType;
	// todo: alias ctype
}

extern void RegisterAngelScriptExtensions();
FOCLASSIC_EXTENSION_ENTRY(compiler [[maybe_unused]])
{
	RegisterAngelScriptExtensions();
}
