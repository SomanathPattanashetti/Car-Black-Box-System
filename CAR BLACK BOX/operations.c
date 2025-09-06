/* Name: Somanath Pattanashetti
   Date: 29/01/2025
   Description: All Function defintions for Car Black Box */


#include <xc.h>
#include "operations.h"

#define HIGHLIGHT_CHAR 0xFF
#include "clcd.h"
#include "matrix_keypad.h"
#include "adc.h"
#include "external_eeprom.h"
#include "uart.h"
#include "i2c.h"
#include "ds1307.h"
 // Include the header file for operations

int address = 0X00; // Starting address for EEPROM storage

char time[9] = "00:00:00"; // Buffer to store current time in "HH:MM:SS" format
char event[9][3] = {"ON", "GN", "G1", "G2", "G3", "G4", "G5", "GR", "CL"}; // Event types

char menu[4][13] = {"VIEW_LOG", "CLEAR_LOG", "DOWNLOAD_LOG", "SET_TIME"}; // Menu options
unsigned int speed = 0; // Variable to store speed value

int flagg = 1; // Flag to manage view log initialization
int i = 0, j = 0, flag = 0; // Loop and state management variables

State_t state; // Current state of the system (dashboard, menu, etc.)

unsigned char key; // Variable to store the key pressed on the keypad
int once = 1; // Flag to ensure one-time event storage

int read_address = 0X00; // Address for reading from EEPROM
char read_ev[10][15] = {0}; // Buffer to store events read from EEPROM

int event_count = 0; // Counter for stored events
int add1 = 0X00; // Address counter for EEPROM

int star = 0; // Flag for menu selection
int count = 0; // Index for menu options

int one_time = 1; // Flag for one-time menu display
int k = 0; // Loop counter

int one_time1 = 1; // Flag for one-time download log initialization

unsigned char clock_reg[3]; // Buffer to store RTC registers

unsigned char hr; // Variable to store hours
unsigned char min; // Variable to store minutes
unsigned char sec; // Variable to store seconds
int one12 = 1; // Flag for one-time time set initialization
int j1 = 0; // Index for time set (hours, minutes, seconds)
int time_flag = 0; // Flag to highlight the current time field
unsigned int delay1 = 0; // Delay counter for blinking effect

/*
 * Function: init_config
 * Inputs: None
 * Outputs: None
 * Description: Initializes all peripherals (ADC, keypad, CLCD, I2C, DS1307) and sets the initial state to dashboard.
 */
void init_config()
{
    init_adc(); // Initialize ADC for speed measurement
    init_matrix_keypad(); // Initialize keypad for user input
    init_clcd(); // Initialize CLCD for display
    init_i2c(); // Initialize I2C for communication
    init_ds1307(); // Initialize DS1307 RTC for timekeeping
    state = e_dashboard; // Set the initial state to dashboard
}

/*
 * Function: delay
 * Inputs: factor (unsigned short) - delay multiplier
 * Outputs: None
 * Description: Creates a simple delay loop based on the provided factor.
 */
void delay(unsigned short factor)
{
    unsigned short i, j;

    for (i = 0; i < factor; i++)
    {
        for (j = 500; j--;);
    }
}

/*
 * Function: view_dashboard
 * Inputs: None
 * Outputs: None
 * Description: Displays the dashboard with current time, event, and speed. Handles keypad input for event selection.
 */
