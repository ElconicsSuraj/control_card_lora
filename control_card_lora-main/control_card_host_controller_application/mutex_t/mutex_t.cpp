/*
 * ws2812.h
 *
 *  Created on: June 16, 2025
 *      Author: Amogh MP
 */

#include "mutex_t.h"
#include "includes.h"



mutex_t debug_uart_mutex ((char *)"debug_uart_mutex");
mutex_t radar_sensor_mutex((char *)"radar_sensor_mutex");
mutex_t lorawan_uart_mutex((char *)"lorawan_uart_mutex");
mutex_t eeprom_mutex((char *)"eeprom_mutex");



mutex_t::mutex_t(char * mutex_name)
{
	osMutexDef(myMutexID);
	myMutexID = osMutexCreate(osMutex(myMutexID));
}

mutex_t::~mutex_t()
{

}


uint8_t mutex_t::lock(uint32_t timeout)
{
	if(osMutexWait(myMutexID, timeout) == osOK)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}


void mutex_t::unlock(void)
{
	osMutexRelease(myMutexID);
}

