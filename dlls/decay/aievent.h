#pragma once
#if !defined( AIEVENT_H )
#define AIEVENT_H

#include "scripted.h"

class CAIEvent : public CCineAI
{
public:
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void SequenceDone( CBaseMonster *pMonster );

	int m_iEventType;
	float m_flAngleRange;
	int m_iAnimCount;
	int m_iCount;
	int m_iProbability;
	string_t m_iszUseTarget;
	BYTE m_fActive;
};

#endif // AIEVENT_H