/*
 * jailbreak.c
 *
 *  Created on: Aug 12, 2025
 *      Author: Dawid Brüning (né Murawski), dawid.bruening@gmx.de
 */

#include "jailbreak.h"
#include "debug.h"
#include "uart_dma.h"
#include "ymodem.h"
#include "main.h"
#include <string.h>

// External UART handles
extern UART_HandleTypeDef huart1; // Camera UART
extern UART_HandleTypeDef huart2; // Debug UART

// Binary payloads
static const uint8_t payload1[] = { 0x56, 0x30, 0x03, 0xEB }; //Patch loadk to jump back to console instead of booting
//static const uint8_t payload2[] = { 0x00, 0x40, 0xA0, 0xE3 }; //Patch debug to accept any password
static const uint8_t payload2[] = { 0x2C, 0x07, 0x00, 0xEB }; //Load config of "00A41400 DS-2TP31-3AUF" instead of "00A41402 DS-2TP31B-3AUF"

// Helper: send string command to camera
static void send_cmd(const char *cmd)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)cmd, strlen(cmd), HAL_MAX_DELAY);
}

// Helper: run a YMODEM transfer with optional initial 'C' wait
static int send_payload(const char *filename, const uint8_t *data, uint32_t size)
{
    uint8_t skip_c = 0;

    dbg_printf("[Sender]: Waiting for 'C' from receiver...\n");
    if (UART_DMA_WaitFor("C", 30000, 1)) {
        dbg_printf("[Sender]: <- CRC / G\n");
        skip_c = 1; // We already saw the 'C'
    } else {
        dbg_printf("[Sender]: Timeout waiting for 'C'\n");
        return 0;
    }

    UART_DMA_Flush(); // Clear any residual data before starting transfer

    if (YMODEM_Send(data, size, filename, &huart1, skip_c) != YMODEM_OK) {
        dbg_printf("[Sender]: YMODEM transfer failed!\n");
        return 0;
    }
    return 1;
}

void Jailbreak_Run(void)
{
    dbg_printf("[JB] Starting jailbreak sequence...\n");

    // Step 1: Ctrl+u trigger: interrupt boot and go into menu
    dbg_printf("[JB] Waiting for camera prompt: Ctrl+u\n");
    if (!UART_DMA_WaitFor("Ctrl+u", 5000, 1)) {
        dbg_printf("[JB] Timeout waiting for Ctrl+u. Aborting.\n");
        return;
    }
    dbg_printf("[JB] Trigger detected. Sending Ctrl+U...\n");
    uint8_t ctrl_u = 0x15;
    HAL_UART_Transmit(&huart1, &ctrl_u, 1, HAL_MAX_DELAY);

    // Step 2: Patch loadk to jump back to console instead of booting
    if (!UART_DMA_WaitFor("HKVS #", 10000, 1)) { dbg_printf("[JB] Timeout at Step 2.\n"); return; }
    dbg_printf("[Sender]: Sending command -> loady 0x80e34330\n");
    send_cmd("loady 0x80e34330\r\n");
    if (!send_payload("payload1.bin", payload1, sizeof(payload1))) return;

    // Step 3: loadk
    if (!UART_DMA_WaitFor("HKVS #", 10000, 1)) { dbg_printf("[JB] Timeout at Step 3.\n"); return; }
    dbg_printf("[Sender]: Sending command -> loadk\n");
    send_cmd("loadk\r\n");

   /* // Step 4: loady 0x8045ddbc + payload2
    if (!UART_DMA_WaitFor("HKVS #", 10000, 1)) { dbg_printf("[JB] Timeout at Step 4.\n"); return; }
    dbg_printf("[Sender]: Sending command -> loady 0x8045ddbc\n");
    send_cmd("loady 0x8045ddbc\r\n");
    if (!send_payload("payload2.bin", payload2, sizeof(payload2))) return;*/

    // Step 4: loady 0x80097514 + payload2
    if (!UART_DMA_WaitFor("HKVS #", 10000, 1)) { dbg_printf("[JB] Timeout at Step 5.\n"); return; }
    dbg_printf("[Sender]: Sending command -> loady 0x80097514\n");
    send_cmd("loady 0x80097514\r\n");
    if (!send_payload("payload2.bin", payload2, sizeof(payload2))) return;

    // Step 5: Boot
    if (!UART_DMA_WaitFor("HKVS #", 10000, 1)) { dbg_printf("[JB] Timeout at Step 6.\n"); return; }
    dbg_printf("[Sender]: Sending command -> go 0x80008000\n");
    send_cmd("go 0x80008000\r\n");

    dbg_printf("[JB] Jailbreak sequence completed successfully!\n");
}
