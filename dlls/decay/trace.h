#pragma once
#if !defined( TRACE_H )
#define TRACE_H

void PF_tracelineNoEnts_DLL( const Vector &v1, const Vector &v2, int fNoMonsters, edict_t *pentToSkip, TraceResult *ptr );

#endif // TRACE_H