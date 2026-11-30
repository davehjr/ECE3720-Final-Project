#include <hidef.h>      /* common defines and macros */
#include "derivative.h"      /* derivative-specific definitions */

char rxData = 0;

// delay function (using OSCCLK=8MHz and 128 prescaler)
void delayms(unsigned int t) {
  unsigned int i;
   for(i=0; i<t; i++) {
    TC6 = TCNT + 63;             
    TFLG1 = 0x40;
    while(!(TFLG1 & 0x40));
   }
}



void main(void) {
  
  // setup timer for delay function
  TSCR1=0x80; // enable timer
  TSCR2=0x07; // no interrupt, 128 prescaler
  TIOS=0x40; // channel 6 on output compare for delay()
  DDRH = 0x00; // configure switches as inputs
  
  // configure UART Rx
  SCI1BDH = 0x00;
  SCI1BDL = 0x1A; // SCIOBD value = ((8MHz/2)/16) / 9600 = 1A for OSCCLK
  SCI1CR1 = 0x00; // 8-bit data frame, no parity, no loop
  SCI1CR2 = 0x0C; // enable port for transmit/receive, disable interrupt
  
  // configure outputs
  DDRB = 0xFF;

  for(;;) {
    
    // receive serial data
    if((SCI1SR1 & 0x20) == 0x20) { // RDRF flag
       rxData = SCI1DRL;
    }
    
    PORTB = rxData;
    delayms(250);
    PORTB = 0x00;
    delayms(250);
    
  }
  
}
