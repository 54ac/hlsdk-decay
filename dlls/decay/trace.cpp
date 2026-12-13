// PC lacks g_engfuncs.pfnTraceLineNoEnts from PS2 so we have to do it the hard way

#include "extdll.h"
#include "util.h"
#include "com_model.h"
#include "trace.h"

#define DIST_EPSILON ( 0.03125f )

typedef struct
{
	Vector boxmins;
	Vector boxmaxs;
	Vector mins2;
	Vector maxs2;
	Vector start;
	Vector end;
	trace_t trace;
	short type;
	short ignoretrans;
	edict_t *passedict;
} moveclip_t;

static hull_t sv_box_hull;
static dclipnode_t sv_box_clipnodes[6];
static mplane_t sv_box_planes[6];
static bool sv_box_hull_init = false;

static void SV_InitBoxHull( void )
{
	int i;
	int side;

	sv_box_hull.clipnodes = sv_box_clipnodes;
	sv_box_hull.planes = sv_box_planes;
	sv_box_hull.firstclipnode = 0;
	sv_box_hull.lastclipnode = 5;

	for( i = 0; i < 6; i++ )
	{
		sv_box_clipnodes[i].planenum = i;

		side = i & 1;

		sv_box_clipnodes[i].children[side] = CONTENTS_EMPTY;
		if( i != 5 )
			sv_box_clipnodes[i].children[side ^ 1] = i + 1;
		else
			sv_box_clipnodes[i].children[side ^ 1] = CONTENTS_SOLID;

		sv_box_planes[i].type = i >> 1;
		sv_box_planes[i].normal[i >> 1] = 1;
	}

	sv_box_hull_init = true;
}

static hull_t *SV_HullForBox( const Vector &mins, const Vector &maxs )
{
	if( !sv_box_hull_init )
		SV_InitBoxHull();

	sv_box_planes[0].dist = maxs[0];
	sv_box_planes[1].dist = mins[0];
	sv_box_planes[2].dist = maxs[1];
	sv_box_planes[3].dist = mins[1];
	sv_box_planes[4].dist = maxs[2];
	sv_box_planes[5].dist = mins[2];

	return &sv_box_hull;
}

static int SV_HullPointContents( hull_t *hull, int num, const Vector &p )
{
	float d;
	dclipnode_t *node;
	mplane_t *plane;

	while( num >= 0 )
	{
		if( num < hull->firstclipnode || num > hull->lastclipnode )
		{
			ALERT( at_error, "SV_HullPointContents: bad node number\n" );
			return CONTENTS_EMPTY;
		}

		node = hull->clipnodes + num;
		plane = hull->planes + node->planenum;

		d = p[plane->type] - plane->dist;

		if( d < 0 )
			num = node->children[1];
		else
			num = node->children[0];
	}

	return num;
}

static qboolean SV_RecursiveHullCheck( hull_t *hull, int num, float p1f, float p2f, const Vector &p1, const Vector &p2, trace_t *trace )
{
	dclipnode_t *node;
	mplane_t *plane;
	float t1, t2;
	float frac;
	Vector mid;
	int side;
	float midf;

	if( num < 0 )
	{
		if( num != CONTENTS_SOLID )
		{
			trace->allsolid = false;
			if( num == CONTENTS_EMPTY )
				trace->inopen = true;
		}
		else
		{
			trace->startsolid = true;
		}
		return true;
	}

	if( num < hull->firstclipnode || num > hull->lastclipnode || !hull->planes )
	{
		ALERT( at_error, "SV_RecursiveHullCheck: bad node number\n" );
		return false;
	}

	node = hull->clipnodes + num;
	plane = hull->planes + node->planenum;

	t1 = p1[plane->type] - plane->dist;
	t2 = p2[plane->type] - plane->dist;

	if( t1 >= 0 && t2 >= 0 )
		return SV_RecursiveHullCheck( hull, node->children[0], p1f, p2f, p1, p2, trace );
	if( t1 < 0 && t2 < 0 )
		return SV_RecursiveHullCheck( hull, node->children[1], p1f, p2f, p1, p2, trace );

	if( t1 < 0 )
		frac = ( t1 + DIST_EPSILON ) / ( t1 - t2 );
	else
		frac = ( t1 - DIST_EPSILON ) / ( t1 - t2 );
	if( frac < 0 )
		frac = 0;
	if( frac > 1 )
		frac = 1;

	midf = p1f + ( p2f - p1f ) * frac;
	mid = p1 + ( p2 - p1 ) * frac;

	side = ( t1 < 0 );

	if( !SV_RecursiveHullCheck( hull, node->children[side], p1f, midf, p1, mid, trace ) )
		return false;

	if( SV_HullPointContents( hull, node->children[side ^ 1], mid ) != CONTENTS_SOLID )
		return SV_RecursiveHullCheck( hull, node->children[side ^ 1], midf, p2f, mid, p2, trace );

	if( trace->allsolid )
		return false;

	if( !side )
	{
		trace->plane.normal = plane->normal;
		trace->plane.dist = plane->dist;
	}
	else
	{
		trace->plane.normal = -plane->normal;
		trace->plane.dist = -plane->dist;
	}

	while( SV_HullPointContents( hull, hull->firstclipnode, mid ) == CONTENTS_SOLID )
	{
		frac -= 0.1f;
		if( frac < 0 )
		{
			trace->fraction = midf;
			trace->endpos = mid;
			ALERT( at_console, "backup past 0\n" );
			return false;
		}
		midf = p1f + ( p2f - p1f ) * frac;
		mid = p1 + ( p2 - p1 ) * frac;
	}

	trace->fraction = midf;
	trace->endpos = mid;

	return false;
}

