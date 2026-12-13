/*
 *
 	ENG
 	* To use the library, you need:
	* 	1) Create a FLASH_EEPROM_h structure. This structure stores the virtual EEPROM settings.
	* 	Multiple structures can be created to emulate multiple EEPROM memory areas.
	* 	Example:
	* 		FLASH_EEPROM_h flash_h;
	*
	* 	(i) When creating multiple virtual EEPROM memory areas, ensure that they do not overlap in the flash memory.
	*
	* 	2) Create an int32_t or uint32_t array with the data to be stored in the flash memory.
	* 	Each array element can be considered an EEPROM memory register.
	* 	Example:
	* 		int32_t flash_data[5] = {0,};
	*
	* 	3) Call FlashEEPROM_init() and pass the virtual EEPROM memory settings:
	*	Example:
	* 		FlashEEPROM_init(&flash_h, FLASH_SECTOR_6, 2, (uint32_t *)flash_data, sizeof(flash_data), CRC_CONTROL_ACTIVE);
	*
	* 	(i) When defining the starting sector (e.g., FLASH_SECTOR_6) and the number of sectors (e.g., 2), it is important to ensure that the specified memory area
	* 	does not conflict with program memory and does not extend beyond the microcontroller's memory limits.
	*
	* 	4) To write data, it is recommended to use the write_to_FlashEEPROM_if_new_data() function.
	* 	This function saves data only if the data in the flash_data array differs from the last saved data. * This saves memory resources and improves programming ease.
	* 	Example:
	* 		write_to_FlashEEPROM_if_new_data(&flash_h);
	*
	* 	5) To write data to memory, you can also use the write_to_FlashEEPROM() function.
	* 	This function will forcefully write all data from the flash_data array to the EEPROM, without checking it against what has already been written.
	* 	Example:
	* 		write_to_FlashEEPROM(&flash_h)
	*
	* 	6) To read data from memory, use the read_data_from_FlashEEPROM() function.
	* 	This function will read data from memory and save it to the corresponding cells (registers) of the flash_data array.
	* 	Example:
	* 		read_data_from_FlashEEPROM(&flash_h);
	*
	* 	(i) The function returns
	* 	0 on successful reading,
	* 	1 if the data is corrupted but recovered successfully (reading previously written data) (only if checksum calculation is enabled)
	* 	2 if the given, confirmed data is not found (only if checksum calculation is enabled)
	*
	* 	7) Enjoy life =)
	*
	* (i) If the FLASH_EEPROM_h structure settings are changed (number of registers, starting sector, number of sectors, etc.)
	* all previously written data is considered incorrect. It should be updated upon first power-on.
	*
	* (i) By default, the flash memory in the stm32 microcontroller is filled with 0xFFFFFFFF. When reading the memory for the first time
	* (when no values ​​have yet been written), 0xFFFFFFFF will be read. This can be critical for some programs.
	*
	* (i) This library implements "safe" data overwriting: when the memory is full, the first page is cleared first,
	* data is saved to it, and then all subsequent pages are cleared. This prevents data loss in the event, for example,
	* of a power outage during a memory erase.
	* The "safe" overwriting mechanism only works if more than one flash memory sector is allocated for EEPROM emulation.
	*
	* (i) The FlashSectors.h file contains descriptions of the flash memory sectors of several microcontrollers. This description is necessary for
	* the correct operation of library functions. If you need to use a microcontroller that is not listed in FlashSectors.h,
	* describe its flash memory structure similarly to existing ones.
	*
	*/

#include "FlashEPROM.h"
#include "FlashSectors.h"
#include <string.h>


#define STM32U3_FLASH_BASE      0x08000000U
#define STM32U3_PAGE_SIZE       4096U       /* 4 KB per page on STM32U385 */

/* ── Sector / Page Size ─────────────────────────────────────────────────── */

uint32_t syn_port_flash_sector_size(uint32_t addr)
{
    (void)addr;
    return STM32U3_PAGE_SIZE; /* 4096 bytes */
}

/* ── Page Erase ─────────────────────────────────────────────────────────── */

