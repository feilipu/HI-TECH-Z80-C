/* Convert structure to time value */

#include <time.h>

/* leap year calculator expects year argument as years offset from 1900 */
#define LEAP_YEAR(Y)  ( ((1900+(Y))>0) && !((1900+(Y))%4) && ( ((1900+(Y))%100) || !((1900+(Y))%400) ) )

#define SECS_PER_DAY  (86400l)
#define SECS_PER_HOUR (3600l)
#define SECS_PER_MIN  (60l)

static unsigned char monthDays[]={31,28,31,30,31,30,31,31,30,31,30,31};
 
time_t mktime(struct tm *ptm){

   int i;
   int md;
   time_t seconds;
   long days;

   while(ptm->tm_sec < 0) {
      ptm->tm_sec += 60;
      ptm->tm_min--;
   }
   while(ptm->tm_sec > 59) {
      ptm->tm_sec -= 60;
      ptm->tm_min++;
   }
   while(ptm->tm_min < 0) {
      ptm->tm_min += 60;
      ptm->tm_hour--;
   }
   while(ptm->tm_min > 59) {
      ptm->tm_min -= 60;
      ptm->tm_hour++;
   }
   while(ptm->tm_hour < 0) {
      ptm->tm_hour += 24;
      ptm->tm_mday--;
   }
   while(ptm->tm_hour > 23) {
      ptm->tm_hour -= 24;
      ptm->tm_mday++;
   }
   while(ptm->tm_mon < 0) {
      ptm->tm_mon += 12;
      ptm->tm_year--;
   }
   while(ptm->tm_mon > 11) {
      ptm->tm_mon -= 12;
      ptm->tm_year++;
   }
   while(ptm->tm_mday <= 0) {
      ptm->tm_mon--;
      if(ptm->tm_mon < 0) {
         ptm->tm_mon = 11;
         ptm->tm_year--;
      }
      ptm->tm_mday += (int)monthDays[ptm->tm_mon];
      if(ptm->tm_mon == 1 && LEAP_YEAR(ptm->tm_year))
         ptm->tm_mday++;
   }
   for(;;) {
      md = (int)monthDays[ptm->tm_mon];
      if(ptm->tm_mon == 1 && LEAP_YEAR(ptm->tm_year))
         md = 29;
      if(ptm->tm_mday <= md)
         break;
      ptm->tm_mday -= md;
      ptm->tm_mon++;
      if(ptm->tm_mon > 11) {
         ptm->tm_mon = 0;
         ptm->tm_year++;
      }
   }

   /* seconds from 1970 till 1 jan 00:00:00 of the given year */
   seconds= (ptm->tm_year-70)*(SECS_PER_DAY * 365);
   for (i = 70; i < ptm->tm_year; i++) {
      if (LEAP_YEAR(i)) {
         seconds += SECS_PER_DAY;   /* add extra days for leap years */
      }
   }

   /* add days for this year */
   for (i = 0; i < ptm->tm_mon; i++) {
      if ( (i == 1) && LEAP_YEAR(ptm->tm_year)) {
         seconds += SECS_PER_DAY * 29;
      } else {
         seconds += SECS_PER_DAY * (int)monthDays[i];
      }
   }
   seconds += (ptm->tm_mday-1) * SECS_PER_DAY;
   seconds += ptm->tm_hour * SECS_PER_HOUR;
   seconds += ptm->tm_min * SECS_PER_MIN;
   seconds += ptm->tm_sec;
   seconds += time_zone * SECS_PER_MIN;

   ptm->tm_yday = ptm->tm_mday - 1;
   for (i = 0; i < ptm->tm_mon; i++) {
      if ( (i == 1) && LEAP_YEAR(ptm->tm_year))
         ptm->tm_yday += 29;
      else
         ptm->tm_yday += (int)monthDays[i];
   }
   days = (long)(ptm->tm_year - 70) * 365;
   if(ptm->tm_year >= 70) {
      for (i = 70; i < ptm->tm_year; i++) {
         if (LEAP_YEAR(i))
            days++;
      }
   } else {
      for (i = ptm->tm_year; i < 70; i++) {
         if (LEAP_YEAR(i))
            days--;
      }
   }
   days += ptm->tm_yday;
   ptm->tm_wday = (int)((days + 4) % 7);
   if(ptm->tm_wday < 0)
      ptm->tm_wday += 7;
   return (time_t)seconds;
}
