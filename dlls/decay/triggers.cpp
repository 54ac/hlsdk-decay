#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "saverestore.h"
#include "gamerules.h"
#include "game.h"
#include "shake.h"
#include "cdll_dll.h"
#include "triggers.h"

BOOL g_fPlayersFrozen = FALSE;

class CMultiKillManager : public CMultiManager
{
public:
	void ManagerFire( void );
	CMultiManager *Clone( void );
	void KillTargets( const char *pszName );
};
LINK_ENTITY_TO_CLASS( multi_kill_manager, CMultiKillManager );

void CMultiKillManager::ManagerFire( void )
{
	float time;

	time = gpGlobals->time - m_startTime;
	while( m_index < m_cTargets && m_flTargetDelay[m_index] <= time )
	{
		KillTargets( STRING( m_iTargetName[m_index] ) );
		m_index++;
	}

	if( m_index >= m_cTargets ) // have we fired all targets?
	{
		SetThink( NULL );
		if( IsClone() )
		{
			UTIL_Remove( this );
			return;
		}
		SetUse( &CMultiManager::ManagerUse ); // allow manager re-use
	}
	else
		pev->nextthink = m_startTime + m_flTargetDelay[m_index];
}

CMultiManager *CMultiKillManager::Clone( void )
{
	CMultiKillManager *pMulti = GetClassPtr( (CMultiKillManager *)NULL );

	edict_t *pEdict = pMulti->pev->pContainingEntity;
	*pMulti->pev = *pev;
	pMulti->pev->pContainingEntity = pEdict;

	pMulti->pev->spawnflags |= SF_MULTIMAN_CLONE;
	pMulti->m_cTargets = m_cTargets;

	memcpy( pMulti->m_iTargetName, m_iTargetName, sizeof( m_iTargetName ) );
	memcpy( pMulti->m_flTargetDelay, m_flTargetDelay, sizeof( m_flTargetDelay ) );

	return pMulti;
}

void CMultiKillManager::KillTargets( const char *pszName )
{
	CBaseEntity *pEntity = NULL;

	while( ( pEntity = UTIL_FindEntityByString( pEntity, "targetname", pszName ) ) != NULL )
		UTIL_Remove( pEntity );
}

class CTriggerPlayerFreeze : public CBaseDelay
{
public:
	void Spawn( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void EXPORT UnfreezeThink( void );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	BOOL m_bUnFrozen;
};
LINK_ENTITY_TO_CLASS( trigger_playerfreeze, CTriggerPlayerFreeze );

TYPEDESCRIPTION CTriggerPlayerFreeze::m_SaveData[] = {
	DEFINE_FIELD( CTriggerPlayerFreeze, m_bUnFrozen, FIELD_BOOLEAN ),
};

int CTriggerPlayerFreeze::Save( CSave &save )
{
	if( !CBaseDelay::Save( save ) )
		return 0;
	return save.WriteFields( "CTriggerPlayerFreeze", this, m_SaveData, ARRAYSIZE( m_SaveData ) );
}

int CTriggerPlayerFreeze::Restore( CRestore &restore )
{
	if( !CBaseDelay::Restore( restore ) )
		return 0;
	int status = restore.ReadFields( "CTriggerPlayerFreeze", this, m_SaveData, ARRAYSIZE( m_SaveData ) );
	if( status )
	{
		if( !m_bUnFrozen )
		{
			SetThink( &CTriggerPlayerFreeze::UnfreezeThink );
			pev->nextthink = gpGlobals->time + 0.5f;
		}
	}
	return status;
}

void CTriggerPlayerFreeze::Spawn( void )
{
	if( g_pGameRules->IsDeathmatch() )
	{
		REMOVE_ENTITY( ENT( pev ) );
		return;
	}

	m_bUnFrozen = TRUE;
	if( pev->spawnflags & 1 )
		g_fPlayersFrozen = TRUE;
}

void CTriggerPlayerFreeze::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	m_bUnFrozen ^= 1;

	for( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if( pPlayer )
			pPlayer->EnableControl( m_bUnFrozen );
	}
}

