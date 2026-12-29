
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "skill.h"
#include "gamerules.h"

class CWallHealthNewCanister : public CBaseAnimating
{
public:
	void Spawn( void );
	void Precache( void );
	void EXPORT CanisterThink( void );
	void SetJuice( int iJuice );
	void SetDraining( BOOL fDraining );
	static CWallHealthNewCanister *Create( Vector vecOrigin, Vector vecAngles );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );

	static TYPEDESCRIPTION m_SaveData[];

	BOOL m_fDraining;
	BOOL m_fSettling;
};

LINK_ENTITY_TO_CLASS( item_healthchargercan, CWallHealthNewCanister );

TYPEDESCRIPTION CWallHealthNewCanister::m_SaveData[] = {
	DEFINE_FIELD( CWallHealthNewCanister, m_fDraining, FIELD_BOOLEAN ),
	DEFINE_FIELD( CWallHealthNewCanister, m_fSettling, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CWallHealthNewCanister, CBaseAnimating );

void CWallHealthNewCanister::Spawn( void )
{
	Precache();

	pev->solid = SOLID_NOT;
	SET_MODEL( ENT( pev ), "models/health_charger_both.mdl" );
	pev->movetype = MOVETYPE_NONE;
	UTIL_SetOrigin( pev, pev->origin );

	pev->rendermode = kRenderTransAlpha;
	pev->renderamt = 150;

	pev->sequence = LookupSequence( "still" );
	pev->frame = 0;
	ResetSequenceInfo();
	SetBoneController( 0, 0 );

	SetThink( &CWallHealthNewCanister::CanisterThink );
	pev->nextthink = gpGlobals->time + 0.1f;

	m_fDraining = FALSE;
	m_fSettling = FALSE;
}

void CWallHealthNewCanister::Precache( void )
{
	PRECACHE_MODEL( "models/health_charger_both.mdl" );
}

void CWallHealthNewCanister::CanisterThink( void )
{
	DispatchAnimEvents( 0.1f );
	StudioFrameAdvance( 0 );

	if( m_fSequenceFinished && !m_fSequenceLoops )
	{
		if( m_fSettling )
		{
			pev->sequence = LookupSequence( "still" );
			m_fSettling = FALSE;
		}
		pev->frame = 0;
		ResetSequenceInfo();
	}

	pev->nextthink = gpGlobals->time + 0.1f;
}

void CWallHealthNewCanister::SetJuice( int iJuice )
{
	SetBoneController( 0, iJuice * 0.1f + -11 );
}

void CWallHealthNewCanister::SetDraining( BOOL fDraining )
{
	if( fDraining )
	{
		if( !m_fDraining )
		{
			m_fSettling = FALSE;
			m_fDraining = TRUE;
			pev->sequence = LookupSequence( "slosh" );
			pev->frame = 0;
			ResetSequenceInfo();
		}
	}
	else
	{
		if( m_fDraining )
		{
			m_fDraining = FALSE;
			m_fSettling = TRUE;
			pev->sequence = LookupSequence( "to_rest" );
			pev->frame = 0;
			ResetSequenceInfo();
		}
	}
}

CWallHealthNewCanister *CWallHealthNewCanister::Create( Vector vecOrigin, Vector vecAngles )
{
	CWallHealthNewCanister *pCanister = GetClassPtr( (CWallHealthNewCanister *)NULL );

	pCanister->pev->classname = MAKE_STRING( "item_healthchargercan" );
	pCanister->pev->origin = vecOrigin;
	pCanister->pev->angles = vecAngles;
	pCanister->Spawn();

	return pCanister;
}

class CWallHealthNew : public CBaseToggle
{
public:
	void Spawn();
	void Precache( void );
	void EXPORT Off( void );
	void EXPORT Recharge( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual int ObjectCaps( void ) { return CBaseToggle::ObjectCaps() | FCAP_CONTINUOUS_USE; }
	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );

	BOOL FindPlayer( void );
	float VecToYaw( Vector vecDir );
	void SetIdealYaws( void );
	void SetLights( BOOL fOn );
	void EXPORT InitThink( void );
	void EXPORT IdleThink( void );

	static TYPEDESCRIPTION m_SaveData[];

	float m_flNextCharge;
	float m_flReactivate;
	int m_iJuice;
	int m_iOn; // 0 = off, 1 = startup, 2 = going
	float m_flSoundTime;
	float m_flNextReactivate;
	EHANDLE m_hCanister;
	EHANDLE m_hPlayer;
	BOOL m_fPlayerIsNear;
	int m_iIdleState;
	float m_flIdealArmYaw;
	float m_flIdealEyeYaw;
	float m_flCurrentArmYaw;
	float m_flCurrentEyeYaw;
	float m_flOffTime;
	BOOL m_fLightsOn;
	BOOL m_fRestored;
};

LINK_ENTITY_TO_CLASS( item_healthcharger, CWallHealthNew );

TYPEDESCRIPTION CWallHealthNew::m_SaveData[] = {
	DEFINE_FIELD( CWallHealthNew, m_flNextCharge, FIELD_TIME ),
	DEFINE_FIELD( CWallHealthNew, m_flReactivate, FIELD_FLOAT ),
	DEFINE_FIELD( CWallHealthNew, m_iJuice, FIELD_INTEGER ),
	DEFINE_FIELD( CWallHealthNew, m_iOn, FIELD_INTEGER ),
	DEFINE_FIELD( CWallHealthNew, m_flSoundTime, FIELD_TIME ),
	DEFINE_FIELD( CWallHealthNew, m_flNextReactivate, FIELD_TIME ),
	DEFINE_FIELD( CWallHealthNew, m_hCanister, FIELD_EHANDLE ),
	DEFINE_FIELD( CWallHealthNew, m_hPlayer, FIELD_EHANDLE ),
	DEFINE_FIELD( CWallHealthNew, m_fPlayerIsNear, FIELD_BOOLEAN ),
	DEFINE_FIELD( CWallHealthNew, m_iIdleState, FIELD_INTEGER ),
	DEFINE_FIELD( CWallHealthNew, m_flIdealArmYaw, FIELD_FLOAT ),
	DEFINE_FIELD( CWallHealthNew, m_flIdealEyeYaw, FIELD_FLOAT ),
	DEFINE_FIELD( CWallHealthNew, m_flCurrentArmYaw, FIELD_FLOAT ),
	DEFINE_FIELD( CWallHealthNew, m_flCurrentEyeYaw, FIELD_FLOAT ),
	DEFINE_FIELD( CWallHealthNew, m_flOffTime, FIELD_TIME ),
	DEFINE_FIELD( CWallHealthNew, m_fLightsOn, FIELD_BOOLEAN ),
};

int CWallHealthNew::Save( CSave &save )
{
	if( !CBaseToggle::Save( save ) )
		return 0;
	return save.WriteFields( "CWallHealthNew", this, m_SaveData, ARRAYSIZE( m_SaveData ) );
}

int CWallHealthNew::Restore( CRestore &restore )
{
	if( !CBaseToggle::Restore( restore ) )
		return 0;
	m_fRestored = TRUE;
	return restore.ReadFields( "CWallHealthNew", this, m_SaveData, ARRAYSIZE( m_SaveData ) );
}

void CWallHealthNew::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "style" ) ||
	    FStrEq( pkvd->szKeyName, "height" ) ||
	    FStrEq( pkvd->szKeyName, "value1" ) ||
	    FStrEq( pkvd->szKeyName, "value2" ) ||
	    FStrEq( pkvd->szKeyName, "value3" ) )
	{
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "dmdelay" ) )
	{
		m_flReactivate = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		CBaseToggle::KeyValue( pkvd );
}

