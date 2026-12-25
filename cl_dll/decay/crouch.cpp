#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"

DECLARE_MESSAGE( m_Crouch, CrouchState )

int CHudCrouch::Init( void )
{
	m_iState = 0;

	HOOK_MESSAGE( CrouchState );

	m_iFlags |= HUD_ACTIVE;

	gHUD.AddHudElem( this );

	return 1;
}

void CHudCrouch::Reset( void )
{
	m_iState = 0;
}

int CHudCrouch::VidInit( void )
{
	int HUD_crouch_on = gHUD.GetSpriteIndex( "crouch_on" );
	int HUD_walk = gHUD.GetSpriteIndex( "walk" );
	int HUD_run = gHUD.GetSpriteIndex( "run" );

	m_hCrouch = gHUD.GetSprite( HUD_crouch_on );
	m_hWalk = gHUD.GetSprite( HUD_walk );
	m_hRun = gHUD.GetSprite( HUD_run );
	m_prcCrouch = &gHUD.GetSpriteRect( HUD_crouch_on );
	m_prcWalk = &gHUD.GetSpriteRect( HUD_walk );
	m_prcRun = &gHUD.GetSpriteRect( HUD_run );
	m_iWidth = m_prcWalk->right - m_prcWalk->left;

	return 1;
}

int CHudCrouch::MsgFunc_CrouchState( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iState = READ_BYTE();

	return 1;
}

int CHudCrouch::Draw( float flTime )
{
	int r, g, b, x, y;

	if( gHUD.m_iHideHUDDisplay & HIDEHUD_ALL )
		return 1;

	if( gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH )
		return 1;

	if( gHUD.m_Message.m_gameTitleTime > 0 )
		return 1;

	if( !( gHUD.m_iWeaponBits & ( 1 << WEAPON_SUIT ) ) )
		return 1;

	if( gHUD.m_iHideHUDDisplay & HIDEHUD_ALIEN )
		return 1;

	r = gHUD.m_iColorR;
	g = gHUD.m_iColorG;
	b = gHUD.m_iColorB;

	ScaleColors( r, g, b, 225 );

	/* Decay FIXME: fix cvar */
	y = ( m_prcCrouch->bottom - m_prcWalk->top ) / 2 + 56;
	x = ScreenWidth - m_iWidth - m_iWidth / 2 - 8;

	switch( m_iState )
	{
	case CROUCH_RUN:
		SPR_Set( m_hRun, r, g, b );
		SPR_DrawAdditive( 0, x, y, m_prcRun );
		break;
	case CROUCH_DUCK:
		SPR_Set( m_hCrouch, r, g, b );
		SPR_DrawAdditive( 0, x, y, m_prcCrouch );
		break;
	default:
		SPR_Set( m_hWalk, r, g, b );
		SPR_DrawAdditive( 0, x, y, m_prcWalk );
		break;
	}

	return 1;
}
