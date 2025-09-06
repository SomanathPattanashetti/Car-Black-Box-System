#ifndef OPERATIONS_H
#define OPERATIONS_H

#include <xc.h>
#include "clcd.h"
#include "matrix_keypad.h"
#include "adc.h"
#include "external_eeprom.h"
#include "uart.h"
#include "i2c.h"
#include "ds1307.h"

/* Enum for maintaining the app state */
typedef enum {
    e_dashboard, e_main_menu, e_view_log, e_set_time, e_download_log, e_clear_log
} State_t;


extern State_t state; // App state

// Function Declarations
void init_config();
void delay(unsigned short factor);
void view_dashboard(void);
void event_store(char time[], char event[], unsigned int speed);
void display_main_menu();
void event_reader(void);
void view_log(void);
void download_log(void);
void get_time(void);
void clear_log(void);
void set_time(void);

#endif