void CWallHealthNew::Spawn( void )
{
	Precache();

	pev->solid = SOLID_BBOX;
	SET_MODEL( ENT( pev ), "models/health_charger_body.mdl" );

	if( pev->angles.y < 0 )
		pev->angles.y += 360;

	if( pev->angles.y == 0 || pev->angles.y == 180 )
		UTIL_SetSize( pev, Vector( -16, -18, 0 ), Vector( 16, 18, 32 ) );
	else
		UTIL_SetSize( pev, Vector( -18, -16, 0 ), Vector( 18, 16, 32 ) );

	if( ( pev->angles.y <= 45 && pev->angles.y >= 0 ) || ( pev->angles.y > 315 && pev->angles.y <= 360 ) )
		pev->view_ofs = Vector( 4, -8, 32 );
	else if( pev->angles.y <= 135 && pev->angles.y > 45 )
		pev->view_ofs = Vector( 8, -4, 32 );
	else if( pev->angles.y <= 225 && pev->angles.y > 135 )
		pev->view_ofs = Vector( -4, 8, 32 );
	else if( pev->angles.y <= 315 && pev->angles.y > 225 )
		pev->view_ofs = Vector( -8, 4, 32 );

	m_hCanister = CWallHealthNewCanister::Create( pev->origin, pev->angles );

	m_flNextReactivate = 0;
	m_fPlayerIsNear = FALSE;
	m_iIdleState = 0;
	m_fLightsOn = FALSE;

	pev->movetype = MOVETYPE_PUSH;
	pev->rendermode = kRenderTransAlpha; // workaround for targeting brackets
	pev->renderamt = 255;
	pev->skin = 0;

	pev->sequence = LookupSequence( "still" );
	pev->frame = 0;
	ResetSequenceInfo();
	SetBoneController( 0, 0 );
	SetBoneController( 1, 0 );

	m_flOffTime = m_flIdealEyeYaw = m_flCurrentEyeYaw = m_flIdealArmYaw = m_flCurrentArmYaw = 0;

	UTIL_SetOrigin( pev, pev->origin );
	m_iJuice = gSkillData.healthchargerCapacity;

	SetThink( &CWallHealthNew::InitThink );
	pev->nextthink = pev->ltime + 0.5f;
}

