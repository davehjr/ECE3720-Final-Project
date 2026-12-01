#include <hidef.h>
#include "derivative.h"


//lighting, 0/0/SG/SY/SR/MG/MY/MR
//PORTB     7 6 5  4  3  2  1  0
//lighting, 0/0/SG2/SY2/SR2/MG2/MY2/MR2
//PORTA     7 6 5 4 3 2 1 0

#define MAIN_GREEN_SIDE_RED1    0x0C //0000_1100
#define MAIN_YELLOW_SIDE_RED1   0x0A //0000_1010
#define ALL_RED                0x09 //0000_1001
#define MAIN_RED_SIDE_GREEN1    0x21 //0010_0001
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
#define SIDE_MAX_MS     15000
#define YELLOW_MS        3000
#define ALL_RED_MS       1000

// Night mode definitions
#define NIGHT_LDR_VALUE    20
#define DAY_LDR_VALUE      60

#define NIGHT_FLASH_MS     500
#define ADC_SAMPLE_MS      100
#define DARK_DEBOUNCE_MS   5000

#define NIGHT_PATTERN_ON   MAIN_YELLOW_SIDE_RED1
#define NIGHT_PATTERN_OFF  0x00

#define S_NIGHT_ON         7
#define S_NIGHT_OFF        8


// placeholder inputs
// later these will come from the Pi: Pi_Alive(), Pi_Cars(), Pi_WaitSec()
unsigned char piAlive = 1;      // 0 = no Pi, run fixed timing
unsigned char piData = 0;       // raw data received from pi (or FF if invalid)
unsigned char sideCars = 0;     // 0-3 cars waiting on the side street
unsigned int sideWait = 0;      // milliseconds the first car has waited
unsigned char emergency = 0;    // 1 = emergency vehicle


unsigned char state = S_RED_B;  // start safe, leads to main green
unsigned int elapsed = 0;       // ms spent in the current state
unsigned int adcTimer = 0;
unsigned int ldrValue = 0;
unsigned char rawDark = 0;
unsigned char isNight = 0;
unsigned int darkTimer = 0;


void PLL_Init(void);
void Timer_Init(void);
void IO_Init(void);
void UART_Init(void);
void delay_ms(unsigned int ms);
unsigned char UART_Receive(void);
void Go(unsigned char newState, unsigned char pattern);
unsigned char SideNeedsGreen(void);
void ATD(void);
void Read(void);


void main(void)
{
    PLL_Init();
    Timer_Init();
    IO_Init();
    UART_Init();
    ATD();


    Go(S_RED_B, ALL_RED); //start at all red


    for(;;)
    {
        delay_ms(1);        // one millisecond passes each loop
        elapsed++;
        
/* Sample LDR every 100 ms */
adcTimer++;

if(adcTimer >= ADC_SAMPLE_MS)
{
    adcTimer = 0;

    Read();

    if(ldrValue < NIGHT_LDR_VALUE)
    {
        rawDark = 1;
    }
    else if(ldrValue > DAY_LDR_VALUE)
    {
        rawDark = 0;
    }
}

/* debounce darkness detection */
if(rawDark != isNight)
{
    darkTimer++;

    if(darkTimer >= DARK_DEBOUNCE_MS)
    {
        isNight = rawDark;
        darkTimer = 0;
    }
}
else
{
    darkTimer = 0;
}
        
        piData = UART_Receive();
        if(piData != 0xFF) {
          sideCars = piData;
        }
        
        if(sideCars > 0x00){
          sideWait++;
        }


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
        if(isNight)
        {
          Go(S_NIGHT_ON, NIGHT_PATTERN_ON);
        }
          else if(SideNeedsGreen() ||
            (!piAlive && elapsed >= GREEN_MS))
    {
        Go(S_MAIN_YELLOW, MAIN_YELLOW_SIDE_RED1 | MAIN_YELLOW_SIDE_RED2  );
    }
}
        else if(state == S_MAIN_YELLOW)
        {
            if(elapsed >= YELLOW_MS) Go(S_RED_A, ALL_RED);
        }
        else if(state == S_RED_A)
        {
            if(elapsed >= ALL_RED_MS) {
              sideWait = 0;
               Go(S_SIDE_GREEN, MAIN_RED_SIDE_GREEN1 | MAIN_RED_SIDE_GREEN2 );
            }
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
            if(elapsed >= ALL_RED_MS) Go(S_MAIN_GREEN, MAIN_GREEN_SIDE_RED1 | MAIN_GREEN_SIDE_RED2 );
        }
        else if(state == S_NIGHT_ON)
{
    if(!isNight)
    {
        Go(S_RED_B, ALL_RED);
    }
    else if(elapsed >= NIGHT_FLASH_MS)
    {
        Go(S_NIGHT_OFF, NIGHT_PATTERN_OFF);
    }
}
else if(state == S_NIGHT_OFF)
{
    if(!isNight)
    {
        Go(S_RED_B, ALL_RED);
    }
    else if(elapsed >= NIGHT_FLASH_MS)
    {
        Go(S_NIGHT_ON, NIGHT_PATTERN_ON);
    }
}
    }
}