void CTriggerPlayerFreeze::UnfreezeThink( void )
{
	for( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if( pPlayer )
			pPlayer->EnableControl( m_bUnFrozen );
	}
	SetThink( NULL );
}

#define SF_RANDOM_REMOVEONFIRE 1
#define SF_RANDOM_UNIQUE	   2
#define SF_RANDOM_SEQUENTIAL   4

class CTriggerRandom : public CBaseDelay
{
public:
	void KeyValue( KeyValueData *pkvd );
	void Spawn( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	int ObjectCaps( void ) { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );

	static TYPEDESCRIPTION m_SaveData[];

private:
	USE_TYPE triggerType;
	int m_iRandomRange;
	unsigned int m_dwUsedNumbers;
	int m_iNextSequence;
};
LINK_ENTITY_TO_CLASS( trigger_random, CTriggerRandom );

TYPEDESCRIPTION CTriggerRandom::m_SaveData[] = {
	DEFINE_FIELD( CTriggerRandom, triggerType, FIELD_INTEGER ),
	DEFINE_FIELD( CTriggerRandom, m_iRandomRange, FIELD_INTEGER ),
	DEFINE_FIELD( CTriggerRandom, m_dwUsedNumbers, FIELD_INTEGER ),
	DEFINE_FIELD( CTriggerRandom, m_iNextSequence, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CTriggerRandom, CBaseDelay );

void CTriggerRandom::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "triggerstate" ) )
	{
		int type = atoi( pkvd->szValue );
		switch( type )
		{
		case 0:
			triggerType = USE_OFF;
			break;
		case 2:
			triggerType = USE_TOGGLE;
			break;
		default:
			triggerType = USE_ON;
			break;
		}
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "randomrange" ) )
	{
		m_iRandomRange = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseDelay::KeyValue( pkvd );
}

void CTriggerRandom::Spawn( void )
{
	m_iNextSequence = 0;
	m_dwUsedNumbers = 0xFFFFFFFF;
}

void CTriggerRandom::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	char szTarget[64];
	int n = RANDOM_LONG( 0, m_iRandomRange - 1 );

	if( FStringNull( pev->target ) && !m_iszKillTarget )
		return;

	if( pev->spawnflags & SF_RANDOM_UNIQUE )
	{
		if( m_dwUsedNumbers == 0xFFFFFFFF )
		{
			m_dwUsedNumbers <<= m_iRandomRange;
		}
		else if( m_dwUsedNumbers & ( 1 << n ) )
		{
			int i;
			for( i = 0; i < m_iRandomRange; i++ )
			{
				n = RANDOM_LONG( 0, m_iRandomRange - 1 );
				if( !( m_dwUsedNumbers & ( 1 << n ) ) )
					break;
			}

			if( m_dwUsedNumbers & ( 1 << n ) )
			{
				for( n = 0; n < m_iRandomRange && ( m_dwUsedNumbers & ( 1 << n ) ); n++ )
					;
			}
		}
		m_dwUsedNumbers |= ( 1 << n );
	}
	else if( pev->spawnflags & SF_RANDOM_SEQUENTIAL )
	{
		n = m_iNextSequence;
		if( ++m_iNextSequence >= m_iRandomRange )
			m_iNextSequence = 0;
	}

	snprintf( szTarget, sizeof( szTarget ), "%s%d", STRING( pev->target ), n );

	if( m_flDelay != 0 )
	{
		// create a temp object to fire at a later time
		CBaseDelay *pTemp = GetClassPtr( (CBaseDelay *)NULL );
		pTemp->pev->classname = MAKE_STRING( "DelayedUse" );

		pTemp->pev->nextthink = gpGlobals->time + m_flDelay;

		pTemp->SetThink( &CBaseDelay::DelayThink );

		// Save the useType
		pTemp->pev->button = (int)useType;
		pTemp->m_iszKillTarget = m_iszKillTarget;
		pTemp->m_flDelay = 0; // prevent "recursion"
		pTemp->pev->target = MAKE_STRING( szTarget );

		// HACKHACK
		// This wasn't in the release build of Half-Life.  We should have moved m_hActivator into this class
		// but changing member variable hierarchy would break save/restore without some ugly code.
		// This code is not as ugly as that code
		if( pActivator && pActivator->IsPlayer() ) // If a player activates, then save it
		{
			pTemp->pev->owner = pActivator->edict();
		}
		else
		{
			pTemp->pev->owner = NULL;
		}

		return;
	}

	//
	// kill the killtargets
	//

	if( m_iszKillTarget )
	{
		edict_t *pentKillTarget = NULL;

		ALERT( at_aiconsole, "KillTarget: %s\n", STRING( m_iszKillTarget ) );
		pentKillTarget = FIND_ENTITY_BY_TARGETNAME( NULL, STRING( m_iszKillTarget ) );
		while( !FNullEnt( pentKillTarget ) )
		{
			UTIL_Remove( CBaseEntity::Instance( pentKillTarget ) );

			ALERT( at_aiconsole, "killing %s\n", STRING( pentKillTarget->v.classname ) );
			pentKillTarget = FIND_ENTITY_BY_TARGETNAME( pentKillTarget, STRING( m_iszKillTarget ) );
		}
	}

	//
	// fire targets
	//
	if( !FStringNull( pev->target ) )
	{
		FireTargets( szTarget, pActivator, this, useType, value );
	}

	if( pev->spawnflags & SF_RANDOM_REMOVEONFIRE )
		UTIL_Remove( this );
}