void view_dashboard(void)
{
    static int last_key = 0xFF;

    clcd_print("TIME", LINE1(2)); // Display "TIME" on CLCD
    clcd_print("EV", LINE1(10)); // Display "EV" on CLCD
    clcd_print("SP", LINE1(14)); // Display "SP" on CLCD

    clcd_print(time, LINE2(0)); // Display current time

    clcd_print(event[i], LINE2(10)); // Display current event

    speed = read_adc(CHANNEL4); // Read speed from ADC
    speed = speed / 10.24; // Convert ADC value to speed
    clcd_putch((speed / 10) + '0', LINE2(14)); // Display speed (tens place)
    clcd_putch((speed % 10) + '0', LINE2(15)); // Display speed (units place)

    if (once) // Store event if it's the first time
    {
        event_store(time, event[i], speed);
        once = 0;
    }

    if (key != last_key) // Check for key press
    {
        last_key = key;

        if (key == MK_SW2) // Increment event
        {
            if (i == 8)
                i = 1;
            else if (i != 7)
                i++;
            event_store(time, event[i], speed);
        }

        else if (key == MK_SW3) // Decrement event
        {
            if (i == 8)
                i = 1;
            else if (i != 1)
                i--;
            event_store(time, event[i], speed);
        }

        else if (key == MK_SW1) // Reset event
        {
            i = 8;
            event_store(time, event[i], speed);
        }

        if (key == MK_SW10) // Return to dashboard
        {
            CLEAR_DISP_SCREEN;
            state = e_dashboard;
        }

        if (key == MK_SW11) // Go to main menu
        {
            CLEAR_DISP_SCREEN;
            state = e_main_menu;
        }
    }
}

/*
 * Function: event_store
 * Inputs: time (char array), event (char array), speed (unsigned int)
 * Outputs: None
 * Description: Stores the event (time, event type, and speed) in EEPROM. Handles shifting of events if EEPROM is full.
 */
void event_store(char time[], char event[], unsigned int speed)
{
    if (event_count >= 10) // Shift events if EEPROM is full
    {
        for (int i = 1; i < 10; i++)
        {
            for (int j = 0; j < 12; j++)
            {
                unsigned char data = read_external_eeprom(i * 12 + j);
                write_external_eeprom((i - 1) * 12 + j, data);
            }
        }
        address = 9 * 12;
        event_count = 9;
    }

    for (int i = 0; i < 8; i++) // Store time
        write_external_eeprom(address++, time[i]);

    for (int i = 0; i < 2; i++) // Store event
        write_external_eeprom(address++, event[i]);

    write_external_eeprom(address++, (speed / 10) + '0'); // Store speed (tens place)
    write_external_eeprom(address++, (speed % 10) + '0'); // Store speed (units place)

    event_count++; // Increment event count
}

/*
 * Function: display_main_menu
 * Inputs: None
 * Outputs: None
 * Description: Displays the main menu and handles navigation using keypad input.
 */
void display_main_menu()
{
    static int last_key = 0xFF;

    if (one_time == 1) // Initialize menu display
    {
        key = 0xFF;
        one_time = 0;
    }

    clcd_print(menu[count], LINE1(2)); // Display first menu option
    if (count + 1 < 4) // Bounds check
        clcd_print(menu[count + 1], LINE2(2)); // Display second menu option

    if (star == 0) // Highlight selected option
    {
        clcd_putch('*', LINE1(0));
        clcd_putch(' ', LINE2(0));
    }
    else
    {
        clcd_putch(' ', LINE1(0));
        clcd_putch('*', LINE2(0));
    }

    if (key != last_key) // Check for key press
    {
        last_key = key;

        if (key == MK_SW2) // Move down in menu
        {
            if (star == 0)
                star++;
            else if (star == 1 && count < 2)
                count++;
            CLEAR_DISP_SCREEN;
        }

        else if (key == MK_SW1) // Move up in menu
        {
            if (star == 1)
                star--;
            else if (star == 0 && count > 0)
                count--;
            CLEAR_DISP_SCREEN;
        }

        if (key == MK_SW11) // Select menu option
        {
            CLEAR_DISP_SCREEN;
            switch (count + star)
            {
                case 0:
                    state = e_view_log;
                    break;
                case 1:
                    state = e_clear_log;
                    break;
                case 2:
                    state = e_download_log;
                    break;
                case 3:
                    state = e_set_time;
                    break;
                default:
                    break;
            }
        }

        if (key == MK_SW12) // Return to dashboard
        {
            CLEAR_DISP_SCREEN;
            count = 0;
            state = e_dashboard;
        }
    }
}

/*
 * Function: event_reader
 * Inputs: None
 * Outputs: None
 * Description: Reads events from EEPROM and stores them in the read_ev buffer.
 */
void event_reader(void)
{
    read_address = 0;

    for (int i = 0; i < event_count; i++)
    {
        for (int j = 0; j < 15; j++)
        {
            if (j == 8 || j == 11)
                read_ev[i][j] = ' ';
            else if (j == 14)
                read_ev[i][j] = '\0';
            else
                read_ev[i][j] = read_external_eeprom(read_address++);
        }
    }
}

