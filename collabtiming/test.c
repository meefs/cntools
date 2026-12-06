#include <stdio.h>

#define CNFG_IMPLEMENTATION
#include "rawdraw_sf.h"
#include "os_generic.h"

void HandleKey( int keycode, int bDown ) { }
void HandleButton( int x, int y, int button, int bDown ) { }
void HandleMotion( int x, int y, int mask ) { }
int HandleDestroy() { return 0; }


int synchafter = 0;
int txfail = 30;

/* GENREAL NOTE
  While this tests, it can also be used to finetune the strategy.  So you can iteratively test the code and see what strategies do well.
  This is how I Tuned the algorithm.
*/
//#define MONITOR_FOR_FINETUNE

// Testing in Microseconds.
#define MAX_CHANNELS 40
#define TARGET_CHANNEL_TIME 40000
#define SEEDPING (TARGET_CHANNEL_TIME/100)

#include "collabtiming.h"

#define TIMERS 2
#define SUBUPDATES 1024
#define TIMECOMPRESSION 10
collabtimer timers[TIMERS];

uint32_t NowUS()
{
	return (OGGetAbsoluteTime()/TIMECOMPRESSION)*1000000;
}

uint32_t CollabRandom()
{
	return rand();
}

void CollabTX( collabtimer * c, int channel, uint32_t marker )
{
	// Called when the collaborator element calls send.
	int i;
	for( i = 0; i < TIMERS; i++ )
	{
		if( (rand()%100) >= txfail && (timers + i != c) && timers[i].channel == channel )
		{
			CollabRXEvent( timers + i, marker );
		}
	}
}

void CollabChannelChange( collabtimer * c, int channel )
{
	// No need to do anything.
}

void ResetCollab()
{
	memset( timers, 0, sizeof(timers) );

	for( int t = 0; t < TIMERS; t++ )
	{
		timers[t].channel = rand()%MAX_CHANNELS;
	}
	static uint64_t totalsa;
	static uint64_t totalres;
	totalsa += synchafter;
	totalres++;
	printf( "SA: %ld/%ld -> %f\n", totalsa, totalres, totalsa/(double)totalres);
	synchafter = 0;
}


int main()
{
	CNFGSetup( "Example App", 1024, 768 );
	uint32_t Now = NowUS();
	uint32_t Last = Now;


	ResetCollab();

	while(CNFGHandleInput())
	{
		CNFGBGColor = 0x000000ff; //Dark Blue Background

		short w, h;
		CNFGClearFrame();
		CNFGGetDimensions( &w, &h );

		//Change color to white.
		CNFGColor( 0xffffffff ); 

		Now = NowUS();
		uint32_t Delta = Now - Last;
		uint32_t dtSub = Delta / SUBUPDATES;

		int synch = 1;

		for( int subUpdate = 0; subUpdate < SUBUPDATES; subUpdate++ )
		{
			Last += dtSub;

			int onch = timers[0].channel;

			for( int i = 0; i < TIMERS; i++ )
			{
				collabtimer * c = timers + i;
				CollabUpdate( c, dtSub );
				if( c->channel != onch || c->confidence < MAX_CHANNELS ) synch = 0;
			}
#ifdef MONITOR_FOR_FINETUNE
			if( synch )
			{
				ResetCollab();
			}
			else
			{
				synchafter += dtSub;
			}
#endif
		}

		CNFGPenX = 1;
		CNFGPenY = 1;
		char cts[1024];
		sprintf( cts, "TX Fail: %d   DT:%3d  DTS:%3d\n", txfail, Delta, dtSub );
		CNFGDrawText( cts, 4 );

		for( int t = 0; t < TIMERS; t++ )
		{
			collabtimer * c = timers + t;
			CNFGPenX = 1;
			CNFGPenY = t * 40 + 40;
			sprintf( cts, "%2d %c Con%2d Ch%2d Remain%8d  R2X%8d", t, c->rxthisframe?'R':' ', c->confidence, c->channel, c->timeRemainingOnChannel, c->timeRemainingBeforeTransmit );
			CNFGDrawText( cts, 4 );
		}

		if( synch )
		{
			CNFGPenY = TIMERS * 40 + 40;
			CNFGDrawText( "SYNCH", 4 );
		}

		//printf( "%d %d\n", (int)(timers[0].timeRemainingOnChannel-timers[1].timeRemainingOnChannel), timers[0].estavgping );
		
		//Display the image and wait for time to display next frame.
		CNFGSwapBuffers();
	}
}

