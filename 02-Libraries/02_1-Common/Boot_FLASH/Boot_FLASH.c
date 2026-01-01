//
// Created by capting on 2025/12/26.
// Boot Flash Driver for STM32F411CEU6
// Using register-level operations (not HAL)
//

#include "Boot_FLASH.h"
#include <stddef.h>

#include "stm32f4xx.h"
#include "stm32f411xe.h"

//******************************** Includes *********************************//
//---------------------------------------------------------------------------//
//********************************* define **********************************//
#ifdef LOG_TAG
    #undef LOG_TAG
    #define LOG_TAG "boot_flash"
#else
    #define LOG_TAG "boot_flash"
#endif

#ifdef DEBUG
#undef DEBUG
#define DEBUG
#else
#define DEBUG
#endif

#undef DEBUG

#ifdef DEBUG
    #define DEBUG_LOG(x,...)   log_d(x,##__VA_ARGS__)
    #define ERROR_LOG(x,...)   log_e(x,##__VA_ARGS__)
#else
    #define DEBUG_LOG(x,...)    do { (void)0; } while(0)
    #define ERROR_LOG(x,...)    do { (void)0; } while(0)
#endif

#define NULL_CHECK(x) do{                                     \
                            if(NULL == x){                    \
                                ERROR_LOG("check null ptr");  \
                                goto NULL_ERROR;              \
                            }                                 \
                      }while (0)

#define RETURN_CHECK(x) do{                                   \
                            if(INFLASH_OK != x){              \
                                ERROR_LOG("function is ng");  \
                                goto RETURN_ERROR;            \
                            }                                 \
                         }while (0)

#define CRITICAL_ENABLE()  p_flash->p_critical->critical_enable()
#define CRITICAL_DISABLE() p_flash->p_critical->critical_disable()
#define DELAY_MS(ms)       p_flash->p_os_yield->delay_ms(ms)

//* Flash register addresses (from STM32F4xx.h)
#define FLASH_REG_BASE          0x40023C00UL
#define FLASH_KEYR              (*((volatile uint32_t*)(FLASH_REG_BASE + 0x04UL)))
#define FLASH_SR                (*((volatile uint32_t*)(FLASH_REG_BASE + 0x0CUL)))
#define FLASH_CR                (*((volatile uint32_t*)(FLASH_REG_BASE + 0x10UL)))
#define FLASH_OPTCR             (*((volatile uint32_t*)(FLASH_REG_BASE + 0x14UL)))
#define FLASH_ACR               (*((volatile uint32_t*)(FLASH_REG_BASE + 0x00UL)))

#define FLASH_SR_ALL_ERRORS     (FLASH_SR_OPERR | FLASH_SR_WRPERR | FLASH_SR_PGAERR | FLASH_SR_PGPERR | FLASH_SR_PGSERR)

#define FLASH_IS_LOCKED()       (FLASH_CR & FLASH_CR_LOCK)
#define FLASH_IS_BUSY()         (FLASH_SR & FLASH_SR_BSY)
//********************************* define **********************************//
//---------------------------------------------------------------------------//
//******************************** Function *********************************//

/**
 * @brief Clear all Flash error flags
 */
static void flash_clear_errors(void)
{
    FLASH_SR |= FLASH_SR_ALL_ERRORS;
}

/**
 * @brief Wait for Flash operation to complete
 * @param p_flash Pointer to flash driver structure
 * @return in_flash_status_t
 */
static in_flash_status_t flash_wait_ready(inter_flash_driver_t* p_flash)
{
    uint32_t timeout = FLASH_TIMEOUT_VALUE;

    while (FLASH_IS_BUSY() && (timeout > 0))
    {
        timeout--;
    }

    if (timeout == 0)
    {
        ERROR_LOG("flash wait timeout");
        return INFLASH_ERRORTIMEOUT;
    }

    //* Check for errors
    if (FLASH_SR & FLASH_SR_ALL_ERRORS)
    {
        ERROR_LOG("flash error flags: 0x%08X", FLASH_SR);
        return INFLASH_ERROR;
    }

    return INFLASH_OK;
}

/**
 * @brief Unlock Flash control register
 * @param p_flash Pointer to flash driver structure
 * @return in_flash_status_t
 */
