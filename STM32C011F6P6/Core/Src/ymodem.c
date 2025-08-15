/*
 * ymodem.c
 *
 *  Created on: Aug 12, 2025
 *      Author: Dawid Brüning (né Murawski), dawid.bruening@gmx.de
 */

#include "ymodem.h"
#include "debug.h"
#include "uart_dma.h"
#include <string.h>
#include <stdio.h>

#define SOH   0x01 // 128 bytes
#define STX   0x02 // 1024 bytes
#define EOT   0x04
#define ACK   0x06
#define NAK   0x15
#define CAN   0x18
#define CRCCHR 'C'

static UART_HandleTypeDef *uart_cam;

static uint16_t crc16_ccitt(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t j = 0; j < 8; j++)
            crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
    }
    return crc;
}

static int dma_read_byte(uint8_t *ch, uint32_t timeout_ms)
{
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < timeout_ms) {
        if (UART_DMA_Available() > 0) {
            *ch = UART_DMA_ReadByte();
            return 0;
        }
    }
    return -1;
}

static void uart_write(const uint8_t *buf, uint16_t len)
{
    HAL_UART_Transmit(uart_cam, (uint8_t *)buf, len, HAL_MAX_DELAY);
}

static int send_packet(const uint8_t *data, int pkt_no, uint8_t block_size_flag)
{
    uint16_t payload_size = (block_size_flag == STX) ? 1024 : 128;
    uint8_t pkt[3 + 1024 + 2]; // header + max payload + CRC

    pkt[0] = block_size_flag;
    pkt[1] = pkt_no;
    pkt[2] = 0xFF - pkt_no;
    memcpy(&pkt[3], data, payload_size);

    uint16_t crc = crc16_ccitt(&pkt[3], payload_size);
    pkt[3 + payload_size]     = (crc >> 8) & 0xFF;
    pkt[3 + payload_size + 1] = crc & 0xFF;

    dbg_printf("[YMODEM] Sending packet #%d, size=%d, CRC=0x%04X\n", pkt_no, payload_size, crc);
    uart_write(pkt, 3 + payload_size + 2);

    uint8_t resp;
    if (dma_read_byte(&resp, 1000) != 0) {
        dbg_printf("[YMODEM] Timeout waiting for ACK\n");
        return YMODEM_TIMEOUT;
    }
    dbg_printf("[YMODEM] Got response 0x%02X\n", resp);
    if (resp == ACK)
        return YMODEM_OK;
    return YMODEM_ERR;
}

int YMODEM_Send(const uint8_t *data, uint32_t size, const char *filename, UART_HandleTypeDef *huart, uint8_t skip_initial_c)
{
    uart_cam = huart;
    uint8_t ch;
    int pkt_no = 0; // Reset packet counter here for every transfer

    UART_DMA_Flush(); // NEW: clear any pending bytes from ring buffer

    dbg_printf("[YMODEM] Waiting for initial 'C'...\n");
    if (!skip_initial_c) {
        if (dma_read_byte(&ch, 30000) != 0 || ch != CRCCHR) {
            dbg_printf("[YMODEM] No 'C' received, aborting\n");
            return YMODEM_TIMEOUT;
        }
        dbg_printf("[YMODEM] Got 'C', starting transfer\n");
    } else {
        dbg_printf("[YMODEM] Skipping wait for initial 'C' (already received)\n");
    }

    // --- Block 0: header ---
    uint8_t blk0[1024] = {0};
    snprintf((char *)blk0, sizeof(blk0), "%s", filename);
    snprintf((char *)&blk0[strlen(filename) + 1],
             sizeof(blk0) - strlen(filename) - 1, "%lu", size);

    if (send_packet(blk0, pkt_no++, STX) != YMODEM_OK)
        return YMODEM_ERR;

    if (dma_read_byte(&ch, 5000) != 0 || ch != CRCCHR) {
        dbg_printf("[YMODEM] Expected 'C' after header, got 0x%02X\n", ch);
        return YMODEM_TIMEOUT;
    }

    // --- Data block ---
    uint8_t blk[1024];
    memset(blk, 0x1A, sizeof(blk)); // padding
    memcpy(blk, data, size);

    if (send_packet(blk, pkt_no++, STX) != YMODEM_OK)
        return YMODEM_ERR;

    // --- EOT ---
    uint8_t eot = EOT;
    dbg_printf("[YMODEM] Sending EOT\n");
    uart_write(&eot, 1);
    if (dma_read_byte(&ch, 1000) != 0 || ch != ACK) {
        dbg_printf("[YMODEM] No ACK after EOT\n");
        return YMODEM_TIMEOUT;
    }

    // --- Batch end packet ---
    memset(blk0, 0, sizeof(blk0));
    if (send_packet(blk0, pkt_no++, STX) != YMODEM_OK)
        return YMODEM_ERR;

    dbg_printf("[YMODEM] Transfer complete\n");
    return YMODEM_OK;
}