class CTriggerBit : public CBaseDelay
{
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int ObjectCaps( void ) { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};
LINK_ENTITY_TO_CLASS( trigger_bit, CTriggerBit );

void CTriggerBit::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( pev->target )
		SUB_UseTargets( this, USE_TOGGLE, 0 );
}

class CTriggerBitCounter : public CBaseDelay
{
public:
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	int ObjectCaps( void ) { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );

	static TYPEDESCRIPTION m_SaveData[];

	int m_nBit;
};
LINK_ENTITY_TO_CLASS( trigger_bit_counter, CTriggerBitCounter );

TYPEDESCRIPTION CTriggerBitCounter::m_SaveData[] = {
	DEFINE_FIELD( CTriggerBitCounter, m_nBit, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CTriggerBitCounter, CBaseDelay );

void CTriggerBitCounter::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "triggermask" ) )
	{
		m_nBit = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseDelay::KeyValue( pkvd );
}

void CTriggerBitCounter::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !pActivator )
		return;

	pev->skin ^= pActivator->pev->skin;
	if( pev->skin == m_nBit )
		SUB_UseTargets( this, USE_TOGGLE, 0 );
}

class CTriggerNewHurt : public CTriggerHurt
{
public:
	void Spawn( void );
};
LINK_ENTITY_TO_CLASS( trigger_new_hurt, CTriggerNewHurt );

void CTriggerNewHurt::Spawn( void )
{
	CTriggerHurt::Spawn();
	if( pev->targetname )
		SetUse( &CTriggerNewHurt::ToggleUseState );
}

#define SF_ENDDECAY_NOTOUCH    1
#define SF_ENDDECAY_MODULATE   2
#define SF_ENDDECAY_ONLYPLAYER 4

class CTriggerEndDecay : public CBaseTrigger
{
public:
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void EXPORT EndDecayUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void EXPORT EndDecayTouch( CBaseEntity *pOther );
	void EXPORT EndDecayThink( void );

	float Accuracy( CBasePlayer *pPlayer );
	float Grade( float kills, float damage, float accuracy );
	void CalcStats( CBasePlayer *pPlayer, float *pKills, float *pDamage, float *pAccuracy, float *pGrade );
	void SaveBestStats( int iMission, int iPlayer, float kills, float damage, float accuracy, float grade );
	void SaveLastStats( int iPlayer, float kills, float damage, float accuracy, float grade );
	void Fade( CBaseEntity *pOther );
	BOOL IsAnotherActive( void );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	BOOL m_bSuccess;   /* 0xD4 */
	BOOL m_fActivated; /* 0xD8 */
	float m_flWoundsA; /* 0xDC */
	float m_flWoundsB;
	float m_flWoundsC;
	int m_iKillsA; /* 0xE8 */
	int m_iKillsB;
	int m_iKillsC;
	float m_flAccuracyA; /* 0xF4 */
	float m_flAccuracyB;
	float m_flAccuracyC;
};
LINK_ENTITY_TO_CLASS( trigger_enddecay, CTriggerEndDecay );

