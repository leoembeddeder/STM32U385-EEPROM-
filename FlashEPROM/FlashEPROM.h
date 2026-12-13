
#ifndef FLASHEPROM_H_
#define FLASHEPROM_H_

#include "main.h"


/**
 * @brief Return status used by all SyntropicOS functions.
 */
typedef enum {
    SYN_OK = 0,               /**< Operation completed successfully */
    SYN_ERROR = -1,           /**< Generic error */
    SYN_BUSY = -2,            /**< Resource is busy */
    SYN_TIMEOUT = -3,         /**< Operation timed out */
    SYN_INVALID_PARAM = -4,   /**< Invalid parameter passed */
    SYN_NOT_IMPLEMENTED = -5, /**< Function not implemented by port */
    SYN_NOT_FOUND = -6,       /**< Requested item not found */
} SYN_Status;



typedef struct
{
	uint32_t START_SECTOR;
	uint32_t SECTORS_AMOUNT;

	uint32_t *data; 			// pointer to an array allocated for EEPROM cells // указатель на массив, выделенный под ячейки EEPROM
	uint32_t data_regs_size; 	// size of data array (in bytes) // размер массива данных (в байтах)
	uint8_t CRC_control_flag; 	// Flag for the necessity of calculating and checking CRC // Флаг необходимости вычисления и проверки CRC

	uint32_t _start_addr;		// the address from which writing to flash will begin // адрес, с которого будет начинаться запись во флеш
	uint32_t _start_addr_2nd_page; // the address of the beginning of the second page (provided that more than 1 page of memory is used) - implements "reliable" data storage  // адрес начала второй страницы (при условии использования более 1 страницы памяти) - реализует "надёжное" хранение данных
	uint32_t _end_addr; 		// address of the end of the memory area allocated for EEPROM. // адрес конца области памяти, выделенной под EEPROM.
	uint32_t _res_addr; 		// current address of the end of the last data block. // текущий адрес конца последнего блока данных.
}FLASH_EEPROM_h;


//////////// Private parameters (do not change)
#define _DATAWIDTH 8                                // The length of the word of data is 64 bits - 8 bytes
#define _WIDTHWRITE FLASH_TYPEPROGRAM_DOUBLEWORD    // word length is 64 bits when writing to Flash

#define CRC_CONTROL_ACTIVE 1	// checksum calculation is enabled  
#define CRC_CONTROL_DEACTIVE 0 	// checksum calculation is disabled 

uint32_t _flash_sector_start_addr(uint32_t sector_num);
uint32_t _flash_sector_end_addr(uint32_t sector_num);
void _erase_flash(uint32_t START_SECTOR, uint32_t SECTORS_AMOUNT);

void FlashEEPROM_init(FLASH_EEPROM_h* h,uint32_t start_flash_sector ,uint32_t sectors_amount ,uint32_t *flash_data ,uint32_t data_size_byte, uint32_t CRC_control_flag);
uint32_t read_data_from_FlashEEPROM(FLASH_EEPROM_h *h);
void write_to_FlashEEPROM(FLASH_EEPROM_h *h);
void write_to_FlashEEPROM_if_new_data(FLASH_EEPROM_h* h);


/**
 * @brief Erase a flash sector.
 *
 * @param addr  Start address of the sector (must be sector-aligned).
 * @return SYN_OK on success.
 */
SYN_Status syn_port_flash_erase(uint32_t addr);

/**
 * @brief Read from flash.
 *
 * @param addr  Source address in flash.
 * @param buf   Destination buffer.
 * @param len   Number of bytes to read.
 * @return SYN_OK on success.
 */
SYN_Status syn_port_flash_read(uint32_t addr, void *buf, size_t len);

/**
 * @brief Write to flash.
 *
 * Flash must be erased before writing (writes can only clear bits).
 * The implementation should handle any alignment requirements.
 *
 * @param addr  Destination address in flash.
 * @param buf   Source data.
 * @param len   Number of bytes to write.
 * @return SYN_OK on success.
 */
SYN_Status syn_port_flash_write(uint32_t addr, const void *buf, size_t len);

/**
 * @brief Get the sector size for the given address.
 *
 * @param addr  Address within the sector.
 * @return Sector size in bytes.
 */
uint32_t syn_port_flash_sector_size(uint32_t addr);	
	
#endif /* FLASHPROM_H_ */