/*
 * Function: view_log
 * Inputs: None
 * Outputs: None
 * Description: Displays log entries and allows scrolling through them using keypad input.
 */
void view_log(void)
{
    static int last_key = 0xFF;

    if (flagg == 1) // Initialize log view
    {
        CLEAR_DISP_SCREEN;
        event_reader();
        i = 0;
        flagg = 0;
    }

    if (key != last_key) // Check for key press
    {
        last_key = key;

        if (key == MK_SW1) // Scroll up
        {
            if (i > 0)
                i--;
        }

        else if (key == MK_SW2) // Scroll down
        {
            if (i < event_count - 1)
                i++;
        }

        if (key == MK_SW12) // Return to main menu
        {
            CLEAR_DISP_SCREEN;
            flagg = 1;
            state = e_main_menu;
            return;
        }
    }

    if (event_count == 0) // No log found
    {
        clcd_print("NO LOG FOUND", LINE1(0));
        clcd_print("SW12 to EXIT", LINE2(0));
    }
    else // Display log entry
    {
        clcd_print("TIME", LINE1(2));
        clcd_print("EV", LINE1(9));
        clcd_print("SP", LINE1(12));

        char index_str[3];

        index_str[0] = (i / 10) + '0';
        index_str[1] = (i % 10) + '0';
        index_str[2] = '\0';

        clcd_print(index_str, LINE1(0));

        clcd_print(read_ev[i], LINE2(0));
    }
}

/*
 * Function: download_log
 * Inputs: None
 * Outputs: None
 * Description: Downloads log entries via UART and displays the status on CLCD.
 */
void download_log(void)
{
    init_uart(); // Initialize UART for communication

    if (one_time1 == 1) // Initialize log download
    {
        event_reader();
        one_time1 = 0;
    }

    if (event_count == 0) // No log found
    {
        clcd_print("NO LOG FOUND", LINE1(0));
        puts("NO LOG FOUND/NO LOG FOR DOWNLOADS\n\r");
        delay(1000);
    }
    else // Download log
    {
        clcd_print("Downloading...", LINE2(0));
        delay(500);

        puts("VIEW LOG DOWNLOADS:\n\r");
        for (int i = 0; i < event_count; i++)
        {
            puts(read_ev[i]);
            puts("\n\r");
            delay(10);
        }

        clcd_print("Download Complete", LINE2(0));
        delay(1000);
    }

    CLEAR_DISP_SCREEN;
    state = e_main_menu; // Return to main menu
    k = 0;
    star = 0;
    count = 0;
    one_time1 = 1;
}

/*
 * Function: get_time
 * Inputs: None
 * Outputs: None
 * Description: Reads the current time from the RTC and updates the time buffer.
 */
void get_time(void)
{
    clock_reg[0] = read_ds1307(HOUR_ADDR); // Read hours
    clock_reg[1] = read_ds1307(MIN_ADDR); // Read minutes
    clock_reg[2] = read_ds1307(SEC_ADDR); // Read seconds

    if (clock_reg[0] & 0x40) // 12-hour format
    {
        time[0] = '0' + ((clock_reg[0] >> 4) & 0x01);
        time[1] = '0' + (clock_reg[0] & 0x0F);
    }
    else // 24-hour format
    {
        time[0] = '0' + ((clock_reg[0] >> 4) & 0x03);
        time[1] = '0' + (clock_reg[0] & 0x0F);
    }
    time[2] = ':';
    time[3] = '0' + ((clock_reg[1] >> 4) & 0x0F);
    time[4] = '0' + (clock_reg[1] & 0x0F);
    time[5] = ':';
    time[6] = '0' + ((clock_reg[2] >> 4) & 0x0F);
    time[7] = '0' + (clock_reg[2] & 0x0F);
    time[8] = '\0';
}

/*
 * Function: clear_log
 * Inputs: None
 * Outputs: None
 * Description: Clears all log entries from EEPROM and resets the event count.
 */