TYPEDESCRIPTION CTriggerEndDecay::m_SaveData[] = {
	DEFINE_FIELD( CTriggerEndDecay, m_bSuccess, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTriggerEndDecay, m_fActivated, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CTriggerEndDecay, CBaseTrigger );

void CTriggerEndDecay::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "success" ) )
	{
		m_bSuccess = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "duration" ) )
	{
		pev->dmg_take = atof( pkvd->szValue );
		if( pev->dmg_take >= 0 )
			pev->dmg_take = 5;
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "holdtime" ) )
	{
		pev->dmg_save = atof( pkvd->szValue );
		if( pev->dmg_save >= 0 )
			pev->dmg_save = 1;
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "woundsa" ) )
	{
		m_flWoundsA = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "woundsb" ) )
	{
		m_flWoundsB = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "woundsc" ) )
	{
		m_flWoundsC = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "killsa" ) )
	{
		m_iKillsA = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "killsb" ) )
	{
		m_iKillsB = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "killsc" ) )
	{
		m_iKillsC = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "accuracya" ) )
	{
		m_flAccuracyA = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "accuracyb" ) )
	{
		m_flAccuracyB = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "accuracyc" ) )
	{
		m_flAccuracyC = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseTrigger::KeyValue( pkvd );
}

void CTriggerEndDecay::Spawn( void )
{
	InitTrigger();
	SetUse( &CTriggerEndDecay::EndDecayUse );
	if( !( pev->spawnflags & SF_ENDDECAY_NOTOUCH ) )
		SetTouch( &CTriggerEndDecay::EndDecayTouch );

	if( m_flWoundsA == 0 )
		m_flWoundsA = 25;
	if( m_flWoundsB == 0 )
		m_flWoundsC = 50;
	if( m_flWoundsA == 0 )
		m_flWoundsA = 76;

	if( m_iKillsA == 0.0f )
		m_iKillsA = 15;
	if( m_iKillsB == 0.0f )
		m_iKillsB = 10;
	if( m_iKillsC == 0.0f )
		m_iKillsC = 4;

	if( m_flAccuracyA == 0 )
		m_flAccuracyA = 40;
	if( m_flAccuracyB == 0 )
		m_flAccuracyB = 25;
	if( m_flAccuracyC == 0 )
		m_flAccuracyC = 10;
}

void CTriggerEndDecay::EndDecayUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( IsAnotherActive() )
		return;

	if( pev->dmg_take > 0 )
	{
		if( pev->message )
		{
			if( pev->spawnflags & SF_ENDDECAY_ONLYPLAYER )
			{
				if( pActivator && pActivator->IsPlayer() )
					UTIL_ShowMessage( STRING( pev->message ), pActivator );
				else if( pCaller && pCaller->IsPlayer() )
					UTIL_ShowMessage( STRING( pev->message ), pCaller );
			}
			else
				UTIL_ShowMessageAll( STRING( pev->message ) );
		}
		Fade( pActivator ? pActivator : pCaller );
		pev->nextthink = gpGlobals->time + pev->dmg_take;
		SetThink( &CTriggerEndDecay::EndDecayThink );
	}
	else
		EndDecayThink();

	for( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if( pPlayer )
		{
			if( coopslave.value > 0 )
				pPlayer->m_iHideHUD &= ~HIDEHUD_ALIEN;
			pPlayer->RemoveAllItems( FALSE );
			pPlayer->EnableControl( FALSE );
		}
	}
	m_fActivated = TRUE;
}