void CWallHealthNew::Precache( void )
{
	PRECACHE_MODEL( "models/health_charger_body.mdl" );
	UTIL_PrecacheOther( "item_healthchargercan" );
	PRECACHE_SOUND( "items/medshot4.wav" );
	PRECACHE_SOUND( "items/medshotno1.wav" );
	PRECACHE_SOUND( "items/medcharge4.wav" );
}

void CWallHealthNew::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CWallHealthNewCanister *pCanister = (CWallHealthNewCanister *)(CBaseEntity *)m_hCanister;

	// Make sure that we have a caller
	if( !pActivator )
		return;
	// if it's not a player, ignore
	if( !pActivator->IsPlayer() )
		return;

	if( ( pActivator->pev->origin - pev->origin ).Length2D() > 48 )
		return;

	// if the player doesn't have the suit, or there is no juice left, make the deny noise
	if( ( m_iJuice <= 0 ) || ( !( pActivator->pev->weapons & ( 1 << WEAPON_SUIT ) ) ) )
	{
		if( m_flSoundTime <= gpGlobals->time )
		{
			m_flSoundTime = gpGlobals->time + 0.62f;
			EMIT_SOUND( ENT( pev ), CHAN_ITEM, "items/medshotno1.wav", 1.0f, ATTN_NORM );
		}
		return;
	}

	m_flOffTime = gpGlobals->time + 0.25f;

	// Time to recharge yet?
	if( m_flNextCharge >= gpGlobals->time )
		return;

	// Play the on sound or the looping charging sound
	if( !m_iOn )
	{
		m_iOn++;
		EMIT_SOUND( ENT( pev ), CHAN_ITEM, "items/medshot4.wav", 1.0f, ATTN_NORM );
		m_flSoundTime = gpGlobals->time + 0.56f;
		if( pCanister )
			pCanister->SetDraining( TRUE );
		pev->sequence = LookupSequence( "give_shot" );
		pev->frame = 0;
		ResetSequenceInfo();
	}
	if( ( m_iOn == 1 ) && ( m_flSoundTime <= gpGlobals->time ) )
	{
		m_iOn++;
		EMIT_SOUND( ENT( pev ), CHAN_STATIC, "items/medcharge4.wav", 1.0f, ATTN_NORM );
	}

	// charge the player
	if( ( (CBasePlayer *)pActivator )->m_iHideHUD & HIDEHUD_ALIEN )
	{
		pActivator->TakeDamage( pActivator->pev, pActivator->pev, 1, DMG_GENERIC );
		m_iJuice--;
	}
	else if( pActivator->TakeHealth( 1, DMG_GENERIC ) )
	{
		m_iJuice--;
		if( pCanister )
			pCanister->SetJuice( (int)( m_iJuice / gSkillData.healthchargerCapacity * 100 ) );
	}

	// if there is no juice left, turn it off
	if( m_iJuice <= 0 )
	{
		pev->skin = 1;
		Off();
	}

	// govern the rate of charge
	m_flNextCharge = gpGlobals->time + 0.1f;
}

void CWallHealthNew::Recharge( void )
{
	CWallHealthNewCanister *pCanister = (CWallHealthNewCanister *)(CBaseEntity *)m_hCanister;

	EMIT_SOUND( ENT( pev ), CHAN_ITEM, "items/medshot4.wav", 1.0f, ATTN_NORM );
	m_iJuice = gSkillData.healthchargerCapacity;
	m_flNextReactivate = 0;
	if( pCanister )
		pCanister->SetJuice( 100 );
}

