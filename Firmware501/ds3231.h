



#define DS3231_WRITE B8(11010000)
#define DS3231_READ B8(11010001)

#define DS3231_CURRENTTIME 0x0
#define DS3231_ALARMTIME1 0x7
#define DS3231_ALARMTIME2 0xB

#define DS3231_SETTINGS_A 0xB
#define DS3231_SETTINGS_B 0xC
#define DS3231_SETTINGS_C 0xD

#define DS3231_SECONDS 0x00
#define DS3231_MINUTES 0x01
#define DS3231_HOURS 0x02
#define DS3231_DAY 0x03
#define DS3231_DATE 0x04
#define DS3231_MONTH 0x05
#define DS3231_YEAR 0x06

#define DS3231_ALARM1_SECONDS 0x07
#define DS3231_ALARM1_MINUTES 0x08
#define DS3231_ALARM1_HOURS 0x09
#define DS3231_ALARM1_DAYDATE 0x0A

#define DS3231_ALARM2_MINUTES 0x0B
#define DS3231_ALARM2_HOURS 0x0C
#define DS3231_ALARM2_DAYDATE 0x0D


#define DS3231_MASK_WEEKDAY B8(00000111)
#define DS3231_MASK_DATE B8(00111111)
#define DS3231_MASK_HOUR B8(00111111)
#define DS3231_MASK_CENTURY B8(10000000)
#define DS3231_MASK_MONTH B8(00011111)

#define DS3231_CONTROL 0x0E
#define DS3231_CONTROL_EOSC (0x1 << 7)
#define DS3231_CONTROL_BBSQW (0x1 << 6)
#define DS3231_CONTROL_CONV (0x1 << 5)
#define DS3231_CONTROL_RS2 (0x1 << 4)
#define DS3231_CONTROL_RS1 (0x1 << 3)
#define DS3231_CONTROL_INTCN (0x1 << 2)
#define DS3231_CONTROL_A2IE (0x1 << 1)
#define DS3231_CONTROL_A1IE (0x1 << 0)

#define DS3231_STATUS 0x0F
#define DS3231_STATUS_OSF (0x1 << 7)
#define DS3231_STATUS_EN32kHz (0x1 << 3)
#define DS3231_STATUS_BSY (0x1 << 2)
#define DS3231_STATUS_A2F (0x1 << 1)
#define DS3231_STATUS_A1F (0x1 << 0)

#define DS3231_AGINGOFFSET 0x10
#define DS3231_TEMPMSB 0x11
#define DS3231_TEMPLSB 0x12
#define DS3231_TEMPLSB_MASK B8(0x11000000)



/**********************************************************
/ GENERAL TIME DATA
/**********************************************************/

struct atimestamp {
    int8 hundredth;
    int8 second;
    int8 minute;
    int8 hour;
    int8 day;
    int8 month;
    int8 weekday;
    int8 year;
    int8 updated;
} CurrentTime;


#ifdef __cplusplus
extern "C" {
#endif

extern int8 RTCRead(int8 address);
extern int8 RTCWrite(int8 address, int8 data);
extern int16 RTCGetTemp();
extern void RTCGetTime(struct atimestamp* timestamp);
extern void RTCSetTime(struct atimestamp* timestamp);
extern void initRTC();

#ifdef __cplusplus
}
#endif