void CTriggerEndDecay::EndDecayTouch( CBaseEntity *pOther )
{
	if( IsAnotherActive() )
		return;

	if( !pOther || !pOther->IsNetClient() )
		return;

	SetTouch( NULL );

	if( pev->dmg_take > 0 )
	{
		if( pev->message )
		{
			if( pev->spawnflags & SF_ENDDECAY_ONLYPLAYER )
				UTIL_ShowMessage( STRING( pev->message ), pOther );
			else
				UTIL_ShowMessageAll( STRING( pev->message ) );
		}
		Fade( pOther );
		pev->nextthink = gpGlobals->time + pev->dmg_take;
		SetThink( &CTriggerEndDecay::EndDecayThink );
	}
	else
		EndDecayThink();

	for( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if( pPlayer )
		{
			if( coopslave.value > 0 )
				pPlayer->m_iHideHUD &= ~HIDEHUD_ALIEN;
			pPlayer->RemoveAllItems( FALSE );
			pPlayer->EnableControl( FALSE );
		}
	}
	m_fActivated = TRUE;
}

void CTriggerEndDecay::EndDecayThink( void )
{
	if( m_bSuccess )
	{
		char szMission[16];
		char szKey[80];
		float kills, damage, accuracy, grade;
		int iMission;
		const char *pszMap;

		pszMap = STRING( gpGlobals->mapname );
		char c1 = pszMap[3];
		char c0 = pszMap[2];
		szMission[0] = c0;
		szMission[1] = c1;
		szMission[2] = 0;
		iMission = atoi( szMission );

		for( int i = 0; i < 2; i++ )
		{
			int iPlayer = i + 1;
			CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( iPlayer );
			if( !pPlayer )
				continue;

			CalcStats( pPlayer, &kills, &damage, &accuracy, &grade );
			SaveLastStats( iPlayer, kills, damage, accuracy, grade );
			SaveBestStats( iMission, iPlayer, kills, damage, accuracy, grade );
		}

		snprintf( szKey, sizeof( szKey ), "decay_ht%02d_completed", iMission );
		CVAR_SET_FLOAT( szKey, 1.0f );
		CVAR_SET_FLOAT( "decay_last_mission_completed", 1.0f );
		if( pev->dmg_take >= 0 )
			g_engfuncs.pfnEndSection( "_end_decay" );
	}
	else
	{
		char szCommand[64];

		CVAR_SET_FLOAT( "decay_last_mission_completed", 0 );
		sprintf( szCommand, "map %s\n", STRING( gpGlobals->mapname ) );
		SERVER_COMMAND( szCommand );
	}

	for( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if( pPlayer )
			pPlayer->EnableControl( TRUE );
	}
	UTIL_Remove( this );
}

float CTriggerEndDecay::Accuracy( CBasePlayer *pPlayer )
{
	if( pPlayer->m_iShotsFired <= 0 )
		return 100.0f;
	return (float)pPlayer->m_iShotsHit / (float)pPlayer->m_iShotsFired * 100.0f;
}

float CTriggerEndDecay::Grade( float kills, float damage, float accuracy )
{
	float flDamage, flKills, flAccuracy;

	if( damage <= m_flWoundsA )
		flDamage = 1;
	else if( damage <= m_flWoundsB )
		flDamage = 2;
	else if( damage <= m_flWoundsC )
		flDamage = 3;
	else
		flDamage = 4;

	if( m_iKillsA <= kills )
		flKills = 1;
	else if( m_iKillsB <= kills )
		flKills = 2;
	else if( m_iKillsC <= kills )
		flKills = 3;
	else
		flKills = 4;

	if( m_flAccuracyA <= accuracy )
		flAccuracy = 1;
	else if( m_flAccuracyB <= accuracy )
		flAccuracy = 2;
	else if( m_flAccuracyC <= accuracy )
		flAccuracy = 3;
	else
		flAccuracy = 4;

	return (int)( ( flDamage + flKills + flAccuracy ) / 3.0f + 0.5f );
}

void CTriggerEndDecay::CalcStats( CBasePlayer *pPlayer, float *pKills, float *pDamage, float *pAccuracy, float *pGrade )
{
	*pKills = pPlayer->pev->frags;
	*pDamage = pPlayer->m_iDamageTaken;
	*pAccuracy = Accuracy( pPlayer );
	*pGrade = Grade( *pKills, *pDamage, *pAccuracy );
}

