/**
 * @file      smtc_hal_flash.c
 *
 * @brief     FLASH Hardware Abstraction Layer implementation for STM32F103CBT6
 */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "smtc_hal_flash.h"
#include "stm32f1xx_hal.h"
#include "smtc_hal_dbg_trace.h"

#define SUCCESS 1
#define FAIL 0

/* 获取地址所在的页号 */
static uint32_t flash_get_page(uint32_t addr)
{
    return (addr - FLASH_BASE) / FLASH_PAGE_SIZE;
}

/* 获取页的起始地址 */
static uint32_t flash_get_page_address(uint32_t page)
{
    return FLASH_BASE + (page * FLASH_PAGE_SIZE);
}

uint16_t hal_flash_get_page_size(void)
{
    return FLASH_PAGE_SIZE;
}

uint8_t hal_flash_erase_page(uint32_t addr, uint8_t nb_page)
{
    uint8_t status = SUCCESS;
    uint8_t hal_status = SUCCESS;
    uint32_t first_page = flash_get_page(addr);
    uint32_t page_error = 0;
    uint8_t retry = 0;
    
    /* 检查地址是否在存储范围内 */
    if(addr < FLASH_STORAGE_START || 
       addr >= FLASH_STORAGE_START + FLASH_STORAGE_SIZE) {
        SMTC_HAL_TRACE_ERROR("Flash erase address out of range: 0x%08X\n", addr);
        return FAIL;
    }
    
    /* 确保不超出存储区域 */
    if(first_page + nb_page > flash_get_page(FLASH_STORAGE_START + FLASH_STORAGE_SIZE)) {
        SMTC_HAL_TRACE_ERROR("Flash erase exceeds storage area\n");
        return FAIL;
    }
    
    FLASH_EraseInitTypeDef erase_init = {
        .TypeErase = FLASH_TYPEERASE_PAGES,
        .PageAddress = flash_get_page_address(first_page),
        .NbPages = nb_page
    };
    
    HAL_FLASH_Unlock();
    
    do {
        hal_status = HAL_FLASHEx_Erase(&erase_init, &page_error);
        retry++;
    } while((hal_status != HAL_OK) && (retry < FLASH_OPERATION_MAX_RETRY));
    
    if(retry >= FLASH_OPERATION_MAX_RETRY) {
        SMTC_HAL_TRACE_ERROR("FLASH erase failed, status: %d\n", hal_status);
        status = FAIL;
    }
    
    HAL_FLASH_Lock();
    
    return status;
}

uint32_t hal_flash_write_buffer(uint32_t addr, const uint8_t* buffer, uint32_t size)
{
    uint8_t status = SUCCESS;
    uint8_t hal_status = SUCCESS;
    uint32_t i;
    uint8_t retry = 0;
    uint16_t half_word;
    uint32_t page_addr;

    /* 检查地址是否在存储范围内 */
    if(addr < FLASH_STORAGE_START || 
       addr + size > FLASH_STORAGE_START + FLASH_STORAGE_SIZE) {
        SMTC_HAL_TRACE_ERROR("Flash write address out of range: 0x%08X, size: %lu\n", 
                             addr, size);
        return 0;
    }
    
    uint32_t first_page = flash_get_page(addr);
    uint32_t last_page = flash_get_page(addr + size - 1);
    uint32_t nb_pages = last_page - first_page + 1;

    page_addr = flash_get_page_address(first_page);
    if(hal_flash_erase_page(page_addr, nb_pages) != SUCCESS) {
        SMTC_HAL_TRACE_ERROR("Flash erase failed\n");
        return 0;
    }

    HAL_FLASH_Unlock();
    
    /* STM32F1只能按半字(16位)写入 */
    for(i = 0; i < size; i += 2) {
        half_word = buffer[i];
        if(i + 1 < size) {
            half_word |= (buffer[i + 1] << 8);
        }
        
        /* 检查Flash是否已擦除 */
        if(*(uint16_t*)(addr + i) != 0xFFFF) {
            SMTC_HAL_TRACE_WARNING("Flash at 0x%08X not erased, value: 0x%04X\n", 
                                   addr + i, *(uint16_t*)(addr + i));
        }
        
        retry = 0;
        do {
            hal_status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, addr + i, half_word);
            retry++;
        } while((hal_status != HAL_OK) && (retry < FLASH_OPERATION_MAX_RETRY));
        
        if(retry >= FLASH_OPERATION_MAX_RETRY) {
            SMTC_HAL_TRACE_ERROR("Flash write failed at 0x%08X, status: %d\n", 
                                 addr + i, hal_status);
            status = FAIL;
            break;
        }
        
        /* 验证写入 */
        if(*(uint16_t*)(addr + i) != half_word) {
            SMTC_HAL_TRACE_ERROR("Flash verify failed at 0x%08X: 0x%04X != 0x%04X\n",
                                 addr + i, *(uint16_t*)(addr + i), half_word);
            status = FAIL;
            break;
        }
    }
    
    HAL_FLASH_Lock();
    
    return status == SUCCESS ? size : 0;
}

void hal_flash_read_buffer(uint32_t addr, uint8_t* buffer, uint32_t size)
{
    /* 检查地址范围 */
    if(addr < FLASH_STORAGE_START || 
       addr + size > FLASH_STORAGE_START + FLASH_STORAGE_SIZE) {
        SMTC_HAL_TRACE_ERROR("Flash read address out of range: 0x%08X, size: %lu\n", 
                             addr, size);
        return;
    }
    
    for(uint32_t i = 0; i < size; i++) {
        buffer[i] = *(uint8_t*)(addr + i);
    }
}