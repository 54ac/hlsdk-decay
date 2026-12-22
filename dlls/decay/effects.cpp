#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "effects.h"

class CEnvExtremeFunnel : public CBaseEntity
{
public:
	void Spawn( void );
	void Precache( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void SendFunnelMsg( void );
	void EXPORT StartThink( void );
	void EXPORT LoopThink( void );
	void EXPORT EndThink( void );

	int m_iSprite;
	int m_iCount;
	float m_flDelay;
	float m_flStartTime;
	int m_iState;
};

void CEnvExtremeFunnel::Precache( void )
{
	m_iSprite = PRECACHE_MODEL( "sprites/flare6.spr" );
}

LINK_ENTITY_TO_CLASS( env_extremefunnel, CEnvExtremeFunnel );

void CEnvExtremeFunnel::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	m_flStartTime = gpGlobals->time;

	switch( m_iState )
	{
	case 1:
		SetThink( &CEnvExtremeFunnel::StartThink );
		pev->nextthink = gpGlobals->time;
		break;
	case 2:
		SetThink( &CEnvExtremeFunnel::LoopThink );
		pev->nextthink = gpGlobals->time;
		break;
	case 3:
		SetThink( &CEnvExtremeFunnel::EndThink );
		pev->nextthink = gpGlobals->time + 1.0f;
		break;
	}

	m_iState++;
}

void CEnvExtremeFunnel::SendFunnelMsg( void )
{
	if( !gmsgExtremeFunnel )
		return;

	MESSAGE_BEGIN( MSG_BROADCAST, gmsgExtremeFunnel ); // send user msg as we can't mutate svc_tempentity
	WRITE_COORD( pev->origin.x );
	WRITE_COORD( pev->origin.y );
	WRITE_COORD( pev->origin.z );
	WRITE_COORD( pev->angles.x );
	WRITE_COORD( pev->angles.y );
	WRITE_COORD( pev->angles.z );
	WRITE_SHORT( m_iSprite );

	if( pev->spawnflags & SF_FUNNEL_REVERSE ) // funnel flows in reverse?
	{
		WRITE_SHORT( 1 );
	}
	else
	{
		WRITE_SHORT( 0 );
	}

	WRITE_SHORT( m_iCount );
	MESSAGE_END();
}

void CEnvExtremeFunnel::StartThink( void )
{
	m_iCount = 1;
	m_flDelay = 1.5f;

	SendFunnelMsg();

	pev->nextthink = gpGlobals->time += m_flDelay; // Decay FIXME: should be + (do not mutate time) - same below
}

void CEnvExtremeFunnel::LoopThink( void )
{
	SendFunnelMsg();

	m_iCount += 2;
	if( m_iCount > 46 )
		m_iCount = 45;

	m_flDelay -= 0.05f;
	if( m_flDelay > 1.2f )
		m_flDelay = 1.2f;
	if( m_flDelay < 0.2f )
		m_flDelay = 0.2f;

	pev->nextthink = gpGlobals->time += m_flDelay;
}

void CEnvExtremeFunnel::EndThink( void )
{
	m_iCount = 255;
	m_flDelay = 0.1f;

	SendFunnelMsg();

	pev->nextthink = gpGlobals->time += m_flDelay;

	if( gpGlobals->time - m_flStartTime >= 1.5f )
		UTIL_Remove( this );
}

void CEnvExtremeFunnel::Spawn( void )
{
	Precache();
	pev->solid = SOLID_NOT;
	pev->effects = EF_NODRAW;
	m_iCount = 1;
	m_flDelay = 2.5f;
	m_iState = 1;
}