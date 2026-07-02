#include <NXP/iolpc2124.h>  // Correct folder path for IAR ARM compiler v9.x
#include <intrinsics.h>     // Gives access to __no_operation()

// Simple delay function adjusted for standard IAR compilation
void delay_ms(unsigned int ms) {
    unsigned int i, j;
    for(i = 0; i < ms; i++) {
        for(j = 0; j < 8000; j++) {
            __no_operation(); // Safe built-in intrinsic NOP instruction
        }
    }
}

// Initialize UART0 Peripheral
void UART0_Init(unsigned int baud) {
    unsigned int scalar;
    
    // 1. Configure Pin Function Select Register
    // Set P0.0 as TxD0 and P0.1 as RxD0
    PINSEL0 &= ~0x0000000F; // Clear bits 0-3
    PINSEL0 |=  0x00000005; // Set bits 0 and 2 for UART0 function
    
    // 2. Enable Divisor Latch Access Bit (DLAB) to configure baud rate
    U0LCR = 0x83; // 8 bits, no Parity, 1 Stop bit, DLAB = 1
    
    // 3. Calculate Baud Rate Divisor assuming PCLK = 60MHz (VPBDIV = 1)
    // Divisor = PCLK / (16 * Baud)
    scalar = 60000000 / (16 * baud);
    
    U0DLL = scalar & 0xFF;        // Lower byte
    U0DLM = (scalar >> 8) & 0xFF; // Upper byte
    
    // 4. Disable DLAB to lock the baud rate configuration
    U0LCR &= ~0x80; // DLAB = 0
}

// Send a single character over UART0
void UART0_SendChar(char ch) {
    // Wait until Transmit Holding Register (THR) is empty
    while (!(U0LSR & 0x20));
    U0THR = ch;
}

// Send an entire text string over UART0
void UART0_SendString(const char* str) {
    while (*str) {
        UART0_SendChar(*str++);
    }
}

int main(void) {
    // Direct memory access mapping to the VPBDIV hardware register (0xE01FC100).
    // Bypasses IAR header variations and forces peripheral simulation clocks to 60MHz.
    *((volatile unsigned char *)0xE01FC100) = 0x01; 
    
    // Initialize serial communication at standard 9600 Baud
    UART0_Init(9600);
    
    // Clear display baseline string
    UART0_SendString("\r\n--- EEU Smart Meter System Online ---\r\n");
    delay_ms(500);

    // Infinite execution loop
    while(1) {
        // Broadcast active telemetry heartbeat
        UART0_SendString("Telemetry Status: VOLTAGE=221.4V | CURRENT=4.2A | ACTIVE\r\n");
        
        // Toggle an external diagnostic delay loop
        delay_ms(1500);
    }
}