// side street has waited long enough for the number of cars there
unsigned char SideNeedsGreen(void)
{
    // Made delays slower for demo purposes, realistic delays are commented next to them
    if(!piAlive) return 0; //is our pi comms working?
    if(sideCars == 1 && sideWait >= 25000) return 1; //45000
    if(sideCars == 2 && sideWait >= 15000) return 1; //30000
    if(sideCars == 3 && sideWait >= 5000) return 1; //15000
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


void PLL_Init(void)     // from lab 5: 8 MHz -> 24 MHz bus
{
    CLKSEL &= 0x7F;
    PLLCTL |= 0x40;
    SYNR = 0x02;
    REFDV = 0x00;
    while(!(CRGFLG & 0x08)) {}
    CLKSEL |= 0x80;
}


void Timer_Init(void)   // from Reaction Time lab
{
    TSCR1 = 0x80;       // enable timer
    TSCR2 = 0x07;       // prescaler 128 -> 187,500 ticks/sec
    TIOS = 0x40;        // channel 6 = output compare
}


void IO_Init(void)
{
    DDRJ |= 0x02;       // PJ1 output
    PTJ &= 0xFD;        // PJ1 low = enable the PORTB LEDs
    DDRB = 0xFF;        // PB7-PB0 outputs
    DDRA = 0xFF;        // PA7-PA0 outputs
    PORTB = ALL_RED;
    PORTA = ALL_RED;
}


void UART_Init(void)
{
    SCI1BDH = 0x00;
    SCI1BDL = 0x9C;     // SCIOBD value = ((24MHz)/16) / 9600 = 0x9C for 24MHz bus clock
    SCI1CR1 = 0x00;     // 8-bit data frame, no parity, no loop
    SCI1CR2 = 0x0C;     // enable port for transmit/receive, disable interrupt
}


unsigned char UART_Receive(void)
{
    // receive serial data
    unsigned char rxData = 0x00;
    if((SCI1SR1 & 0x20) == 0x20) { // RDRF flag
       rxData = SCI1DRL;
    } else {
       rxData = 0xFF;   // Indicates an invalid value in SCI1DRL (RDRF = 0)
    }
    return rxData;
}


void delay_ms(unsigned int ms)   // copy and pasted over from lab 5
{
    unsigned int i;


    for(i = 0; i < ms; i++)
    {
        TFLG1 = 0x40;
        TC6 = TCNT + 188;       // ~1 ms
        while(!(TFLG1 & 0x40)) {}
    }
}

void ATD(void)
{
    ATD0CTL2 = 0x80;

    delay_ms(1);

    ATD0CTL3 = 0x08;

    ATD0CTL4 = 0xE3;
}

void Read(void)
{
    ATD0CTL5 = 0x84;

    while(!(ATD0STAT0 & ATD0STAT0_SCF_MASK));

    ldrValue = ATD0DR0L;
}
