#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include <stdio.h>

DECLARE_MESSAGE( m_Button, ButtonHud )

int CHudButton::Init( void )
{
	HOOK_MESSAGE( ButtonHud );

	m_iButtons = 0;
	m_flTime = 0;
	m_iFlags = 0;

	gHUD.AddHudElem( this );

	m_flBlinkTime = 0;
	m_iBlink = 0;

	return 1;
}

void CHudButton::Reset( void )
{
	m_iButtons = 0;
	m_flTime = 0;
	m_iFlags = 0;
	m_flBlinkTime = 0;
	m_iBlink = 0;
}

int CHudButton::VidInit( void )
{
	m_iFlags = 0;
	m_iButtons = 0;
	m_flTime = 0;
	m_flBlinkTime = 0;
	m_iBlink = 0;

	return 1;
}

int CHudButton::MsgFunc_ButtonHud( const char *pszName, int iSize, void *pbuf )
{
	int iButtons;

	BEGIN_READ( pbuf, iSize );
	iButtons = READ_SHORT();
	m_flTime = gHUD.m_flTime + READ_SHORT() * 0.01f;

	m_iButtons = iButtons;
	m_iFlags |= HUD_ACTIVE;

	return 1;
}

/* adaptation of Key_FindBinding to gEngfuncs.Key_LookupBinding */
static const char *FindKey( const char *pszCommand )
{
	if( pszCommand[0] == '+' )
		return gEngfuncs.Key_LookupBinding( pszCommand + 1 );

	return gEngfuncs.Key_LookupBinding( pszCommand );
}

/* adaptation of PS2 Draw: show bound key instead of PS2 sprite for now */
int CHudButton::Draw( float flTime )
{
	const char *keys[14];
	int n, i, j, x, y;

	if( !m_iFlags )
		return 0;

	if( m_flTime <= flTime )
		return 0;

	if( m_flBlinkTime <= flTime )
	{
		m_iBlink++;
		if( m_iBlink >= 3 )
			m_iBlink = 0;
		m_flBlinkTime = flTime + 0.5f;
	}

	n = 0;
	for( j = 0; j < 14; j++ )
		keys[j] = NULL;

	if( !m_iBlink )
		return 0;

	if( m_iButtons & 0x1 )
		keys[n++] = "+attack";
	if( m_iButtons & 0x2 )
		keys[n++] = "+attack2";
	if( m_iButtons & 0x4 )
		keys[n++] = "+forward";
	if( m_iButtons & 0x8 )
		keys[n++] = "+back";
	if( m_iButtons & 0x10 )
		keys[n++] = "+moveleft";
	if( m_iButtons & 0x20 )
		keys[n++] = "+moveright";
	if( m_iButtons & 0x40 )
		keys[n++] = "+jump";
	if( m_iButtons & 0x80 )
		keys[n++] = "+duck";
	if( m_iButtons & 0x100 )
		keys[n++] = "+reload";
	if( m_iButtons & 0x200 )
		keys[n++] = "+use";
	if( m_iButtons & 0x400 )
		keys[n++] = "+alt1";
	if( m_iButtons & 0x800 )
	{
		keys[n++] = "invnext";
		keys[n++] = "invprev";
	}
	if( m_iButtons & 0x1000 )
		keys[n++] = "impulse 100";

	y = 100;
	for( i = 0; i < 14 && keys[i]; i++ )
	{
		const char *pszKey = FindKey( keys[i] );
		char szLine[64];

		if( pszKey )
			snprintf( szLine, sizeof( szLine ), "[%s]", pszKey );
		else
			snprintf( szLine, sizeof( szLine ), "%s", keys[i] );

		x = ScreenWidth / 2 - gHUD.DrawHudStringLen( szLine ) / 2;
		gHUD.DrawHudString( x, y, ScreenWidth, szLine, gHUD.m_iColorR, gHUD.m_iColorG, gHUD.m_iColorB );
		y += gHUD.m_iFontHeight + 2;
	}

	return 0;
}