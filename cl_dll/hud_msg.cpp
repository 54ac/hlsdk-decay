/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
//
//  hud_msg.cpp
//

#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "r_efx.h"
#include "com_weapons.h"

#define MAX_CLIENTS 32

extern BEAM *pBeam;
extern BEAM *pBeam2;
extern TEMPENTITY *pFlare;	// Vit_amiN

extern float g_lastFOV;			// Vit_amiN

/// USER-DEFINED SERVER MESSAGE HANDLERS

int CHud::MsgFunc_ResetHUD( const char *pszName, int iSize, void *pbuf )
{
	ASSERT( iSize == 0 );

	// clear all hud data
	HUDLIST *pList = m_pHudList;

	while( pList )
	{
		if( pList->p )
			pList->p->Reset();
		pList = pList->pNext;
	}

	// reset sensitivity
	m_flMouseSensitivity = 0;

	// reset concussion effect
	m_iConcussionEffect = 0;

	// Vit_amiN: reset the FOV
	m_iFOV = 0;	// default_fov
	g_lastFOV = 0.0f;
	m_inScope = false;

	return 1;
}

void CAM_ToFirstPerson( void );

void CHud::MsgFunc_ViewMode( const char *pszName, int iSize, void *pbuf )
{
	CAM_ToFirstPerson();
}

void CHud::MsgFunc_InitHUD( const char *pszName, int iSize, void *pbuf )
{
	// prepare all hud data
	HUDLIST *pList = m_pHudList;

	while( pList )
	{
		if( pList->p )
			pList->p->InitHUDData();
		pList = pList->pNext;
	}

	//Probably not a good place to put this.
	pBeam = pBeam2 = NULL;
	pFlare = NULL;	// Vit_amiN: clear egon's beam flare
}

int CHud::MsgFunc_GameMode( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	/* Decay */
	g_iGameMode = READ_BYTE();
	m_Teamplay = ( g_iGameMode & 1 ) ? 1 : 0;

	if( m_Teamplay )
		ClientCmd( "richpresence_gamemode Teamplay\n" );
	else
		ClientCmd( "richpresence_gamemode\n" );
	ClientCmd( "richpresence_update\n" );
	return 1;
}

int CHud::MsgFunc_Damage( const char *pszName, int iSize, void *pbuf )
{
	int		armor, blood;
	Vector	from;
	int		i;
	float	count;

	BEGIN_READ( pbuf, iSize );
	armor = READ_BYTE();
	blood = READ_BYTE();

	for( i = 0; i < 3; i++)
		from[i] = READ_COORD();

	count = ( blood * 0.5 ) + ( armor * 0.5 );

	if( count < 10 )
		count = 10;

	// TODO: kick viewangles,  show damage visually
	return 1;
}

int CHud::MsgFunc_Concuss( const char *pszName, int iSize, void *pbuf )
{
	int r, g, b;
	BEGIN_READ( pbuf, iSize );
	m_iConcussionEffect = READ_BYTE();
	if( m_iConcussionEffect )
	{
		UnpackRGB( r, g, b, RGB_YELLOWISH );	// Vit_amiN: fixed
		this->m_StatusIcons.EnableIcon( "dmg_concuss", r, g, b );
	}
	else
		this->m_StatusIcons.DisableIcon( "dmg_concuss" );
	return 1;
}

/* Decay */

int CHud::MsgFunc_HudColor( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iColorR = READ_BYTE();
	m_iColorG = READ_BYTE();
	m_iColorB = READ_BYTE();

	return 1;
}

static void ExtremeFunnelParticles( vec3_t org, int random, int density, vec3_t angles )
{
	int i, j, step, size;
	particle_t *p;
	float vel, dist;
	vec3_t dir, dest, pos, forward, right, up, v1, v2, v3, tmp, tmp2;

	AngleVectors( angles, forward, right, up );

	if( density == 255 )
		step = 318;
	else
		step = density * 2;
	if( step <= 0 )
		step = 1;

	size = density * 3;
	if( density == 1 )
		size = 2;

	for( i = -size; i <= size; i += step )
	{
		for( j = -size; j <= size; j += step )
		{
			p = gEngfuncs.pEfxAPI->R_AllocParticle( NULL );
			if( !p )
				return;

			if( random )
			{
				pos[0] = org[0] + gEngfuncs.pfnRandomFloat( -60, 60 );
				pos[1] = org[1] + gEngfuncs.pfnRandomFloat( -60, 60 );
				pos[2] = org[2] + gEngfuncs.pfnRandomFloat( -60, 60 );
				VectorCopy( pos, p->org );

				dest[0] = pos[0] + i + gEngfuncs.pfnRandomFloat( -500, 500 );
				dest[1] = pos[1] + j + gEngfuncs.pfnRandomFloat( -500, 500 );
				dest[2] = pos[2] + gEngfuncs.pfnRandomFloat( -500, 0 );

				VectorScale( forward, gEngfuncs.pfnRandomFloat( 0, 500 ), v1 );
				VectorScale( right, gEngfuncs.pfnRandomFloat( -500, 500 ), v2 );
				VectorScale( up, gEngfuncs.pfnRandomFloat( -500, 500 ), v3 );
				VectorAdd( v1, v2, tmp );
				VectorAdd( tmp, v3, tmp2 );
				VectorAdd( tmp2, pos, dest );

				vel = dest[2] / 8;
				VectorSubtract( dest, p->org, dir );
			}
			else
			{
				p->org[0] = org[0] + i;
				p->org[1] = org[1] + j;
				p->org[2] = org[2] + gEngfuncs.pfnRandomFloat( -800, 800 );

				VectorSubtract( org, p->org, dir );
				vel = p->org[2] / 8;
			}

			p->color = 244;
			p->packedColor = 0;
			p->type = pt_static;

			dist = VectorNormalize( dir );
			if( vel < 64 )
				vel = 64;
			vel += gEngfuncs.pfnRandomFloat( 64, 178 );
			VectorScale( dir, vel, p->vel );
			p->die = gEngfuncs.GetClientTime() + dist / vel;
		}
	}
}

