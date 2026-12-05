#ifndef _COLLABTIMING_H
#define _COLLABTIMING_H

#include <stdint.h>

typedef struct collabtimer_t
{
	// Gets updated by update event.
	int channel;
	int confidence;
	int rxthisframe;
	int txthisframe;
	uint32_t estavgping;
	uint32_t estavgpingBig;

	uint32_t timeRemainingOnChannel;
	uint32_t timeRemainingBeforeTransmit;
} collabtimer;

// You must implement:
uint32_t CollabRandom(); // Doesn't have to be good, but should be uniform up to about 3x your TARGET_CHANNEL_TIME
void CollabTX( collabtimer * c, int channel, uint32_t marker );
void CollabChannelChange( collabtimer * c, int channel );
// SEEDPING (Rough ping guess for your system)
// TARGET_CHANNEL_TIME << Math will work out better if this is a power-of-2.
// MAX_CHANNELS

// If you want to have two units in sync, for instance for an antenna test, disable SUPPORT_SNOOKER.
// If you want to have many units in a network that all get on the same page, enable SUPPORT_SNOOKER.

// You must call:
void CollabUpdate( collabtimer * c, uint32_t deltaTime );
void CollabRXEvent( collabtimer * c, uint32_t timeMarker );

void CollabUpdate( collabtimer * c, uint32_t deltaTime )
{
	int32_t remain = (c->timeRemainingOnChannel -= deltaTime);

	if( remain < 0 )
	{
		if( !c->rxthisframe )
		{
			if( c->confidence ) c->confidence--;
		}
		else
		{
			c->rxthisframe = 0;
		}

		// TODO: Update ping with est avg ping big.

		uint32_t advance = TARGET_CHANNEL_TIME;
		uint32_t collabAddRandAmount = CollabRandom() % (TARGET_CHANNEL_TIME-1); //TODO Play with this.
		if( !c->confidence ) advance += (TARGET_CHANNEL_TIME / 2) + collabAddRandAmount;
		c->timeRemainingOnChannel += advance;
		c->timeRemainingBeforeTransmit = (TARGET_CHANNEL_TIME / 4) + collabAddRandAmount / 2;
		c->txthisframe = 0;

		if( c->confidence )
		{
			c->channel++;
			if( c->channel >= MAX_CHANNELS ) c->channel = 0;
		}
		else
		{
			c->channel = CollabRandom() % MAX_CHANNELS;
		}

#ifdef SUPPORT_SNOOKER
		// Snooker?
		CollabTX( c, CollabRandom() % MAX_CHANNELS, 0x80000000 | c->channel );
#endif

		CollabChannelChange( c, c->channel );
	}

	int32_t txremain = (c->timeRemainingBeforeTransmit -= deltaTime);
	if( txremain < 0 )
	{
		c->timeRemainingBeforeTransmit = TARGET_CHANNEL_TIME*4;

		// Send!
		CollabTX( c, c->channel, remain );

		c->txthisframe = 1;
	}
}

void CollabRXEvent( collabtimer * c, uint32_t pairMarker )
{
#ifdef SUPPORT_SNOOKER
	uint32_t pmvalue = (pairMarker & 0x7fffffff);
	int isSnooker = pairMarker >> 31;
	uint32_t pmtime = pmvalue + c->estavgping;
	if( isSnooker )
	{
		c->channel = pmvalue;
		c->timeRemainingOnChannel = TARGET_CHANNEL_TIME;
		if( c->confidence < MAX_CHANNELS / 2 ) c->confidence = MAX_CHANNELS / 2;
		return;
	}
#else
	uint32_t pmtime = pairMarker + c->estavgping;
#endif
	if( c->confidence == 0 )
	{
		c->estavgping = SEEDPING;
		c->timeRemainingOnChannel = pmtime;
		c->confidence = MAX_CHANNELS*2;
	}
	else
	{
		int disagree = pmtime - c->timeRemainingOnChannel;
		disagree >>= 1;
		c->timeRemainingOnChannel += disagree;
		c->confidence = MAX_CHANNELS*2;
	}
	c->rxthisframe = 1;
	if( !c->txthisframe )
	{
		c->timeRemainingBeforeTransmit = c->timeRemainingOnChannel - (TARGET_CHANNEL_TIME / 4) - (CollabRandom() % (TARGET_CHANNEL_TIME-1))/2;
	}
}



#endif

