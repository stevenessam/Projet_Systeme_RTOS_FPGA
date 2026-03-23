#include <stdio.h>
#include <stdlib.h>
#include "includes.h"
#include "system.h" // For device addresses and IRQ numbers
#include "alt_types.h" // For alt_u32 and other types
#include "altera_avalon_pio_regs.h" // For I/O operations on PIOs

#define TASK_STACKSIZE 2048
OS_STK task_start_game_stk[TASK_STACKSIZE];
OS_STK task_measure_reaction_stk[TASK_STACKSIZE];
OS_STK task_display_results_stk[TASK_STACKSIZE];

#define TASK_START_GAME_PRIORITY      1
#define TASK_MEASURE_REACTION_PRIORITY 2
#define TASK_DISPLAY_RESULTS_PRIORITY 3

OS_EVENT *StartGameSemaphore;
OS_EVENT *ReactionTimeQueue;
void *ReactionTimeQueueBuffer[10];

volatile INT32U reactionTime = 0;
volatile INT32U trialStartTime = 0;

volatile int edge_capture = 0;  // Global variable to capture the button press

// Memory-mapped I/O base addresses
#define BUTTON_BASE_ADDR  0x8005030
#define HEX0_BASE_ADDR    0x8005080
#define HEX1_BASE_ADDR    0x8005070
#define HEX2_BASE_ADDR    0x8005020
#define HEX3_BASE_ADDR    0x8005040
#define HEX4_BASE_ADDR    0x8005050
#define HEX5_BASE_ADDR    0x8005060
#define LED_BASE_ADDR     0x80050a0
#define TIMER_BASE_ADDR   0x8005000

// Interrupt Handler to capture button presses
static void handle_button_interrupts(void* context, alt_u32 id) {
    volatile int* edge_capture_ptr = (volatile int*) context;
    *edge_capture_ptr = IORD_ALTERA_AVALON_PIO_EDGE_CAP(BUTTON_BASE_ADDR);  // Read the edge capture register
    IOWR_ALTERA_AVALON_PIO_EDGE_CAP(BUTTON_BASE_ADDR, 0);  // Reset the edge capture register
    IORD_ALTERA_AVALON_PIO_EDGE_CAP(BUTTON_BASE_ADDR);  // Read the PIO to delay ISR exit
}

// Initialize the button PIO and register the interrupt handler
static void init_button_pio() {
    void* edge_capture_ptr = (void*) &edge_capture;
    IOWR_ALTERA_AVALON_PIO_IRQ_MASK(BUTTON_BASE_ADDR, 0xf);  // Enable all 4 button interrupts
    IOWR_ALTERA_AVALON_PIO_EDGE_CAP(BUTTON_BASE_ADDR, 0x0);  // Reset edge capture register
    alt_irq_register(KEY_IRQ, edge_capture_ptr, handle_button_interrupts);  // Register the ISR
}

// Button Input Handling Function
int read_button(int button_id) {
    return (edge_capture >> button_id) & 1;
}

void display_on_hex(int hex_id, int value) {
    // Convert input digit (0-15) to the corresponding 7-segment binary encoding
    alt_u8 display;
    switch (value) {
        case 0x0: display = 0x40; break; // "1000000" -> 0x40
        case 0x1: display = 0x79; break; // "1111001" -> 0x79
        case 0x2: display = 0x24; break; // "0100100" -> 0x24
        case 0x3: display = 0x30; break; // "0110000" -> 0x30
        case 0x4: display = 0x19; break; // "0011001" -> 0x19
        case 0x5: display = 0x12; break; // "0010010" -> 0x12
        case 0x6: display = 0x02; break; // "0000010" -> 0x02
        case 0x7: display = 0x78; break; // "1111000" -> 0x78
        case 0x8: display = 0x00; break; // "0000000" -> 0x00
        case 0x9: display = 0x10; break; // "0010000" -> 0x10
        case 0xA: display = 0x08; break; // "0001000" -> 0x08
        case 0xB: display = 0x03; break; // "0000011" -> 0x03
        case 0xC: display = 0x46; break; // "1000110" -> 0x46
        case 0xD: display = 0x21; break; // "0100001" -> 0x21
        case 0xE: display = 0x06; break; // "0000110" -> 0x06
        case 0xF: display = 0x0E; break; // "0001110" -> 0x0E
        default:  display = 0x7F; break; // "1111111" -> 0x7F (All segments ON)
    }

    // Map hex_id to the correct display address
    alt_u32 hex_addr;
    switch (hex_id) {
        case 0: hex_addr = HEX0_BASE_ADDR; break;
        case 1: hex_addr = HEX1_BASE_ADDR; break;
        case 2: hex_addr = HEX2_BASE_ADDR; break;
        case 3: hex_addr = HEX3_BASE_ADDR; break;
        case 4: hex_addr = HEX4_BASE_ADDR; break;
        case 5: hex_addr = HEX5_BASE_ADDR; break;
        default: return; // Invalid hex_id
    }

    // Write the 7-segment encoding to the display
    IOWR_ALTERA_AVALON_PIO_DATA(hex_addr, display);
}


void set_leds(int value) {
    IOWR_ALTERA_AVALON_PIO_DATA(LED_BASE_ADDR, value);

}

int read_timer() {
    volatile int *timer_ptr = (volatile int *)TIMER_BASE_ADDR;
    return *timer_ptr;
}

// Task to start the game
volatile int gameStarted = 0;