static void ExtremeFunnelSprites( vec3_t org, int modelIndex, int reverse, int density, vec3_t angles )
{
	TEMPENTITY *pTemp;
	int i, j, size, step;
	float vel, dist;
	vec3_t dir, dest2, dest, start, velVec;
	vec3_t forward, right, up;
	vec3_t vf, vr, vu, vfr, vfru;

	AngleVectors( angles, forward, right, up );

	size = density * 2;
	if( density != 255 )
		step = density * 4;
	else
		step = 127;
	if( density == 1 )
		step = size * 10;
	if( step <= 0 )
		step = 1;

	if( !modelIndex )
	{
		gEngfuncs.Con_Printf( "No modelindex for funnel!!\n" );
		return;
	}

	for( i = -size; i <= size; i += step )
	{
		for( j = -size; j <= size; j += step )
		{
			if( reverse )
			{
				dest[0] = org[0] + gEngfuncs.pfnRandomFloat( -60, 60 );
				dest[1] = org[1] + gEngfuncs.pfnRandomFloat( -60, 60 );
				dest[2] = org[2] + gEngfuncs.pfnRandomFloat( -60, 60 );
				VectorCopy( org, start );
				dest2[0] = dest[0] + i + gEngfuncs.pfnRandomFloat( -500, 500 );
				dest2[1] = dest[1] + j + gEngfuncs.pfnRandomFloat( -500, 500 );
				dest2[2] = dest[2] + gEngfuncs.pfnRandomFloat( -500, 0 );
				VectorScale( forward, gEngfuncs.pfnRandomFloat( 0, 500 ), vf );
				VectorScale( right, gEngfuncs.pfnRandomFloat( -500, 500 ), vr );
				VectorScale( up, gEngfuncs.pfnRandomFloat( -500, 500 ), vu );
				VectorAdd( vf, vr, vfr );
				VectorAdd( vfr, vu, vfru );
				VectorAdd( vfru, dest, dest2 );
				VectorSubtract( dest2, start, dir );
				vel = dest2[2] / 8;
			}
			else
			{
				start[0] = org[0] + i;
				start[1] = org[1] + j;
				start[2] = org[2] + gEngfuncs.pfnRandomFloat( -400, 400 );
				VectorSubtract( org, start, dir );
				vel = start[2] / 8;
			}

			dist = VectorNormalize( dir );
			if( vel < 64 )
				vel = 64;
			vel += gEngfuncs.pfnRandomFloat( 64, 178 );
			VectorScale( dir, vel, velVec );

			pTemp = gEngfuncs.pEfxAPI->R_TempSprite( start, velVec, 1.0f, modelIndex, kRenderTransAdd, kRenderFxNoDissipation, 200.0f / 255.0f, dist / vel - 0.5f, FTENT_ROTATE | FTENT_FADEOUT );

			if( !pTemp )
				return;

			pTemp->entity.curstate.framerate = gEngfuncs.pfnRandomFloat( 0.1f, 0.4f );
			pTemp->fadeSpeed = 2.0f;
		}
	}
}

int CHud::MsgFunc_ExtFunnel( const char *pszName, int iSize, void *pbuf )
{
	vec3_t org, angles;
	int modelIndex, reverse, density;

	BEGIN_READ( pbuf, iSize );
	org[0] = READ_COORD();
	org[1] = READ_COORD();
	org[2] = READ_COORD();
	angles[0] = READ_COORD();
	angles[1] = READ_COORD();
	angles[2] = READ_COORD();
	modelIndex = READ_SHORT();
	reverse = READ_SHORT();
	density = READ_SHORT();

	ExtremeFunnelParticles( org, reverse, density, angles );
	ExtremeFunnelSprites( org, modelIndex, reverse, density, angles );

	return 1;
}