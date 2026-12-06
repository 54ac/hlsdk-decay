#include "extdll.h"
#include "util.h"
#include "gamerules.h"
#include "cbase.h"
#include "saverestore.h"

extern int gmsgButtonHud; // TODO DECAY

class CControllerHud : public CPointEntity
{
public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	void EXPORT HudUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );

	static TYPEDESCRIPTION m_SaveData[];

	int m_ps2Unk30;
	int m_iHoldTime;
};

LINK_ENTITY_TO_CLASS( ps2controller_hud, CControllerHud );

TYPEDESCRIPTION CControllerHud::m_SaveData[] = {
	DEFINE_FIELD( CControllerHud, m_iHoldTime, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CControllerHud, CBaseEntity );

void CControllerHud::Precache( void )
{
	PRECACHE_MODEL( "sprites/controller.spr" );
}

void CControllerHud::Spawn( void )
{
	Precache();

	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	pev->effects = EF_NODRAW;

	SetUse( &CControllerHud::HudUse );
}

void CControllerHud::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "holdtime" ) )
	{
		m_iHoldTime = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		pkvd->fHandled = FALSE;
}

void CControllerHud::HudUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBaseEntity *pPlayer = CBaseEntity::Instance( INDEXENT( 1 ) );

	if( pPlayer )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgButtonHud, NULL, pPlayer->edict() );
		WRITE_SHORT( pev->spawnflags );
		WRITE_SHORT( m_iHoldTime );
		MESSAGE_END();
	}
}