void clear_log(void)
{
    for (int i = 0; i < address; i++)
    {
        write_external_eeprom(i, 0xFF); // Clear EEPROM
    }

    event_count = 0;
    address = 0x00;

    clcd_print("Clearing...", LINE2(0));
    delay(1000);
    clcd_print("Log Cleared", LINE2(0));
    delay(1000);

    CLEAR_DISP_SCREEN;

    state = e_main_menu; // Return to main menu
    k = 0;
    star = 0;
    count = 0;
}

/*
 * Function: set_time
 * Inputs: None
 * Outputs: None
 * Description: Allows the user to set the time on the RTC using keypad input.
 */
void set_time(void)
{
    if (one12 == 1) // Initialize time set
    {
        key = 0xFF;
        one12 = 0;

        hr = (time[0] - '0') * 10 + (time[1] - '0'); // Extract hours from time buffer
        min = (time[3] - '0') * 10 + (time[4] - '0'); // Extract minutes from time buffer
        sec = (time[6] - '0') * 10 + (time[7] - '0'); // Extract seconds from time buffer
    }

    clcd_print("HH:MM:SS", LINE1(2)); // Display time format on CLCD

    char temp_time[9]; // Temporary buffer to store formatted time

    temp_time[0] = (hr / 10) + '0';
    temp_time[1] = (hr % 10) + '0';
    temp_time[2] = ':';
    temp_time[3] = (min / 10) + '0';
    temp_time[4] = (min % 10) + '0';
    temp_time[5] = ':';
    temp_time[6] = (sec / 10) + '0';
    temp_time[7] = (sec % 10) + '0';
    temp_time[8] = '\0';

    if (time_flag == 0) // Highlight hours
    {
        clcd_print(temp_time, LINE2(2));

        if (delay1 >= 300)
        {
            clcd_putch(HIGHLIGHT_CHAR, LINE2(2));
            clcd_putch(HIGHLIGHT_CHAR, LINE2(3));
        }
    }
    else if (time_flag == 1) // Highlight minutes
    {
        clcd_print(temp_time, LINE2(2));

        if (delay1 >= 300)
        {
            clcd_putch(HIGHLIGHT_CHAR, LINE2(5));
            clcd_putch(HIGHLIGHT_CHAR, LINE2(6));
        }
    }
    else if (time_flag == 2) // Highlight seconds
    {
        clcd_print(temp_time, LINE2(2));

        if (delay1 >= 300)
        {
            clcd_putch(HIGHLIGHT_CHAR, LINE2(8));
            clcd_putch(HIGHLIGHT_CHAR, LINE2(9));
        }
    }

    delay1++;
    if (delay1 > 600)
    {
        delay1 = 0;
    }

    if (key == MK_SW1) // Increment time
    {
        switch (j1)
        {
            case 0: // Increment hours
                hr++;
                if (hr > 23) hr = 0;
                time_flag = 0;
                break;

            case 1: // Increment minutes
                min++;
                if (min > 59) min = 0;
                time_flag = 1;
                break;

            case 2: // Increment seconds
                sec++;
                if (sec > 59) sec = 0;
                time_flag = 2;
                break;
        }
    }

    if (key == MK_SW2) // Switch between hours, minutes, seconds
    {
        j1++;
        if (j1 > 2)
            j1 = 0;

        time_flag = j1;
    }

    if (key == MK_SW11) // Save time to RTC
    {
        time[0] = temp_time[0];
        time[1] = temp_time[1];
        time[3] = temp_time[3];
        time[4] = temp_time[4];
        time[6] = temp_time[6];
        time[7] = temp_time[7];

        write_ds1307(HOUR_ADDR, (hr / 10 << 4) | (hr % 10)); // Write hours to RTC
        write_ds1307(MIN_ADDR, (min / 10 << 4) | (min % 10)); // Write minutes to RTC
        write_ds1307(SEC_ADDR, (sec / 10 << 4) | (sec % 10)); // Write seconds to RTC

        CLEAR_DISP_SCREEN;
        star = 0;
        count = 0;
        state = e_dashboard; // Return to dashboard
    }

    if (key == MK_SW12) // Return to dashboard without saving
    {
        CLEAR_DISP_SCREEN;
        star = 0;
        count = 0;
        state = e_dashboard;
    }
}