void CWallHealthNew::Off( void )
{
	CWallHealthNewCanister *pCanister = (CWallHealthNewCanister *)(CBaseEntity *)m_hCanister;

	// Stop looping sound.
	if( m_iOn > 1 )
		STOP_SOUND( ENT( pev ), CHAN_STATIC, "items/medcharge4.wav" );

	m_iOn = 0;

	pev->sequence = LookupSequence( "retract_shot" );
	pev->frame = 0;
	ResetSequenceInfo();
	if( pCanister )
		pCanister->SetDraining( FALSE );
	if( ( !m_iJuice ) && ( ( m_flReactivate = g_pGameRules->FlHealthChargerRechargeTime() ) > 0.0f ) )
		m_flNextReactivate = gpGlobals->time + m_flReactivate;

	m_flOffTime = 0;
}

BOOL CWallHealthNew::FindPlayer( void )
{
	TraceResult tr;
	Vector vecSrc, vecEnd;
	BOOL fVisible = TRUE;

	for( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBaseEntity *pPlayer = UTIL_PlayerByIndex( i );

		if( pPlayer && ( pPlayer->pev->origin - pev->origin ).Length() < 96 )
		{
			if( !(CBaseEntity *)m_hPlayer )
			{
				vecSrc = pev->origin + pev->view_ofs;
				vecEnd = pPlayer->EyePosition();
				UTIL_TraceLine( vecSrc, vecEnd, ignore_monsters, ignore_glass, ENT( pev ), &tr );
				if( tr.flFraction != 1.0f )
					fVisible = FALSE;
			}

			if( fVisible )
			{
				m_hPlayer = pPlayer;
				return TRUE;
			}
		}
	}

	m_hPlayer = NULL;
	return FALSE;
}

float CWallHealthNew::VecToYaw( Vector vecDir )
{
	if( vecDir.x == 0 && vecDir.y == 0 && vecDir.z == 0 )
		return pev->angles.y;

	return UTIL_VecToYaw( vecDir );
}

void CWallHealthNew::SetIdealYaws( void )
{
	float flYaw;
	Vector vecSrc;

	if( ( pev->angles.y <= 45 && pev->angles.y >= 0 ) || ( pev->angles.y > 315 && pev->angles.y <= 360 ) )
		vecSrc = pev->origin + Vector( 4, 8, 16 );
	else if( pev->angles.y <= 135 && pev->angles.y > 45 )
		vecSrc = pev->origin + Vector( -8, -4, 16 );
	else if( pev->angles.y <= 225 && pev->angles.y > 135 )
		vecSrc = pev->origin + Vector( -4, -8, 16 );
	else if( pev->angles.y <= 315 && pev->angles.y > 225 )
		vecSrc = pev->origin + Vector( 8, 4, 16 );

	flYaw = VecToYaw( m_hPlayer->pev->origin - vecSrc ) - pev->angles.y;

	if( flYaw > 180 )
		flYaw -= 360;
	if( flYaw < -180 )
		flYaw += 360;

	m_flIdealArmYaw = flYaw;

	if( ( pev->angles.y <= 45 && pev->angles.y >= 0 ) || ( pev->angles.y > 315 && pev->angles.y <= 360 ) )
		vecSrc = pev->origin + Vector( 4, -8, 32 );
	else if( pev->angles.y <= 135 && pev->angles.y > 45 )
		vecSrc = pev->origin + Vector( 8, -4, 32 );
	else if( pev->angles.y <= 225 && pev->angles.y > 135 )
		vecSrc = pev->origin + Vector( -4, 8, 32 );
	else if( pev->angles.y <= 315 && pev->angles.y > 225 )
		vecSrc = pev->origin + Vector( -8, 4, 32 );

	flYaw = VecToYaw( m_hPlayer->pev->origin - vecSrc ) - pev->angles.y;

	if( flYaw > 180 )
		flYaw -= 360;
	if( flYaw < -180 )
		flYaw += 360;

	m_flIdealEyeYaw = flYaw;
}