void task_start_game(void *pdata) {
    INT8U err;
    while (1) {
        if (!gameStarted) {
            printf("Press button 1 to start the game.\n");

            // Wait for button 1 to be pressed (Interrupt-driven)
            while (!read_button(0)) {
                OSTimeDlyHMSM(0, 0, 0, 100);  // Debounce time
            }

            // Generate random delay for the reaction test
            INT32U randomDelay = (rand() % 3000) + 1000;  // Random delay between 1 and 4 seconds
            printf("Get ready...\n");
            OSTimeDly(randomDelay / (1000 / OS_TICKS_PER_SEC));

            // Light up all red LEDs
            set_leds(0xFF);  // Assuming 0xFF lights up all LEDs
            printf("All LEDs are ON.\n");

            // **Add delay before starting blinking**
            OSTimeDlyHMSM(0, 0, 1, 0);  // 1-second delay (adjust as needed)

            // Start blinking LEDs (even and odd alternately)
            for (int i = 0; i < 10; i++) {  // Blink for 10 cycles
                set_leds(0xAA);  // Even LEDs ON (binary: 10101010)
                OSTimeDlyHMSM(0, 0, 0, 250);  // Delay 250 ms
                set_leds(0x55);  // Odd LEDs ON (binary: 01010101)
                OSTimeDlyHMSM(0, 0, 0, 250);  // Delay 250 ms
            }

            // Signal reaction time task
            trialStartTime = OSTimeGet();
            OSSemPost(StartGameSemaphore);  // Signal reaction measurement task

            // Set gameStarted flag to avoid repeated prompts
            gameStarted = 1;
        }

        // Add a delay to prevent the task from running too often
        OSTimeDlyHMSM(0, 0, 1, 0);  // Wait for 1 second before checking again
    }
}



// Task to measure reaction time
void task_measure_reaction(void *pdata) {
    INT8U err;
    while (1) {
        OSSemPend(StartGameSemaphore, 0, &err);  // Wait for the signal
        if (err == OS_ERR_NONE) {
            printf("Press button 4 as quickly as possible!\n");

            // Wait for button 4 to be pressed
            while (!read_button(3)) {
                OSTimeDlyHMSM(0, 0, 0, 10);  // Debounce time
            }

            // Measure reaction time
            INT32U buttonPressTime = OSTimeGet();
            reactionTime = buttonPressTime - trialStartTime;

            set_leds(0x00);  // Turn off all LEDs


            // Post the reaction time to the queue for display
            OSQPost(ReactionTimeQueue, (void *)&reactionTime);

            // Reset the gameStarted flag for the next game
            gameStarted = 0;
        }
    }
}


// Task to display results
void task_display_results(void *pdata) {
    INT8U err;
    INT32U *receivedReactionTime;
    const INT32U timerFreq = OS_TICKS_PER_SEC;  // Assuming 1 tick = 1ms

    while (1) {
        // Wait for reaction time from the queue
        receivedReactionTime = (INT32U *)OSQPend(ReactionTimeQueue, 0, &err);
        if (err == OS_ERR_NONE) {
            // Convert reaction time to total milliseconds
            INT32U totalMilliseconds = (*receivedReactionTime * 1000) / timerFreq;
            INT32U seconds = totalMilliseconds / 1000;
            INT32U milliseconds = totalMilliseconds % 1000;

            printf("Reaction Time: %u seconds, %u milliseconds\n", seconds, milliseconds);

            // Extract digits for seconds (leftmost 4 digits)
            display_on_hex(5, (seconds / 1000) % 10);  // Thousands digit of seconds
            display_on_hex(4, (seconds / 100) % 10);   // Hundreds digit of seconds
            display_on_hex(3, (seconds / 10) % 10);    // Tens digit of seconds
            display_on_hex(2, seconds % 10);          // Units digit of seconds

            // Extract digits for milliseconds (rightmost 2 digits)
            display_on_hex(1, (milliseconds / 100) % 10);  // Tens digit of milliseconds
            display_on_hex(0, (milliseconds / 10) % 10);  // Tens digit of milliseconds

            // Optional: Add a short delay to prevent display flickering
            OSTimeDlyHMSM(0, 0, 2, 0);  // Delay for 2 seconds
        }
    }
}

// Main function to initialize tasks and the button interrupt system
int main(void) {
    INT8U err;

    // Initialize IPC mechanisms
    StartGameSemaphore = OSSemCreate(0);
    ReactionTimeQueue = OSQCreate(ReactionTimeQueueBuffer, 10);

    if (StartGameSemaphore == NULL || ReactionTimeQueue == NULL) {
        printf("Failed to create IPC mechanisms.\n");
        return -1;
    }

    // Initialize button interrupt handling
    init_button_pio();

    // Create tasks
    OSTaskCreateExt(task_start_game,
                    NULL,
                    (void *)&task_start_game_stk[TASK_STACKSIZE - 1],
                    TASK_START_GAME_PRIORITY,
                    TASK_START_GAME_PRIORITY,
                    task_start_game_stk,
                    TASK_STACKSIZE,
                    NULL,
                    OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);

    OSTaskCreateExt(task_measure_reaction,
                    NULL,
                    (void *)&task_measure_reaction_stk[TASK_STACKSIZE - 1],
                    TASK_MEASURE_REACTION_PRIORITY,
                    TASK_MEASURE_REACTION_PRIORITY,
                    task_measure_reaction_stk,
                    TASK_STACKSIZE,
                    NULL,
                    OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);

    OSTaskCreateExt(task_display_results,
                    NULL,
                    (void *)&task_display_results_stk[TASK_STACKSIZE - 1],
                    TASK_DISPLAY_RESULTS_PRIORITY,
                    TASK_DISPLAY_RESULTS_PRIORITY,
                    task_display_results_stk,
                    TASK_STACKSIZE,
                    NULL,
                    OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);

    // Start the OS
    OSStart();

    return 0;
}