static void SV_MoveBounds( const Vector &start, const Vector &mins, const Vector &maxs, const Vector &end, Vector &boxmins, Vector &boxmaxs )
{
	int i;

	for( i = 0; i < 3; i++ )
	{
		if( end[i] > start[i] )
		{
			boxmins[i] = start[i] + mins[i] - 1;
			boxmaxs[i] = end[i] + maxs[i] + 1;
		}
		else
		{
			boxmins[i] = end[i] + mins[i] - 1;
			boxmaxs[i] = start[i] + maxs[i] + 1;
		}
	}
}

static trace_t SV_ClipMoveToEntityNoStudio( edict_t *ent, const Vector &start, const Vector &mins, const Vector &maxs, const Vector &end )
{
	trace_t trace = {};
	trace.fraction = 1.0f;
	trace.allsolid = true;
	trace.endpos = end;

	hull_t *hull = SV_HullForBox( ent->v.mins - maxs, ent->v.maxs - mins );

	SV_RecursiveHullCheck( hull, hull->firstclipnode, 0, 1, start - ent->v.origin,
	                       end - ent->v.origin, &trace );

	if( trace.fraction != 1.0f )
		trace.endpos = start + ( end - start ) * trace.fraction;

	if( trace.fraction < 1.0f || trace.startsolid )
		trace.ent = ent;

	return trace;
}

static void SV_ClipToLinksNoStudio( moveclip_t *clip )
{
	edict_t *touch;
	trace_t trace;

	touch = g_engfuncs.pfnPEntityOfEntIndex( 1 );
	if( !touch )
		return;

	for( int i = 1; i < gpGlobals->maxEntities; i++, touch++ )
	{
		if( touch->free )
			continue;

		if( touch->v.solid == SOLID_NOT )
			continue;
		if( touch == clip->passedict )
			continue;
		if( touch->v.solid == SOLID_TRIGGER || touch->v.solid == SOLID_BSP || touch->v.movetype == MOVETYPE_PUSHSTEP )
			continue;

		if( clip->ignoretrans && touch->v.rendermode != kRenderNormal && !( touch->v.flags & FL_WORLDBRUSH ) )
			continue;

		if( clip->boxmins[0] > touch->v.absmax[0] || clip->boxmins[1] > touch->v.absmax[1] || clip->boxmins[2] > touch->v.absmax[2] || clip->boxmaxs[0] < touch->v.absmin[0] || clip->boxmaxs[1] < touch->v.absmin[1] || clip->boxmaxs[2] < touch->v.absmin[2] )
			continue;

		if( clip->passedict && clip->passedict->v.size[0] != 0 && touch->v.size[0] == 0 )
			continue;

		if( clip->trace.allsolid )
			return;

		if( clip->passedict )
		{
			if( touch->v.owner == clip->passedict )
				continue;
			if( clip->passedict->v.owner == touch )
				continue;
		}

		if( touch->v.flags & FL_MONSTER )
			trace = SV_ClipMoveToEntityNoStudio( touch, clip->start, clip->mins2, clip->maxs2, clip->end );
		else
			trace = SV_ClipMoveToEntityNoStudio( touch, clip->start, g_vecZero, g_vecZero, clip->end );

		if( trace.allsolid || trace.startsolid || trace.fraction < clip->trace.fraction )
		{
			trace.ent = touch;
			if( clip->trace.startsolid )
			{
				clip->trace = trace;
				clip->trace.startsolid = true;
			}
			else
			{
				clip->trace = trace;
			}
		}
	}
}

