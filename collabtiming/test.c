#include <stdio.h>

#define CNFG_IMPLEMENTATION
#include "rawdraw_sf.h"
#include "os_generic.h"

void HandleKey( int keycode, int bDown ) { }
void HandleButton( int x, int y, int button, int bDown ) { }
void HandleMotion( int x, int y, int mask ) { }
int HandleDestroy() { return 0; }


int txfail = 40;

// Testing in Microseconds.
#define MAX_CHANNELS 40
#define TARGET_CHANNEL_TIME 4000
#define SEEDPING (TARGET_CHANNEL_TIME/100)
#define SUPPORT_SNOOKER

#include "collabtiming.h"

#define TIMERS 2
#define SUBUPDATES 16
#define TIMECOMPRESSION 100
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




int main()
{
	CNFGSetup( "Example App", 1024, 768 );
	uint32_t Now = NowUS();
	uint32_t Last = Now;

	for( int t = 0; t < TIMERS; t++ )
	{
		timers[t].channel = rand()%MAX_CHANNELS;
	}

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

		for( int subUpdate = 0; subUpdate < SUBUPDATES; subUpdate++ )
		{
			Last += dtSub;

			for( int i = 0; i < TIMERS; i++ )
			{
				CollabUpdate( timers + i, dtSub );
			}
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
#if 0

		CNFGPenX = 1; CNFGPenY = 1;
		CNFGDrawText( "Hello, World", 2 );
		//Draw a white pixel at 30, 30 
		CNFGTackPixel( 30, 30 );         

		//Draw a line from 50,50 to 100,50
		CNFGTackSegment( 50, 50, 100, 50 );

		//Dark Red Color Select
		CNFGColor( 0x800000FF ); 

		//Draw 50x50 box starting at 100,50
		CNFGTackRectangle( 100, 50, 150, 100 ); 

		//Bright Purple Select
		CNFGColor( 0x800000FF ); 

		//Draw a triangle
		RDPoint points[3] = { { 30, 36}, {20, 50}, { 40, 50 } };
		CNFGTackPoly( points, 3 );

		//Draw a bunch of random pixels as a blitted image.
		{
			static uint32_t data[64*64];
			int x, y;

			for( y = 0; y < 64; y++ ) for( x = 0; x < 64; x++ )
				data[x+y*64] = 0xff | (rand()<<8);

			CNFGBlitImage( data, 150, 30, 64, 64 );
		}
#endif
		//Display the image and wait for time to display next frame.
		CNFGSwapBuffers();
	}
}

