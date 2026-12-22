#include "extdll.h"
#include "util.h"
#include "cbase.h"

class CButtonToggleIndicator : public CBaseEntity
{
public:
	void Spawn( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
};

void CButtonToggleIndicator::Spawn( void )
{
	pev->movetype = MOVETYPE_NONE;
	pev->solid = SOLID_NOT;
	pev->takedamage = DAMAGE_NO;
	pev->effects = EF_NODRAW;
}

void CButtonToggleIndicator::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBaseEntity *pTarget = UTIL_FindEntityByTargetname( NULL, STRING( pev->target ) );

	if( pTarget )
	{
		if( pTarget->pev->spawnflags & SF_ITEM_NOHIGHLIGHT )
			pTarget->pev->spawnflags &= ~SF_ITEM_NOHIGHLIGHT;
		else
			pTarget->pev->spawnflags |= SF_ITEM_NOHIGHLIGHT;
	}
}

LINK_ENTITY_TO_CLASS( button_toggle_indicator, CButtonToggleIndicator );
