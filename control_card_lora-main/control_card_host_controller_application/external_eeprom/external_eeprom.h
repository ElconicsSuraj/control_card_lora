/*
 * external_eeprom.h
 *
 *  Created on: June 16, 2025
 *      Author: Amogh MP
 */

#ifndef SRC_EXTERNAL_EEPROM_H_
#define SRC_EXTERNAL_EEPROM_H_


#include "main.h"
#include "i2c.h"
#include "includes.h"



#define	FOUR_MILLION										4194304

#define EEPROM_DEVICE_ADDRESS								0xAC
#define EEPROM_MEMORY_SIZE 									(128 * 1024)
#define EEPROM_PAGE_SIZE									256
#define TOTAL_NUMBER_OF_PAGES								512




#define	NEW_EEPROM_CHECK_BYTE								0xA0
#define START_ADDRESS_OF_NEW_EEPROM							((TOTAL_NUMBER_OF_PAGES - 1) * 64)




#define START_ADDRESS_OF_LORAWAN_CREDENTIALS					0
#define SIZE_OF_LORAWAN_CREDENTIALS								4096
#define EDN_ADDRESS_OF_LORAWAN_CREDENTIALS						4096



class external_eeprom : public i2c
{
	public:
		uint16_t device_address;

		external_eeprom(I2C_HandleTypeDef * i2c_handler, uint16_t device_address);
		virtual ~external_eeprom();

		void erase_eeprom(void);

		void write_byte(uint8_t value, uint16_t address);
		uint8_t read_byte(uint16_t address);

		void write_int(int value, uint16_t address);
		uint32_t read_int(uint16_t address);

		uint8_t write_structure( uint8_t * write_data, uint16_t address, uint16_t length);
		uint8_t read_structure(uint8_t * read_values, uint16_t address, uint16_t length);

		uint8_t store_lorawan_credentials_info(uint8_t* write_data, uint16_t length);
		uint8_t get_lorawan_credentials_info(uint8_t* read_data, uint16_t length);
};

extern external_eeprom eeprom;

#endif /* SRC_EXTERNAL_EEPROM_H_ */