SYN_Status syn_port_flash_erase(uint32_t addr)
{
    HAL_FLASH_Unlock();

    /* Clear any prior flash flags */
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);

    uint32_t page_index = (addr - STM32U3_FLASH_BASE) / STM32U3_PAGE_SIZE;

    FLASH_EraseInitTypeDef erase_init;
    memset(&erase_init, 0, sizeof(erase_init));
    erase_init.TypeErase = FLASH_TYPEERASE_PAGES;
    erase_init.Banks     = FLASH_BANK_1;
    erase_init.Page      = page_index;
    erase_init.NbPages   = 1U;

    uint32_t page_error = 0U;
    HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&erase_init, &page_error);

    HAL_FLASH_Lock();

    return (status == HAL_OK) ? SYN_OK : SYN_ERROR;
}

/* ── Doubleword (64-bit) Write with ECC ─────────────────────────────────── */

SYN_Status syn_port_flash_write(uint32_t addr, const void *buf, size_t len)
{
    if (buf == NULL) return SYN_INVALID_PARAM;
    if (len == 0U)   return SYN_OK;

    HAL_FLASH_Unlock();

    /* Clear any prior flash flags */
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);

    const uint8_t *data = (const uint8_t *)buf;
    size_t i = 0U;

    /* Write 64-bit doublewords */
    while (i + 8U <= len) {
        uint64_t dword_val;
        memcpy(&dword_val, &data[i], 8U);

        /* Pass RAM address (uint32_t)&dword_val for STM32U3 HAL */
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr + i, (uint32_t)&dword_val) != HAL_OK) {
            HAL_FLASH_Lock();
            return SYN_ERROR;
        }
        i += 8U;
    }

    /* Write trailing bytes padded with 0xFF */
    if (i < len) {
        uint64_t dword_val = 0xFFFFFFFFFFFFFFFFULL;
        memcpy(&dword_val, &data[i], len - i);

        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr + i, (uint32_t)&dword_val) != HAL_OK) {
            HAL_FLASH_Lock();
            return SYN_ERROR;
        }
    }

    HAL_FLASH_Lock();
    return SYN_OK;
}

/* ── Flash Read ─────────────────────────────────────────────────────────── */

SYN_Status syn_port_flash_read(uint32_t addr, void *buf, size_t len)
{
    if (buf == NULL) return SYN_INVALID_PARAM;
    memcpy(buf, (const void *)(uintptr_t)addr, len);
    return SYN_OK;
}




/////// FUNCTIONS FOR SEARCHING START AND END ADDRESSES OF MEMORY ///////
uint32_t _flash_sector_start_addr(uint32_t sector_num)
{
    // sector_info must be defined in FlashSectors.h
    if (sizeof(sector_info) > 0 && sector_num < sizeof(sector_info)/sizeof(FlashSectorInfo))
    {
        return sector_info[sector_num].start_addr;
    }
    return 0;
}

uint32_t _flash_sector_end_addr(uint32_t sector_num)
{
    if (sizeof(sector_info) > 0 && sector_num < sizeof(sector_info)/sizeof(FlashSectorInfo))
    {
        return sector_info[sector_num].end_addr;
    }
    return 0;
}

uint32_t _calc_CRC(uint32_t res_addr, uint32_t data_size_byte)
{
	uint32_t result_crc = 0;

	uint32_t start_data_adr = res_addr - data_size_byte - _DATAWIDTH; // moving to the start of the latest data

	for(uint16_t i = 0; i < data_size_byte/_DATAWIDTH; i++)
	{
		result_crc += *(uint32_t*)start_data_adr; // we read
		start_data_adr = start_data_adr + _DATAWIDTH;
	}
	result_crc = (result_crc - 1) & 0xFFFFFFFE; // The last bit should always be 0, for correctly finding the end of the data cell
	return result_crc;
}


//////////////////////// MEMORY CLEANING /////////////////////////////
void _erase_flash(uint32_t START_SECTOR, uint32_t SECTORS_AMOUNT)
{
	static FLASH_EraseInitTypeDef EraseInitStruct;     // structure for cleaning flash

	EraseInitStruct.TypeErase = FLASH_TYPEERASE_PAGES; // page-by-page erase, FLASH_TYPEERASE_MASSERASE - erase the entire flash
	EraseInitStruct.Banks     = FLASH_BANK_1; // FLASH_BANK_2 - bank #2, FLASH_BANK_BOTH - both banks
	EraseInitStruct.Page      = START_SECTOR;
	EraseInitStruct.NbPages   = SECTORS_AMOUNT;
	uint32_t page_error = 0; // the variable that will store the page address if the erase fails

	HAL_FLASH_Unlock(); // unlock the flash drive

	HAL_FLASHEx_Erase(&EraseInitStruct, &page_error);

	HAL_FLASH_Lock();
}

