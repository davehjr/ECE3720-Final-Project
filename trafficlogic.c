
#include <hidef.h>
#include "derivative.h"
#include "clock.h"
#include "pi_link.h"

//lighting, 0/0/SG1/SY1/SR1/MG1/MY1/MR1 
//PORTB 7 6 5 4 3 2 1 0
//lighting, 0/0/SG2/SY2/SR2/MG2/MY2/MR2
//PORTA 7 6 5 4 3 2 1 0
#define MAIN_GREEN_SIDE_RED1    0x0C //0000_1100
#define MAIN_YELLOW_SIDE_RED1   0x0A //0000_1010
#define ALL_RED                0x09 //0000_1001
#define MAIN_RED_SIDE_GREEN1   0x21 //0010_0001
#define MAIN_RED_SIDE_YELLOW1   0x11 //0001_0001

#define MAIN_GREEN_SIDE_RED2    0x0C //0000_1100
#define MAIN_YELLOW_SIDE_RED2   0x0A //0000_1010

#define MAIN_RED_SIDE_GREEN2    0x21 //0010_0001
#define MAIN_RED_SIDE_YELLOW2   0x11 //0001_0001

// states
#define S_MAIN_GREEN   0
#define S_MAIN_YELLOW  1
#define S_RED_A        2    // all red, leads to side green
#define S_SIDE_GREEN   3
#define S_SIDE_YELLOW  4
#define S_RED_B        5    // all red, leads to main green
#define S_EMERGENCY    6

// timing
#define GREEN_MS        15000 //fixed mode green for when if pi connection lost
#define SIDE_MIN_MS      5000
#define SIDE_MAX_MS     25000
#define YELLOW_MS        3000
#define ALL_RED_MS       1000

// placeholder inputs
// later these will come from the Pi: Pi_Alive(), Pi_Cars(), Pi_WaitSec()
unsigned char piAlive = 0;      // 0 = no Pi, run fixed timing
unsigned char sideCars = 0;     // 0-3 cars waiting on the side street
unsigned char sideWait = 0;     // 0-63 seconds the first car has waited
unsigned char emergency = 0;    // 1 = emergency vehicle

unsigned char state = S_RED_B;  // start safe, leads to main green
unsigned int elapsed = 0;       // ms spent in the current state
unsigned int sideWaitMs = 0;    // ms the first side-street car has waited

void IO_Init(void);
void Go(unsigned char newState, unsigned char pattern);
unsigned char SideNeedsGreen(void);

void main(void)
{
    unsigned int lastTick;

    clock_init();       // 24 MHz bus + 1 ms timer interrupt (clock.c)
    IO_Init();
    SCI1_Init();        // receive bytes from the Pi (pi_link.c)
    EnableInterrupts;

    Go(S_RED_B, ALL_RED); //start at all red
    lastTick = clock_ms();

    for(;;)
    {
        while(lastTick == clock_ms()) {}   // wait for the next 1 ms timer interrupt
        lastTick++;
        elapsed++;
        
        // camera data from the Pi
        Pi_Read();
        piAlive  = Pi_Alive();
        sideCars = Pi_Cars();
        
        // the Dragon12 times how long side-street cars have waited
        if(state == S_SIDE_GREEN || state == S_SIDE_YELLOW || sideCars == 0)
        {
            sideWaitMs = 0;
        }
        else if(sideWaitMs < 65000)
        {
            sideWaitMs++;
        }
        sideWait = (unsigned char)(sideWaitMs / 1000);
        // emergency overrides everything
        if(emergency)
        {
            if(state != S_EMERGENCY)  //emergency detected but not there yet
            {
                Go(S_EMERGENCY, ALL_RED); //set emergency
            }
        }
        else if(state == S_EMERGENCY) //still at emergency when its over
        {
            Go(S_RED_B, ALL_RED);       // emergency over: all red, then main green
        }
        else if(state == S_MAIN_GREEN)
        {
            if(SideNeedsGreen() || (!piAlive && elapsed >= GREEN_MS)) //at green but cars waited long enough OR lost comms to Pi
            {
                Go(S_MAIN_YELLOW, MAIN_YELLOW_SIDE_RED1 | MAIN_YELLOW_SIDE_RED2);
            }
        }
        else if(state == S_MAIN_YELLOW)
        {
            if(elapsed >= YELLOW_MS) Go(S_RED_A, ALL_RED);
        }
        else if(state == S_RED_A)
        {
            if(elapsed >= ALL_RED_MS) Go(S_SIDE_GREEN, MAIN_RED_SIDE_GREEN1 | MAIN_RED_SIDE_GREEN2);
        }
        else if(state == S_SIDE_GREEN)
        {
            if(elapsed >= SIDE_MAX_MS ||
               (elapsed >= SIDE_MIN_MS && piAlive && sideCars == 0) ||
               (!piAlive && elapsed >= GREEN_MS)) //max side green OR pi alive and 5s passed and no cars waiting OR pi is dead and 15s passed
            {
                Go(S_SIDE_YELLOW, MAIN_RED_SIDE_YELLOW1 | MAIN_RED_SIDE_YELLOW2);
            }
        }
        else if(state == S_SIDE_YELLOW)
        {
            if(elapsed >= YELLOW_MS) Go(S_RED_B, ALL_RED);
        }
        else if(state == S_RED_B)
        {
            if(elapsed >= ALL_RED_MS) Go(S_MAIN_GREEN, MAIN_GREEN_SIDE_RED1 | MAIN_GREEN_SIDE_RED2);
        }
    }
}

// side street has waited long enough for the number of cars there
unsigned char SideNeedsGreen(void)
{
    if(!piAlive) return 0; //is our pi comms working?
    if(sideCars == 1 && sideWait >= 45) return 1;
    if(sideCars == 2 && sideWait >= 30) return 1;
    if(sideCars == 3 && sideWait >= 15) return 1;
    return 0;
}

// switch to a new state, restart the state timer, set the lights
void Go(unsigned char newState, unsigned char pattern)
{
    state = newState;
    elapsed = 0;
    PORTB = pattern;
    PORTA = pattern;
}



void IO_Init(void)
{
    DDRJ |= 0x02;       // PJ1 output
    PTJ &= 0xFD;        // PJ1 low = enable the PORTB LEDs
    DDRA = 0xFF;        // PA7-PA0 outputs
    DDRB = 0xFF;        // PB7-PB0 outputs
    PORTB = ALL_RED;
    PORTA = ALL_RED;
}