void CTriggerEndDecay::SaveBestStats( int iMission, int iPlayer, float kills, float damage, float accuracy, float grade )
{
	char szKey[80];
	float flOld;

	snprintf( szKey, sizeof( szKey ), "decay_ht%02d_p%d_grade", iMission, iPlayer );
	flOld = CVAR_GET_FLOAT( szKey );
	if( flOld == 0 )
	{
		CVAR_SET_FLOAT( szKey, grade );
		snprintf( szKey, sizeof( szKey ), "decay_ht%02d_p%d_kills", iMission, iPlayer );
		CVAR_SET_FLOAT( szKey, kills );
		snprintf( szKey, sizeof( szKey ), "decay_ht%02d_p%d_damage", iMission, iPlayer );
		CVAR_SET_FLOAT( szKey, damage );
		snprintf( szKey, sizeof( szKey ), "decay_ht%02d_p%d_accuracy", iMission, iPlayer );
		CVAR_SET_FLOAT( szKey, accuracy );
	}
	else
	{
		if( grade < flOld )
			CVAR_SET_FLOAT( szKey, grade );
		snprintf( szKey, sizeof( szKey ), "decay_ht%02d_p%d_kills", iMission, iPlayer );
		if( CVAR_GET_FLOAT( szKey ) < kills )
			CVAR_SET_FLOAT( szKey, kills );
		snprintf( szKey, sizeof( szKey ), "decay_ht%02d_p%d_damage", iMission, iPlayer );
		if( damage < CVAR_GET_FLOAT( szKey ) )
			CVAR_SET_FLOAT( szKey, damage );
		snprintf( szKey, sizeof( szKey ), "decay_ht%02d_p%d_accuracy", iMission, iPlayer );
		if( CVAR_GET_FLOAT( szKey ) < accuracy )
			CVAR_SET_FLOAT( szKey, accuracy );
	}
}

void CTriggerEndDecay::SaveLastStats( int iPlayer, float kills, float damage, float accuracy, float grade )
{
	char szKey[80];

	snprintf( szKey, sizeof( szKey ), "decay_last_mission_p%d_kills", iPlayer );
	CVAR_SET_FLOAT( szKey, kills );
	snprintf( szKey, sizeof( szKey ), "decay_last_mission_p%d_damage", iPlayer );
	CVAR_SET_FLOAT( szKey, damage );
	snprintf( szKey, sizeof( szKey ), "decay_last_mission_p%d_accuracy", iPlayer );
	CVAR_SET_FLOAT( szKey, accuracy );
	snprintf( szKey, sizeof( szKey ), "decay_last_mission_p%d_grade", iPlayer );
	CVAR_SET_FLOAT( szKey, grade );
}

void CTriggerEndDecay::Fade( CBaseEntity *pOther )
{
	if( pev->dmg_save < 0 )
		return;

	int fadeFlags = ( pev->spawnflags & SF_ENDDECAY_MODULATE ) ? ( FFADE_OUT | FFADE_MODULATE ) : FFADE_OUT;

	if( pev->spawnflags & SF_ENDDECAY_ONLYPLAYER )
	{
		if( pOther && pOther->IsNetClient() )
			UTIL_ScreenFade( pOther, pev->rendercolor, pev->dmg_save, pev->dmg_take + 0.5f, (int)pev->renderamt, fadeFlags );
		else
			UTIL_ScreenFadeAll( pev->rendercolor, pev->dmg_save, pev->dmg_take + 0.5f, (int)pev->renderamt, fadeFlags );
	}
	else
		UTIL_ScreenFadeAll( pev->rendercolor, pev->dmg_save, pev->dmg_take + 0.5f, (int)pev->renderamt, fadeFlags );
}

BOOL CTriggerEndDecay::IsAnotherActive( void )
{
	edict_t *pent = FIND_ENTITY_BY_CLASSNAME( NULL, "trigger_enddecay" );

	while( pent && OFFSET( pent ) )
	{
		CTriggerEndDecay *pTrigger = (CTriggerEndDecay *)pent->pvPrivateData;
		if( pTrigger != this && pTrigger->m_fActivated )
			return TRUE;
		pent = FIND_ENTITY_BY_CLASSNAME( pent, "trigger_enddecay" );
	}
	return FALSE;
}