//////////////////////// INITIALIZING SECTOR ADDRESSES /////////////////////////////
/*
 *  h - a pointer to a structure of type FLASH_EEPROM_h, stores virtual EEPROM settings
 *  start_flash_sector - The microcontroller Flash memory sector where the virtual EEPROM writing will start. The definition is taken from the file stm32f4xx_hal_flash_ex.h
 *  sectors_amount - the number of Flash memory sectors of the microcontroller, including start_flash_sector, that will be occupied by the virtual EEPROM
 *  flash_data - a pointer to an array of type uint32_t, is a representation of virtual EEPROM registers
 *  data_size_byte - size of the flash_data array (in bytes)
 *  CRC_control - CRC check flag. Possible values: CRC_CONTROL_ACTIVE; CRC_CONTROL_DEACTIVE
 *
 * Return values:
 * 0 - Data successfully read
 * 1 - Data is corrupted. Older data has been read. (only when checksum calculation is enabled)
 * 2 - Error. Data not found. (only when checksum calculation is enabled)
 *
 */
void FlashEEPROM_init(FLASH_EEPROM_h* h,uint32_t start_flash_sector ,uint32_t sectors_amount ,uint32_t *flash_data ,uint32_t data_size_byte, uint32_t CRC_control)
{
	h->START_SECTOR = start_flash_sector;
	h->SECTORS_AMOUNT = sectors_amount;
	h->data = flash_data;
	h->data_regs_size = data_size_byte;
	h->CRC_control_flag = CRC_control;
	// We determine the start and end addresses of the memory area allocated for EEPROM
	h->_start_addr = _flash_sector_start_addr(h->START_SECTOR);
	h->_end_addr = _flash_sector_end_addr(h->START_SECTOR + h->SECTORS_AMOUNT - 1);

	h->_res_addr = 0;

	// in case more than 1 sector is allocated, we set the start address of the 2nd sector (for organizing 'safe' data storage)
	if (h->SECTORS_AMOUNT > 1)
		{
		h->_start_addr_2nd_page = _flash_sector_start_addr(h->START_SECTOR+1);
		}
	else
		{
		h->_start_addr_2nd_page = 0;
		}
}

//////////////////////// SEARCH FREE CELLS/////////////////////////////
uint32_t _flash_search_adress(FLASH_EEPROM_h* h)
{
	uint32_t current_address = h->_end_addr-3;
	while(0xFFFFFFFF == *(uint32_t*)current_address)
	{
		current_address -= 4;
		if (current_address < h->_start_addr)
			{
			return h->_start_addr ;
			}
	}

	return current_address  + _DATAWIDTH ;
}

