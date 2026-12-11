#pragma once
#if !defined( DECAY_GAMERULES_H )
#define DECAY_GAMERULES_H

#include "gamerules.h"

class CItem;

class CHalfLifeDecay : public CHalfLifeMultiplay
{
public:
	CHalfLifeDecay();

	int AddPlayer( CBasePlayer *pPlayer );
	int FindPlayer( CBasePlayer *pPlayer );
	virtual CBaseEntity *GetCoopPlayer( int iPlayerIndex );
	void RemovePlayer( CBasePlayer *pPlayer );
	void CreateAIPlayer( void );
	void SwapPlayers( CBasePlayer *pA, CBasePlayer *pB );
	void CoopSwitch( void );
	BOOL ReplaceAIPlayer( Vector &vecOrigin, Vector &vecAngles, CBasePlayer *pPlayer );

	virtual BOOL IsDeathmatchRules( void );
	virtual BOOL IsDeathmatch( void );
	virtual BOOL IsMultiplayer( void );
	virtual void RefreshSkillData( void );
	virtual void Think( void );
	virtual BOOL ClientCommand( CBasePlayer *pPlayer, const char *pcmd );
	virtual void PlayerSpawn( CBasePlayer *pPlayer );
	virtual void InitHUD( CBasePlayer *pl );
	virtual BOOL ClientConnected( edict_t *pEntity, const char *pszName, const char *pszAddress, char szRejectReason[128] );
	virtual void ClientDisconnected( edict_t *pClient );
	virtual void UpdateGameMode( CBasePlayer *pPlayer );
	virtual void DeathNotice( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pevInflictor );
	virtual void PlayerKilled( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor );
	virtual void MonsterKilled( CBaseEntity *pVictim, entvars_t *pKiller, entvars_t *pevInflictor );
	virtual BOOL IsTeamplay( void );
	virtual BOOL FPlayerCanTakeDamage( CBasePlayer *pPlayer, CBaseEntity *pAttacker );
	virtual void PlayerThink( CBasePlayer *pPlayer );
	virtual int PlayerRelationship( CBaseEntity *pPlayer, CBaseEntity *pTarget );
	virtual BOOL ShouldAutoAim( CBasePlayer *pPlayer, edict_t *target );
	virtual int IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled );
	virtual int IPointsForMonsterKill( CBasePlayer *pAttacker, CBaseEntity *pKilled );
	virtual float FlPlayerFallDamage( CBasePlayer *pPlayer );
	virtual BOOL FPlayerCanRespawn( CBasePlayer *pPlayer );
	virtual float FlPlayerSpawnTime( CBasePlayer *pPlayer );
	virtual float FlWeaponRespawnTime( CBasePlayerItem *pWeapon );
	virtual float FlWeaponTryRespawn( CBasePlayerItem *pWeapon );
	virtual int WeaponShouldRespawn( CBasePlayerItem *pWeapon );
	virtual int ItemShouldRespawn( CItem *pItem );
	virtual float FlItemRespawnTime( CItem *pItem );
	virtual int AmmoShouldRespawn( CBasePlayerAmmo *pAmmo );
	virtual float FlAmmoRespawnTime( CBasePlayerAmmo *pAmmo );
	virtual float FlHealthChargerRechargeTime( void );
	virtual float FlHEVChargerRechargeTime( void );
	virtual int DeadPlayerWeapons( CBasePlayer *pPlayer );
	virtual BOOL FAllowMonsters( void );
	virtual edict_t *GetPlayerSpawnSpot( CBasePlayer *pPlayer );
	virtual BOOL FAllowFlashlight( void );
	virtual const char *GetGameDescription( void ) { return "HL Coopplay"; }
	virtual BOOL PlayTextureSounds( void ) { return TRUE; }

	BOOL m_DisableDeathMessages;
	BOOL m_DisableDeathPenalty;
	unsigned char m_rgPlayers[2];
	int m_iSwitchState;
	int m_iNumPlayers;
	int m_iNumAIPlayers;
	BOOL m_fUseSpawnSpot;
	Vector m_vecSpawnOrigin;
	Vector m_vecSpawnAngles;
	BOOL m_fAIPlayersCreated;
	float m_flAIPlayerTime;
	BOOL m_fUpdateBodies;
};

#endif // DECAY_GAMERULES_H