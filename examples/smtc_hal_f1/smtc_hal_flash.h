/**
 * @file      smtc_hal_flash.h
 *
 * @brief     FLASH Hardware Abstraction Layer definition for STM32F103CBT6
 */
#ifndef __SMTC_HAL_FLASH_H__
#define __SMTC_HAL_FLASH_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>


/* STM32F103CBT6: 128KB Flash, 最后32KB用于存储 */
#define FLASH_TOTAL_SIZE        0x20000     /* 128KB */
#define FLASH_STORAGE_START     0x08018000  /* 96KB位置开始，保留最后32KB */
#define FLASH_STORAGE_SIZE      0x8000      /* 32KB存储空间 */

#define FLASH_PAGE_NUMBER       (FLASH_TOTAL_SIZE / FLASH_PAGE_SIZE)      /* 128 pages */
#define FLASH_STORAGE_PAGES     (FLASH_STORAGE_SIZE / FLASH_PAGE_SIZE)    /* 32 pages */

#define FLASH_BYTE_EMPTY_CONTENT   0xFF
#define FLASH_OPERATION_MAX_RETRY  4


/* Flash操作函数 */
uint16_t hal_flash_get_page_size(void);
uint8_t hal_flash_erase_page(uint32_t addr, uint8_t nb_page);
uint32_t hal_flash_write_buffer(uint32_t addr, const uint8_t* buffer, uint32_t size);
void hal_flash_read_buffer(uint32_t addr, uint8_t* buffer, uint32_t size);

#ifdef __cplusplus
}
#endif

#endif