static trace_t SV_MoveNoStudio( const Vector &start, const Vector &end, int type, edict_t *passedict )
{
	moveclip_t clip = {};
	Vector worldEndPoint;
	float worldFraction;
	TraceResult worldTr;

	// only engine can access sv.models - fallback to UTIL_TraceLine
	UTIL_TraceLine( start, end, ignore_monsters, ( ( type >> 8 ) ? ignore_glass : dont_ignore_glass ), passedict,
	                &worldTr );

	clip.trace.allsolid = ( worldTr.fAllSolid != 0 );
	clip.trace.startsolid = ( worldTr.fStartSolid != 0 );
	clip.trace.inopen = ( worldTr.fInOpen != 0 );
	clip.trace.inwater = ( worldTr.fInWater != 0 );
	clip.trace.fraction = worldTr.flFraction;
	clip.trace.endpos = worldTr.vecEndPos;
	clip.trace.plane.normal = worldTr.vecPlaneNormal;
	clip.trace.plane.dist = worldTr.flPlaneDist;
	clip.trace.ent = worldTr.pHit;
	clip.trace.hitgroup = worldTr.iHitgroup;

	if( clip.trace.fraction == 0.0f || clip.trace.allsolid || ( type & 0xFF ) == ignore_monsters )
		return clip.trace;

	worldEndPoint = clip.trace.endpos;
	worldFraction = clip.trace.fraction;
	clip.trace.fraction = 1.0f;
	clip.type = type & 0xFF;
	clip.ignoretrans = type >> 8;
	clip.passedict = passedict;
	clip.end = worldEndPoint;
	clip.start = start;

	if( clip.type == missile )
	{
		clip.mins2 = Vector( -15.0f, -15.0f, -15.0f );
		clip.maxs2 = Vector( 15.0f, 15.0f, 15.0f );
	}

	SV_MoveBounds( start, clip.mins2, clip.maxs2, worldEndPoint, clip.boxmins, clip.boxmaxs );
	SV_ClipToLinksNoStudio( &clip );

	clip.trace.fraction *= worldFraction;
	return clip.trace;
}

// technically this should be PF_tracelineNoStudio_DLL
void PF_tracelineNoEnts_DLL( const Vector &v1, const Vector &v2, int fNoMonsters, edict_t *pentToSkip, TraceResult *ptr )
{
	trace_t trace = SV_MoveNoStudio( v1, v2, fNoMonsters, pentToSkip ? pentToSkip : g_engfuncs.pfnPEntityOfEntIndex( 0 ) );
	edict_t *pEnt = trace.ent ? trace.ent : g_engfuncs.pfnPEntityOfEntIndex( 0 );

	gpGlobals->trace_allsolid = (float)trace.allsolid;
	gpGlobals->trace_startsolid = (float)trace.startsolid;
	gpGlobals->trace_inopen = (float)trace.inopen;
	gpGlobals->trace_inwater = (float)trace.inwater;
	gpGlobals->trace_fraction = trace.fraction;
	gpGlobals->trace_endpos = trace.endpos;
	gpGlobals->trace_plane_normal = trace.plane.normal;
	gpGlobals->trace_plane_dist = trace.plane.dist;
	gpGlobals->trace_ent = pEnt;
	gpGlobals->trace_hitgroup = trace.hitgroup;
	gpGlobals->trace_flags = 0;

	ptr->fAllSolid = trace.allsolid;
	ptr->fStartSolid = trace.startsolid;
	ptr->fInOpen = trace.inopen;
	ptr->fInWater = trace.inwater;
	ptr->flFraction = trace.fraction;
	ptr->flPlaneDist = trace.plane.dist;
	ptr->pHit = pEnt;
	ptr->vecEndPos = trace.endpos;
	ptr->vecPlaneNormal = trace.plane.normal;
	ptr->iHitgroup = trace.hitgroup;
}