#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h" // TODO DECAY
#include "scripted.h"

class CAIEvent : public CCineAI
{
public:
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void SequenceDone( CBaseMonster *pMonster );

	int m_iEventType;
	float m_flAngleRange;
	int m_iAnimCount;
	int m_iCount;
	int m_iProbability;
	string_t m_iszUseTarget;
	BYTE m_fActive;
};

LINK_ENTITY_TO_CLASS( info_aievent, CAIEvent );

void CAIEvent::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "eventtype" ) )
	{
		m_iEventType = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "anglerange" ) )
	{
		m_flAngleRange = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "animcount" ) )
	{
		m_iAnimCount = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "probability" ) )
	{
		m_iProbability = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "usetarget" ) )
	{
		m_iszUseTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CCineMonster::KeyValue( pkvd );
}

void CAIEvent::Spawn( void )
{
	pev->classname = MAKE_STRING( "info_aievent" );
}

void CAIEvent::SequenceDone( CBaseMonster *pMonster )
{
	if( m_iEventType == 2 )
	{
		if( ++m_iCount < m_iAnimCount )
			return;
	}

	if( !( pev->spawnflags & SF_SCRIPT_REPEATABLE ) )
	{
		SetThink( &CAIEvent::SUB_Remove );
		pev->nextthink = gpGlobals->time + 0.1f;
	}

	pMonster->CineCleanup();
	FixScriptMonsterSchedule( pMonster );
	SUB_UseTargets( NULL, USE_TOGGLE, 0 );
}
