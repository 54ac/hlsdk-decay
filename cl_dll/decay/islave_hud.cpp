#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"

DECLARE_MESSAGE( m_ISlave, ISlaveHud )

int CHudISlave::Init( void )
{
	HOOK_MESSAGE( ISlaveHud );

	gHUD.AddHudElem( this );

	m_iFlags |= HUD_ACTIVE;
	m_iHealth = 100;

	return 1;
}

void CHudISlave::Reset( void )
{
	m_iFlags |= HUD_ACTIVE;
	m_iHealth = gHUD.m_Health.m_iHealth;
}

int CHudISlave::VidInit( void )
{
	m_iFlags |= HUD_ACTIVE;

	m_HUD_center = gHUD.GetSpriteIndex( "islave_center" );
	m_HUD_charged = gHUD.GetSpriteIndex( "islave_charged" );
	m_HUD_inner = gHUD.GetSpriteIndex( "islave_inner" );
	m_HUD_outer = gHUD.GetSpriteIndex( "islave_outer" );
	m_HUD_health = gHUD.GetSpriteIndex( "islave_health" );

	return 1;
}

int CHudISlave::MsgFunc_ISlaveHud( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iState = READ_BYTE();

	m_iFlags |= HUD_ACTIVE;

	return 1;
}

void CHudISlave::DrawCharge( void )
{
	int r = 0x60, g = 0x80, b = 0x10;
	wrect_t rc;
	int y, x;

	switch( m_iState )
	{
	case 3:
		rc = gHUD.GetSpriteRect( m_HUD_charged );
		x = ScreenWidth / 2 - ( rc.right - rc.left ) / 2;
		y = ScreenHeight / 2 - ( rc.bottom - rc.top ) / 2;
		SPR_Set( gHUD.GetSprite( m_HUD_charged ), 255, 0, 0 );
		SPR_DrawAdditive( 0, x, y, &rc );
	case 1:
		rc = gHUD.GetSpriteRect( m_HUD_inner );
		y = ScreenHeight / 2 - ( rc.bottom - rc.top ) / 2;
		y -= 2;
		x = ScreenWidth / 2 - ( rc.right - rc.left ) / 2;
		SPR_Set( gHUD.GetSprite( m_HUD_inner ), 0x60, 0x80, 0x10 );
		SPR_DrawAdditive( 0, x, y, &rc );
	case 2:
		rc = gHUD.GetSpriteRect( m_HUD_outer );
		y = ScreenHeight / 2 - ( rc.bottom - rc.top ) / 2;
		y -= 2;
		x = ScreenWidth / 2 - ( rc.right - rc.left ) / 2;
		SPR_Set( gHUD.GetSprite( m_HUD_outer ), 0x60, 0x80, 0x10 );
		SPR_DrawAdditive( 0, x, y, &rc );
	case 0:
		if( m_iState == 3 )
		{
			r = 255;
			b = 0;
			g = 0;
		}
		rc = gHUD.GetSpriteRect( m_HUD_center );
		x = ScreenWidth / 2 - ( rc.right - rc.left ) / 2;
		y = ScreenHeight / 2 - ( rc.bottom - rc.top ) / 2;
		SPR_Set( gHUD.GetSprite( m_HUD_center ), r, g, b );
		SPR_DrawAdditive( 0, x, y, &rc );
		break;
	}
}

int CHudISlave::Draw( float fTime )
{
	wrect_t rc;
	int x, y;
	float flWidth, flCut;

	if( !( gHUD.m_iHideHUDDisplay & HIDEHUD_ALIEN ) )
		return 0;

	DrawCharge();

	y = ScreenHeight - gHUD.m_iFontHeight - gHUD.m_iFontHeight / 2;

	m_iHealth = gHUD.m_Health.m_iHealth;

	rc = gHUD.GetSpriteRect( m_HUD_health );
	x = ScreenWidth / 2 - ( rc.right - rc.left ) / 2;
	SPR_Set( gHUD.GetSprite( m_HUD_health ), 0x30, 0x40, 0x08 );
	SPR_DrawAdditive( 0, x, y, &rc );

	flWidth = rc.right - rc.left;
	flCut = m_iHealth * 0.01f;
	flCut = flWidth - flCut * flWidth;
	if( flCut == flWidth )
		return 0;

	flCut *= 0.5f;
	rc.left += (int)flCut;
	x += (int)flCut;
	rc.right -= (int)flCut;

	SPR_Set( gHUD.GetSprite( m_HUD_health ), 0x60, 0x80, 0x10 );
	SPR_DrawAdditive( 0, x, y, &rc );

	return 0;
}