void CWallHealthNew::SetLights( BOOL fOn )
{
	if( fOn == m_fLightsOn )
		return;

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_ELIGHT );
	WRITE_SHORT( entindex() + 0x1000 );
	WRITE_COORD( pev->origin.x );
	WRITE_COORD( pev->origin.y );
	WRITE_COORD( pev->origin.z );
	WRITE_COORD( 16 );
	WRITE_BYTE( 192 );
	WRITE_BYTE( 192 );
	WRITE_BYTE( 192 );
	WRITE_BYTE( !fOn );
	WRITE_COORD( 0 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_ELIGHT );
	WRITE_SHORT( entindex() + 0x2000 );
	WRITE_COORD( pev->origin.x );
	WRITE_COORD( pev->origin.y );
	WRITE_COORD( pev->origin.z );
	WRITE_COORD( 16 );
	WRITE_BYTE( 192 );
	WRITE_BYTE( 192 );
	WRITE_BYTE( 192 );
	WRITE_BYTE( !fOn );
	WRITE_COORD( 0 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_ELIGHT );
	WRITE_SHORT( entindex() + 0x3000 );
	WRITE_COORD( pev->origin.x );
	WRITE_COORD( pev->origin.y );
	WRITE_COORD( pev->origin.z );
	WRITE_COORD( 8 );
	WRITE_BYTE( 192 );
	WRITE_BYTE( 192 );
	WRITE_BYTE( 192 );
	WRITE_BYTE( !fOn );
	WRITE_COORD( 0 );
	MESSAGE_END();

	m_fLightsOn = fOn;
}

void CWallHealthNew::InitThink( void )
{
	SetThink( &CWallHealthNew::IdleThink );
	pev->nextthink = pev->ltime + 0.1f;
}

void CWallHealthNew::IdleThink( void )
{
	if( m_fRestored && m_fLightsOn )
	{
		m_fLightsOn = FALSE;
		m_fRestored = FALSE;
	}

	DispatchAnimEvents( 0.1f );
	StudioFrameAdvance( 0 );

	if( m_fSequenceFinished )
	{
		if( m_fPlayerIsNear && m_iIdleState == 2 && m_iOn )
		{
			pev->sequence = LookupSequence( "shot_idle" );
			pev->frame = 0;
			ResetSequenceInfo();
		}
		else if( m_fPlayerIsNear && m_iIdleState != 2 && !m_iOn )
		{
			pev->sequence = LookupSequence( "prep_shot" );
			pev->frame = 0;
			ResetSequenceInfo();
			m_iIdleState = 2;
		}
		else if( !m_fPlayerIsNear && m_iIdleState != 1 && !m_iOn )
		{
			pev->sequence = LookupSequence( "still" );
			pev->frame = 0;
			ResetSequenceInfo();
			m_iIdleState = 1;
		}
	}

	if( m_flNextReactivate > 0 && m_flNextReactivate < gpGlobals->time )
		Recharge();

	if( m_flOffTime > 0 && m_flOffTime < gpGlobals->time )
		Off();

	if( m_iJuice > 0 && FindPlayer() )
	{
		if( !m_fPlayerIsNear )
		{
			pev->sequence = LookupSequence( "deploy" );
			pev->frame = 0;
			ResetSequenceInfo();
			m_fPlayerIsNear = TRUE;
			EMIT_SOUND( ENT( pev ), CHAN_ITEM, "items/medshot4.wav", 1.0f, ATTN_NORM );
			m_flSoundTime = gpGlobals->time + 0.56f;
		}

		SetIdealYaws();

		if( m_flIdealArmYaw != m_flCurrentArmYaw )
		{
			if( m_flIdealArmYaw < m_flCurrentArmYaw )
				m_flCurrentArmYaw = m_flCurrentArmYaw - min( m_flCurrentArmYaw - m_flIdealArmYaw, 5 );
			else
				m_flCurrentArmYaw = m_flCurrentArmYaw + min( m_flIdealArmYaw - m_flCurrentArmYaw, 5 );
			m_flCurrentArmYaw = m_flIdealArmYaw;
			SetBoneController( 0, m_flCurrentArmYaw );
		}

		if( m_flIdealEyeYaw != m_flCurrentEyeYaw )
		{
			if( m_flIdealEyeYaw < m_flCurrentEyeYaw )
				m_flCurrentEyeYaw = m_flCurrentEyeYaw - min( m_flCurrentEyeYaw - m_flIdealEyeYaw, 5 );
			else
				m_flCurrentEyeYaw = m_flCurrentEyeYaw + min( m_flIdealEyeYaw - m_flCurrentEyeYaw, 5 );
			m_flCurrentEyeYaw = m_flIdealEyeYaw;
			SetBoneController( 1, m_flCurrentEyeYaw );
		}
	}
	else if( m_fPlayerIsNear )
	{
		m_flIdealArmYaw = 0;
		float flYaw = m_flIdealArmYaw;
		SetBoneController( 0, flYaw );
		pev->sequence = LookupSequence( "retract_arm" );
		pev->frame = flYaw;
		ResetSequenceInfo();
		m_fPlayerIsNear = FALSE;
	}

	pev->nextthink = pev->ltime + 0.1f;
}