//////////////////////// WRITING DATA /////////////////////////////
void write_to_FlashEEPROM(FLASH_EEPROM_h* h)
{

	// looking for the address of the latest data (if it's the first time calling the function and the address hasn't been searched yet)
	if (!h->_res_addr)
		{
		h->_res_addr = _flash_search_adress(h); // looking for free slots starting from the last known address
		}


	uint32_t *first_page_0data_addr = (uint32_t *)(h->_start_addr + h->data_regs_size); // looking for the address of the terminating word of the first data record on the first page
	uint32_t first_page_0data = *first_page_0data_addr;

	uint8_t errase_2nd_page_flag = 0;// flag for the need to erase the 2nd and subsequent data cells
	if(h->_start_addr_2nd_page)// if more than one Flash sector is allocated for the EEPROM
	{
		// if the data is being confidently written to the 2nd page and there is data on the 1st page
		if(h->_res_addr > h->_start_addr_2nd_page + (h->data_regs_size + _DATAWIDTH) * 2 && first_page_0data != 0xFFFFFFFF)
		{// erasing the first page
			_erase_flash(h->START_SECTOR, 1);
		}
		// If the address for writing new data goes beyond the allocated memory, we erase the memory and reset the pointer to its start.
		if (h->_res_addr + (uint32_t)((h->data_regs_size + _DATAWIDTH ) * 2) >= h->_end_addr)
		{
			errase_2nd_page_flag = 1;
			h->_res_addr = h->_start_addr;
		}
	}
	else// if 1 Flash sector is allocated for EEPROM
	{
		// If the address for writing new data goes beyond the allocated memory, we erase the memory and reset the pointer to its start.
		if (h->_res_addr + (uint32_t)(h->data_regs_size + _DATAWIDTH ) >= h->_end_addr)
		{
			_erase_flash(h->START_SECTOR, h->SECTORS_AMOUNT);
			h->_res_addr = h->_start_addr;
		}

	}

	// starting the recording
		HAL_FLASH_Unlock(); // unlock the flash drive

		for(uint16_t i = 0; i < h->data_regs_size/_DATAWIDTH; i++)
		{
			FLASH_WaitForLastOperation(10);
		
			HAL_FLASH_Program(_WIDTHWRITE, (uint32_t)h->_res_addr, (uint64_t)h->data[i]);
			h->_res_addr += _DATAWIDTH;
		}

		FLASH_WaitForLastOperation(10);

		//We determine the terminating word so that the _flash_search_address function works correctly
		uint32_t termination_word = 0;
		// if a CRC calculation is needed
		if(h->CRC_control_flag)
		{
			termination_word = _calc_CRC(h->_res_addr+ _DATAWIDTH, h->data_regs_size);
		}

		// we add a terminating word at the end
		HAL_FLASH_Program(_WIDTHWRITE, (uint32_t)h->_res_addr, termination_word);
		FLASH_WaitForLastOperation(10);

		h->_res_addr += _DATAWIDTH;

		HAL_FLASH_Lock(); // block Flash

		// checking if we need to clear the last pages after recording
		if (errase_2nd_page_flag)
		{	// clearing all pages starting from the 2nd one and onward
			_erase_flash(h->START_SECTOR+1, h->SECTORS_AMOUNT-1);
		}

}

//////////////////////// READING DATA /////////////////////////////
uint32_t read_data_from_FlashEEPROM(FLASH_EEPROM_h* h)
{
	// looking for the address of the latest data (if it's the first time calling the function and the address hasn't been searched yet)
	if (!h->_res_addr)
		{
		h->_res_addr = _flash_search_adress(h); // looking for free slots starting from the last known address
		}
	uint32_t temp_res_addr = h->_res_addr;


	// if a CRC calculation is needed
	if(h->CRC_control_flag)
	{
		uint32_t termination_word = 0;//Determining the terminating word

		termination_word = _calc_CRC(h->_res_addr, h->data_regs_size);

		// checking if the calculated CRC matches the data stored in memory.
		while (termination_word != *(uint32_t*)(h->_res_addr - _DATAWIDTH) )
		{
			// so far the terminating word doesn't match the calculated CRC
			// We're trying to recover the data, searching for valid data.
			h->_res_addr-=4;
			termination_word = _calc_CRC(h->_res_addr, h->data_regs_size);

			// if the pointer has reached the end of the possible memory area and didn’t find the data
			if(h->_res_addr < h->_start_addr + h->data_regs_size + _DATAWIDTH)
			{
				for(uint16_t i = 0; i < h->data_regs_size/_DATAWIDTH; i++)
				{
					h->data[i] = 0xFFFFFFFF; // we're emulating empty Flash memory in the output array
				}
				h->_res_addr = temp_res_addr; // return the originally found address.
				return 2; // Error! Data not found.
			}
		}

	}

	uint32_t start_data_adr = h->_res_addr - h->data_regs_size - _DATAWIDTH; // let's move to the beginning of the latest data

	// reading data from flash into a register array
	for(uint16_t i = 0; i < h->data_regs_size/_DATAWIDTH; i++)
	{
		h->data[i] = *(uint32_t*)start_data_adr; // we read
		start_data_adr = start_data_adr + _DATAWIDTH;
	}

	if(h->CRC_control_flag && h->_res_addr != temp_res_addr)
	{
		h->_res_addr = temp_res_addr; // For cases when the final address might have changed, we return the originally found address.
		return 1; // Data is corrupted! found Older data.
	}

	return 0; // everything ok!
}

void write_to_FlashEEPROM_if_new_data(FLASH_EEPROM_h* h)
{
	// comparing the data array and the data in flash
	if(memcmp(h->data, (uint32_t*)(h->_res_addr - h->data_regs_size - _DATAWIDTH), h->data_regs_size))
	{
		// The data is different! Writing new data to the flash!
		 write_to_FlashEEPROM(h);
	}
}


