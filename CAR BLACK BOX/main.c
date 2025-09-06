/* Name: Somanath Pattanashetti
   Date: 29/01/2025
   Description: Main Function for Car Black Box */

#include <xc.h>
#include "operations.h"
#include "clcd.h"
#include "matrix_keypad.h"
#include "adc.h"
#include "external_eeprom.h"
#include "uart.h"
#include "i2c.h"
#include "ds1307.h"
 // Include the header file for operations

/*
 * Function: main
 * Inputs: None
 * Outputs: None
 * Description: Main entry point of the program. Initializes configurations and runs the main loop.
 */

extern State_t state; // External state variable from operations.c
unsigned char key; // Variable to store the key pressed on the keypad

void main(void)
{
    init_config(); // Initialize all configurations

    while (1)
    {
        get_time(); // Get the current time from RTC
        key = read_switches(STATE_CHANGE); // Read keypad input
        switch (state)
        {
            case e_dashboard:
                view_dashboard(); // Display dashboard with time, event, and speed
                break;

            case e_main_menu:
                display_main_menu(); // Display the main menu options
                break;

            case e_view_log:
                view_log(); // View stored log entries
                break;

            case e_download_log:
                download_log(); // Download log entries via UART
                break;

            case e_clear_log:
                clear_log(); // Clear all log entries from EEPROM
                break;

            case e_set_time:
                set_time(); // Set the time on the RTC
                break;
        }
    }
}