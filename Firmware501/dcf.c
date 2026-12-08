
#include "main.h"
#include "dcf.h"

volatile unsigned int dcfbuffer[8];
volatile unsigned int dcfdeltatimer;
volatile unsigned int dcfbitcount = 0;
volatile unsigned int dcfsequence = 0;
volatile unsigned int dcfdecodenow = 0;
volatile unsigned int dcfsavetimenow = 0;
volatile unsigned short int dcfsignal = 0;
volatile unsigned short int dcfvalid = 0;
volatile unsigned short int dcfreceived = 0;
volatile unsigned short int dcfsync = 0;


struct dcftimestamp dcf1;
struct dcftimestamp dcf2;


/*********************************************************************/
/* INTERRUPT DCF DOWN (IRQ)                                          */
/*********************************************************************/
void dcfdownISR(void)
{
 
  
  dcfsignal = 0;
  dcfvalid = 0;
#ifdef DEBUG_DCF 
  //debug_printf("d %u\n",dcfdeltatimer);
#endif


  if ((dcfdeltatimer > 12) && (dcfdeltatimer<24)) {
   if (!dcfdecodenow) {
     dcfbuffer[(dcfbitcount / 8)] |= (1 << (dcfbitcount % 8)); // short for div/mod by 8
   }
#ifdef DEBUG_DCF 
//   debug_printf("1!\n");
#endif
 }


  /* Clear the external interrupt */
  EXTINT = EXTINT_EINT0;
  /* Dummy write VIC Vector Address to signal end of interrupt handling */
  VICVectAddr = 0;
}


/*********************************************************************/
/* INTERRUPT DCF UP (IRQ)                                            */
/*********************************************************************/

void dcfupISR(void)
{
  
  dcfsignal = 1;

  if ( ((dcfdeltatimer > 70) && (dcfdeltatimer < 130))  || 
       ((dcfdeltatimer > 160) && (dcfdeltatimer < 250)) ) {
   if (dcfdeltatimer > 220) {
    dcfdecodenow = 1;
   } 
   dcfvalid = 1;
   dcfdeltatimer = 0;

   if (dcfbitcount > 58) dcfbitcount = 0;
   else dcfbitcount++;
   
  } 

#ifdef DEBUG_DCF 
   debug_printf("xbit: %u\n",dcfbitcount);
#endif

  /* Clear the external interrupt */
  EXTINT = EXTINT_EINT1;
  /* Dummy write VIC Vector Address to signal end of interrupt handling */
  VICVectAddr = 0;
 
}

int bcddecode(int bcddata)
{
 return (bcddata >> 4)*10 + (bcddata%16);
}

int bcdencode(int decdata)
{
  return ((decdata / 10) << 4) | (decdata % 10);
}

int do_dcf_decode(struct dcftimestamp* dcf)
{

#ifdef DEBUG_DCF 
 // debug_printf("b %X %X %X %X c %u\n",dcfbuffer[0],dcfbuffer[1],dcfbuffer[2],dcfbuffer[3],dcfbitcount);
 //printf("V\r");
#endif

  if ( (dcfbitcount == 59) && 
       ( (dcfbuffer[0] & 1) == 0 ) &&
       ( (dcfbuffer[2] & (1 << 4)) == (1 << 4 ) ) ) {
   
   
   dcf->hour = bcddecode( (dcfbuffer[4] & 0x7 ) << 3 | ((dcfbuffer[3] & 0xE0 ) >> 5)); 
   dcf->min = bcddecode( (dcfbuffer[3] & 0xF ) << 3 | ((dcfbuffer[2] & 0xE0 ) >> 5));
   dcf->day = bcddecode( (dcfbuffer[5] & 0x3 ) << 4 | ((dcfbuffer[4] & 0xF0 ) >> 4));
   dcf->wday = bcddecode( (dcfbuffer[5] & 0x1C ) >>2 );
   dcf->month = bcddecode( ((dcfbuffer[6] & 0x3 ) << 3) | ((dcfbuffer[5] &  0xE0) >> 5) );
   dcf->year = bcddecode( (dcfbuffer[7] & 0x3 ) << 6 | ((dcfbuffer[6] & 0xFC) >> 2));
   dcf->alert = (dcfbuffer[1] & 0x80)  >> 7;
   dcf->offsetchange = (dcfbuffer[2] & 0x1) ;
   dcf->leapsecond = (dcfbuffer[2] & 0x8) >> 3;
   dcf->utcoffset =  (dcfbuffer[2] & 0x6) >> 1;

   return 1;
  }
 return 0;
}


/*
 Save time to internal RTC when two consecutive times have been received
 */
void dcfsavetime(void)
{
     if ( (
          ( (dcf2.hour == dcf1.hour) && ((dcf2.min - dcf1.min) == 1) )
          || 
          ( ((dcf2.hour - dcf1.hour) == 1) && (dcf2.min == 0) ) 
         ) && (dcf2.day == dcf1.day) && (dcf2.month == dcf1.month) && (dcf2.year == dcf1.year) ) {
     // alles super, zwei konsistente zeiten empfangen...
     // also setzen und speichern!
#ifdef DEBUG_MAIN    
      debug_printf("Valid Time: %02u:%02u:xx %u, %02u.%02u.%02u\n",dcf2.hour,dcf2.min,dcf2.wday,dcf2.day,dcf2.month,dcf2.year);
#endif

      dcfsync = 1;
      CCR = 0x0;  // Stop RTC
      CCR = CCR_CTCRST; // Reset RTC
      CCR = 0x0; // Stop RTC
      SEC = 0;
      MIN = dcf2.min;
      HOUR = dcf2.hour;
      DOM = dcf2.day;
      DOW = dcf2.wday;
      MONTH = dcf2.month;
      YEAR = 2000 + dcf2.year;
      CCR = CCR_CLKEN | CCR_CLKSRC; // Enable RTC, set clock source to crystal
     } else { // if ( (dcf2.min 
      // zeit ist zwar gültig aber nicht konsistent mit der vorigen, 
      // also diese speichern und auf die nächste warten...
#ifdef DEBUG_MAIN    
      debug_printf("Decoded Time: %02u:%02u:xx %u, %02u.%02u.%02u\n",dcf2.hour,dcf2.min,dcf2.wday,dcf2.day,dcf2.month,dcf2.year);
#endif
      dcfsync = 0;
     }
  
     // immer den aktuellen satz in den ersten puffer schieben 
     memcpy(&dcf1,&dcf2,sizeof(dcf1));
     dcfsequence = 1;
}


void dcfdecode()
{

     if (dcfsequence) {
      if (do_dcf_decode(&dcf2)) {
        // zweite formal gültige zeit empfangen, 
        // also in der nächsten runde kontrollieren und speichern
        dcfsavetimenow = 1;
      } 
      else {
       dcfreceived = 0;
       dcfsync = 0;
      }
      // zeit viel kaputt, alles von vorne...
      dcfsequence = 0;
     } else { // if (dcfsequence)
      if (do_dcf_decode(&dcf1)) {
       // erste formal gültige zeit empfangen,
       // also auf die zweite warten und dem benutzer hoffnung machen
       dcfsequence = 1;
       dcfreceived = 1;
      }
      // zeit ist schrott, nix machen, weiter warten 
      else dcfreceived = 0;
     } // if (dcfsequence)
     dcfbitcount = 0;  // mit erstem sekundenbit weitermachen
     memset((unsigned int *)dcfbuffer,0,sizeof(dcfbuffer)); // puffer löschen
}