static in_flash_status_t flash_unlock(inter_flash_driver_t* p_flash)
{
    NULL_CHECK(p_flash);

    if (!FLASH_IS_LOCKED())
    {
        DEBUG_LOG("flash already unlocked");
        return INFLASH_OK;
    }

    CRITICAL_ENABLE();
    FLASH_KEYR = FLASH_KEY1;
    FLASH_KEYR = FLASH_KEY2;
    CRITICAL_DISABLE();

    if (FLASH_IS_LOCKED())
    {
        ERROR_LOG("flash unlock failed");
        return INFLASH_ERROR;
    }

    DEBUG_LOG("flash unlock success");
    return INFLASH_OK;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief Lock Flash control register
 * @param p_flash Pointer to flash driver structure
 * @return in_flash_status_t
 */
static in_flash_status_t flash_lock(inter_flash_driver_t* p_flash)
{
    NULL_CHECK(p_flash);

    CRITICAL_ENABLE();
    FLASH_CR |= FLASH_CR_LOCK;
    CRITICAL_DISABLE();

    DEBUG_LOG("flash lock success");
    return INFLASH_OK;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief Erase specified Flash sector
 * @param p_flash Pointer to flash driver structure
 * @param sector Sector number to erase
 * @return in_flash_status_t
 */
static in_flash_status_t flash_erase_sector(inter_flash_driver_t* p_flash,
                                             flash_sector_t sector)
{
    in_flash_status_t ret = INFLASH_OK;

    NULL_CHECK(p_flash);

    if (sector > FLASH_SECTOR_7)
    {
        ERROR_LOG("invalid sector number: %d", sector);
        return INFLASH_ERRORPARAMETER;
    }

    DEBUG_LOG("erase sector %d start", sector);

    //* Wait for Flash to be ready
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* Clear errors
    flash_clear_errors();

    //* Set sector erase mode and select sector
    FLASH_CR &= ~FLASH_CR_MER;
    FLASH_CR |= FLASH_CR_SER;
    FLASH_CR &= ~FLASH_CR_SNB_Msk;
    FLASH_CR |= ((uint32_t)sector << FLASH_CR_SNB_Pos);

    //* Start erase operation
    FLASH_CR |= FLASH_CR_STRT;
    CRITICAL_DISABLE();

    //* Wait for erase to complete
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* Clear SER bit
    FLASH_CR &= ~FLASH_CR_SER;
    CRITICAL_DISABLE();

    DEBUG_LOG("erase sector %d success", sector);
    return ret;

RETURN_ERROR:
    CRITICAL_DISABLE();
    ERROR_LOG("erase sector %d failed", sector);
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief Mass erase all Flash sectors
 * @param p_flash Pointer to flash driver structure
 * @return in_flash_status_t
 */
static in_flash_status_t flash_mass_erase(inter_flash_driver_t* p_flash)
{
    in_flash_status_t ret = INFLASH_OK;

    NULL_CHECK(p_flash);

    DEBUG_LOG("mass erase start");

    //* Wait for Flash to be ready
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* Clear errors
    flash_clear_errors();

    //* Set mass erase mode
    FLASH_CR &= ~FLASH_CR_SER;
    FLASH_CR |= FLASH_CR_MER;

    //* Start mass erase
    FLASH_CR |= FLASH_CR_STRT;
    CRITICAL_DISABLE();

    //* Wait for erase to complete
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* Clear MER bit
    FLASH_CR &= ~FLASH_CR_MER;
    CRITICAL_DISABLE();

    DEBUG_LOG("mass erase success");
    return ret;

RETURN_ERROR:
    CRITICAL_DISABLE();
    ERROR_LOG("mass erase failed");
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief Write data to Flash
 * @param p_flash Pointer to flash driver structure
 * @param address Destination address
 * @param p_data Pointer to data buffer
 * @param len Length of data in bytes
 * @return in_flash_status_t
 */
static in_flash_status_t flash_write(inter_flash_driver_t* p_flash,
                                     uint32_t address,
                                     uint8_t* p_data,
                                     uint32_t len)
{
    in_flash_status_t ret = INFLASH_OK;
    uint32_t i;
    uint32_t* p_dest = (uint32_t*)address;
    uint32_t* p_src = (uint32_t*)p_data;
    uint32_t word_count = (len + 3) / 4;

    NULL_CHECK(p_flash);
    NULL_CHECK(p_data);

    if (0 == len)
    {
        ERROR_LOG("input len is 0");
        return INFLASH_ERRORPARAMETER;
    }

    //* Check if address is in Flash memory range
    if (address < FLASH_BASE_ADDR || address > (FLASH_BASE_ADDR + 512 * 1024))
    {
        ERROR_LOG("invalid flash address: 0x%08X", address);
        return INFLASH_ERRORPARAMETER;
    }

    //* Check if address is word-aligned
    if (address & 0x3)
    {
        ERROR_LOG("address not word-aligned: 0x%08X", address);
        return INFLASH_ERRORPARAMETER;
    }

    DEBUG_LOG("flash write to 0x%08X, len %d bytes", address, len);

    //* Wait for Flash to be ready
    ret = flash_wait_ready(p_flash);

    CRITICAL_ENABLE();
    //* Clear errors
    flash_clear_errors();

    //* Set programming mode (word programming)
    FLASH_CR &= ~FLASH_CR_PSIZE_Msk;
    FLASH_CR |= (FLASH_PROGRAM_SIZE_WORD << FLASH_CR_PSIZE_Pos);

    //* Enable programming
    FLASH_CR |= FLASH_CR_PG;
    CRITICAL_DISABLE();

    //* Write data word by word
    for (i = 0; i < word_count; i++)
    {
        p_dest[i] = p_src[i];

        //* Wait for programming to complete
        ret = flash_wait_ready(p_flash);
        if (INFLASH_OK != ret)
        {
            ERROR_LOG("flash write failed at word %d", i);
            goto WRITE_ERROR;
        }
    }

    CRITICAL_ENABLE();
    //* Disable programming
    FLASH_CR &= ~FLASH_CR_PG;
    CRITICAL_DISABLE();

    DEBUG_LOG("flash write success");
    return ret;

WRITE_ERROR:
    CRITICAL_DISABLE();
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief Read data from Flash
 * @param p_flash Pointer to flash driver structure
 * @param address Source address
 * @param p_data Pointer to data buffer
 * @param len Length of data in bytes
 * @return in_flash_status_t
 */
static in_flash_status_t flash_read(inter_flash_driver_t* p_flash,
                                    uint32_t address,
                                    uint8_t* p_data,
                                    uint32_t len)
{
    uint8_t* p_src = (uint8_t*)address;
    uint32_t i;

    NULL_CHECK(p_flash);
    NULL_CHECK(p_data);

    if (0 == len)
    {
        ERROR_LOG("input len is 0");
        return INFLASH_ERRORPARAMETER;
    }

    //* Check if address is in Flash memory range
    if (address < FLASH_BASE_ADDR || address > (FLASH_BASE_ADDR + 512 * 1024))
    {
        ERROR_LOG("invalid flash address: 0x%08X", address);
        return INFLASH_ERRORPARAMETER;
    }

    DEBUG_LOG("flash read from 0x%08X, len %d bytes", address, len);

    //* Direct memory access - Flash can be read like normal memory
    for (i = 0; i < len; i++)
    {
        p_data[i] = p_src[i];
    }

    DEBUG_LOG("flash read success");
    return INFLASH_OK;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief Enable write protection for a sector
 * @param p_flash Pointer to flash driver structure
 * @param sector Sector number to protect
 * @return in_flash_status_t
 */
static in_flash_status_t flash_enable_write_protection(inter_flash_driver_t* p_flash,
                                                         flash_sector_t sector)
{
    in_flash_status_t ret = INFLASH_OK;
    uint32_t optcr_value;

    NULL_CHECK(p_flash);

    if (sector > FLASH_SECTOR_7)
    {
        ERROR_LOG("invalid sector number: %d", sector);
        return INFLASH_ERRORPARAMETER;
    }

    DEBUG_LOG("enable write protection for sector %d", sector);

    //* Wait for Flash to be ready
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* Unlock option bytes
    FLASH_OPTCR &= ~FLASH_OPTCR_OPTLOCK;

    //* Wait for option unlock
    while (FLASH_OPTCR & FLASH_OPTCR_OPTLOCK)
    {
        asm("nop");
    }

    //* Clear nWRP bit for the sector (enable write protection)
    optcr_value = FLASH_OPTCR;
    optcr_value &= ~(1UL << (FLASH_OPTCR_nWRP_Pos + sector));

    //* Write new option configuration
    FLASH_OPTCR = optcr_value;

    //* Start option programming
    FLASH_OPTCR |= FLASH_OPTCR_OPTSTRT;
    CRITICAL_DISABLE();

    //* Wait for operation to complete
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    DEBUG_LOG("write protection enabled for sector %d", sector);
    return ret;

RETURN_ERROR:
    CRITICAL_DISABLE();
    ERROR_LOG("enable write protection failed for sector %d", sector);
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief Disable write protection for a sector
 * @param p_flash Pointer to flash driver structure
 * @param sector Sector number to unprotect
 * @return in_flash_status_t
 */
static in_flash_status_t flash_disable_write_protection(inter_flash_driver_t* p_flash,
                                                           flash_sector_t sector)
{
    in_flash_status_t ret = INFLASH_OK;
    uint32_t optcr_value;

    NULL_CHECK(p_flash);

    if (sector > FLASH_SECTOR_7)
    {
        ERROR_LOG("invalid sector number: %d", sector);
        return INFLASH_ERRORPARAMETER;
    }

    DEBUG_LOG("disable write protection for sector %d", sector);

    //* Wait for Flash to be ready
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* Unlock option bytes
    FLASH_OPTCR &= ~FLASH_OPTCR_OPTLOCK;

    //* Wait for option unlock
    while (FLASH_OPTCR & FLASH_OPTCR_OPTLOCK)
    {
        asm("nop");
    }

    //* Set nWRP bit for the sector (disable write protection)
    optcr_value = FLASH_OPTCR;
    optcr_value |= (1UL << (FLASH_OPTCR_nWRP_Pos + sector));

    //* Write new option configuration
    FLASH_OPTCR = optcr_value;

    //* Start option programming
    FLASH_OPTCR |= FLASH_OPTCR_OPTSTRT;
    CRITICAL_DISABLE();

    //* Wait for operation to complete
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    DEBUG_LOG("write protection disabled for sector %d", sector);
    return ret;

RETURN_ERROR:
    CRITICAL_DISABLE();
    ERROR_LOG("disable write protection failed for sector %d", sector);
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief Initialize Flash driver (configure latency and prefetch)
 * @param p_flash Pointer to flash driver structure
 * @return in_flash_status_t
 */
static in_flash_status_t flash_init(inter_flash_driver_t* p_flash)
{
    in_flash_status_t ret = INFLASH_OK;

    NULL_CHECK(p_flash);

    DEBUG_LOG("flash init start");

    //* Wait for Flash to be ready
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* Configure Flash latency for 100 MHz (5 wait states)
    FLASH_ACR &= ~FLASH_ACR_LATENCY_Msk;
    FLASH_ACR |= (5UL << FLASH_ACR_LATENCY_Pos);

    //* Enable prefetch
    FLASH_ACR |= FLASH_ACR_PRFTEN;

    //* Enable instruction cache
    FLASH_ACR |= FLASH_ACR_ICEN;

    //* Enable data cache
    FLASH_ACR |= FLASH_ACR_DCEN;
    CRITICAL_DISABLE();

    DEBUG_LOG("flash init success");
    return ret;

RETURN_ERROR:
    CRITICAL_DISABLE();
    ERROR_LOG("flash init failed");
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief Instantiate Flash driver
 * @param p_flash Pointer to flash driver structure
 * @param p_os_yield Pointer to OS yield interface
 * @param p_critical Pointer to critical section interface
 * @return in_flash_status_t
 */
in_flash_status_t flash_inst(inter_flash_driver_t* p_flash,
                             os_yield_t* p_os_yield,
                             critical_interface_t* p_critical)
{
    in_flash_status_t ret = INFLASH_OK;

    DEBUG_LOG("=============flash inst start==========");

    NULL_CHECK(p_flash);
    NULL_CHECK(p_os_yield);
    NULL_CHECK(p_os_yield->delay_ms);
    NULL_CHECK(p_critical);
    NULL_CHECK(p_critical->critical_enable);
    NULL_CHECK(p_critical->critical_disable);

    //* Initialize driver structure
    p_flash->p_os_yield = p_os_yield;
    p_flash->p_critical = p_critical;

    //* Assign function pointers
    p_flash->pf_flash_init = flash_init;
    p_flash->pf_flash_unlock = flash_unlock;
    p_flash->pf_flash_lock = flash_lock;
    p_flash->pf_flash_erase_sector = flash_erase_sector;
    p_flash->pf_flash_mass_erase = flash_mass_erase;
    p_flash->pf_flash_write = flash_write;
    p_flash->pf_flash_read = flash_read;
    p_flash->pf_flash_enable_write_protection = flash_enable_write_protection;
    p_flash->pf_flash_disable_write_protection = flash_disable_write_protection;

    //* Initialize Flash
    ret = flash_init(p_flash);
    if (INFLASH_OK != ret)
    {
        ERROR_LOG("flash init is ng");
        return ret;
    }

    DEBUG_LOG("======flash inst is end=========");
    return ret;

NULL_ERROR:
    ERROR_LOG("flash inst check null ptr");
    return INFLASH_ERROR;
}
