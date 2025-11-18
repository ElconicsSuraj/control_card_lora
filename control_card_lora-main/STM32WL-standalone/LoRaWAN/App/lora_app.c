
#include "platform.h"
#include "Region.h" /* Needed for LORAWAN_DEFAULT_DATA_RATE */
#include "sys_app.h"
#include "lora_app.h"
#include "stm32_seq.h"
#include "stm32_timer.h"
#include "utilities_def.h"
#include "lora_app_version.h"
#include "lorawan_version.h"
#include "subghz_phy_version.h"
#include "lora_info.h"
#include "LmHandler.h"
#include "stm32_lpm.h"
#include "adc_if.h"
#include "sys_conf.h"
#include "radio.h"
#include "send_raw_lora.h"
#include "stdlib.h"

#define LINE_SIZE 34
#include  "General_Setup.h"

#include "gpio.h"




#define RX_BUFF_SIZE 250

#define LORAWAN_MAX_RETRY_JOIN_ATTEMPTS   				14



static void byteReception(uint8_t *PData, uint16_t Size, uint8_t Error);



static uint8_t rxBuff[RX_BUFF_SIZE];
uint8_t isRxConfirmed;
uint32_t LoRaMode = 0;
uint8_t size_txBUFFER = 0;
uint8_t txBUFFER[100];
uint8_t isTriggered = 0;



static uint8_t rx_byte;
static uint32_t rx_counter = 0;
static uint8_t downlink_data_buffer[RX_BUFF_SIZE];
static uint8_t downlink_processing_buffer[RX_BUFF_SIZE];
uint8_t downlink_data_length = 0;

typedef enum TxEventType_e
{
	TX_ON_TIMER,
	TX_ON_EVENT
} TxEventType_t;

static void SendTxData(void);
static void OnTxTimerEvent(void *context);
static void OnJoinRequest(LmHandlerJoinParams_t *joinParams);
static void OnTxData(LmHandlerTxParams_t *params);
static void OnRxData(LmHandlerAppData_t *appData, LmHandlerRxParams_t *params);
static void OnMacProcessNotify(void);

static void OnTxTimerLedEvent(void *context);
static void OnRxTimerLedEvent(void *context);
static void OnJoinTimerLedEvent(void *context);

static void OnJoinBackoffTimerEvent(void *context);
static void OnWatchdogRefreshTimerEvent(void *context);


static void MX_BP_IT_Init(void);

static void while_loop(void);

static ActivationType_t ActivationType = LORAWAN_DEFAULT_ACTIVATION_TYPE;

static LmHandlerCallbacks_t LmHandlerCallbacks =
{
		.GetBatteryLevel =           GetBatteryLevel,
		.GetTemperature =            GetTemperatureLevel,
		.GetUniqueId =               GetUniqueId,
		.GetDevAddr =                GetDevAddr,
		.OnMacProcess =              OnMacProcessNotify,
		.OnJoinRequest =             OnJoinRequest,
		.OnTxData =                  OnTxData,
		.OnRxData =                  OnRxData
};

static LmHandlerParams_t LmHandlerParams =
{
		.ActiveRegion =             ACTIVE_REGION,
		.DefaultClass =             LORAWAN_DEFAULT_CLASS,
		.AdrEnable =                LORAWAN_ADR_STATE,
		.TxDatarate =               LORAWAN_DEFAULT_DATA_RATE,
		.PingPeriodicity =          LORAWAN_DEFAULT_PING_SLOT_PERIODICITY
};

//static TxEventType_t EventType = ADMIN_TX_TYPE;
static UTIL_TIMER_Object_t TxTimer;
static uint8_t AppDataBuffer[LORAWAN_APP_DATA_BUFFER_MAX_SIZE];
static LmHandlerAppData_t AppData = { 0, 0, AppDataBuffer };
static uint8_t AppLedStateOn = RESET;
static UTIL_TIMER_Object_t TxLedTimer;
static UTIL_TIMER_Object_t RxLedTimer;
static UTIL_TIMER_Object_t JoinLedTimer;


static UTIL_TIMER_Object_t DataSendTimer;

static UTIL_TIMER_Object_t JoinBackoffTimer;
static UTIL_TIMER_Object_t WatchdogRefreshTimer;



uint32_t device_connection_retry_counter = 0;

static uint32_t max_backoff_ms = 3600000; /* Max backoff: 1 hour */
uint32_t current_backoff_ms = 2000;



void LoRaWAN_Init(void)
{
	APP_LOG(0, 1, "> Spreading Factor        %d \r\n", SPREADING_FACTOR);
	APP_LOG(0, 1, "> Adaptive Data Rate      %s", (ADAPTIVE_DR == true) ? "ON \r\n" : "OFF \r\n");
	APP_LOG(0, 1, "> Uplink Frame            %s",(CONFIRMED == true) ? "Confirmed\r\n" : "Unconfirmed\r\n");
	APP_LOG(0, 1, "> App Port number         %d \r\n", (!WATTECO_TEMPO)? APP_PORT: WATTECO_TEMPO_PORT);


	UTIL_TIMER_Create(&TxLedTimer, 500, UTIL_TIMER_ONESHOT, OnTxTimerLedEvent, NULL);
	UTIL_TIMER_Create(&RxLedTimer, 500, UTIL_TIMER_ONESHOT, OnRxTimerLedEvent, NULL);
	UTIL_TIMER_Create(&JoinLedTimer, 1000, UTIL_TIMER_PERIODIC, OnJoinTimerLedEvent, NULL);



	UTIL_TIMER_Create(&JoinBackoffTimer, current_backoff_ms, UTIL_TIMER_ONESHOT, OnJoinBackoffTimerEvent, NULL);
	UTIL_TIMER_Create(&WatchdogRefreshTimer, 25000, UTIL_TIMER_PERIODIC, OnWatchdogRefreshTimerEvent, NULL);


	UTIL_SEQ_RegTask((1 << CFG_SEQ_Task_LmHandlerProcess), UTIL_SEQ_RFU, LmHandlerProcess);
	UTIL_SEQ_RegTask((1 << CFG_SEQ_Task_LoRaSendOnTxTimerOrButtonEvent), UTIL_SEQ_RFU, SendTxData);

	LoraInfo_Init();

	/* Initialize all callbacks */
	LmHandlerInit(&LmHandlerCallbacks);

	/* Print LoRaWAN information : DevEUI & Devaddr when ABP - DevEUI & AppEUI-JoinEUI for OTAA */
	/* Print Session Keys for ABP - Print Root Key for OTAA :LmHandlerConfigure() > LoRaMacInitialization() > SecureElementInit() > PrintKey() */
	LmHandlerConfigure(&LmHandlerParams);

	/* Let all print out terminated. Otherwise logs are affected.*/
	HAL_Delay(500);

	/* Join Red LED starts blinking */
	UTIL_TIMER_Start(&JoinLedTimer);

	UTIL_TIMER_Start(&WatchdogRefreshTimer);

	/* Join procedure for OTAA */
	/* First try to Join Network. Next time the Device tries to send data (LmHandlerSend), it will check the Join.
	 * If the first Join was NOT successful, it sends another Join.
	 */
	LmHandlerJoin(ActivationType);
}




static void byteReception(uint8_t *PData, uint16_t Size, uint8_t Error)
{
	rx_byte = *PData;

	if (rx_counter >= (RX_BUFF_SIZE - 4))
	{
		rx_counter = 0;
	}
	else if (rx_byte == '\n')
	{
		downlink_data_buffer[rx_counter++] = '\n';

		if (rx_counter >= 12)
		{
			memset(downlink_processing_buffer, 0, sizeof(downlink_processing_buffer));
			memcpy(downlink_processing_buffer, downlink_data_buffer, rx_counter);


			rx_counter = 0;

			UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_LoRaSendOnTxTimerOrButtonEvent), CFG_SEQ_Prio_0);

		//	APP_LOG("%s", 1, "\r\n",downlink_processing_buffer);

		}
		else
		{
			rx_counter = 0;
		}
	}
	else
	{
		downlink_data_buffer[rx_counter++] = rx_byte;
	//	APP_LOG(0, 1, "%02X", rx_byte);
	}
}


static void SendTxData(void)
{
	UTIL_TIMER_Time_t nextTxIn = 0;
	uint32_t i = 0;
	uint8_t channel = 0;


	memset(AppData.Buffer, 0, sizeof(AppData.Buffer));

	AppData.Buffer[0] = downlink_processing_buffer[0];
	AppData.Buffer[1] = downlink_processing_buffer[1];
	AppData.Buffer[2] = downlink_processing_buffer[2];
	AppData.Buffer[3] = downlink_processing_buffer[3];
	AppData.Buffer[4] = downlink_processing_buffer[4];
	AppData.Buffer[5] = downlink_processing_buffer[5];
	AppData.Buffer[6] = downlink_processing_buffer[6];
	AppData.Buffer[7] = downlink_processing_buffer[7];
	AppData.Buffer[8] = downlink_processing_buffer[8];
	AppData.Buffer[9] = downlink_processing_buffer[9];
	AppData.Buffer[10] = downlink_processing_buffer[10];
	AppData.Buffer[11] = downlink_processing_buffer[11];


	APP_LOG(0, 1, "TX Now: ");
	for (uint8_t i = 0 ; i < 12 ; i++)
	{
		APP_LOG(0, 1, "%02X", AppData.Buffer[i]);
	}
	APP_LOG(0, 1, "\r\n");

	AppData.BufferSize = 12;
	AppData.Port = APP_PORT;


	LoRaMacTxInfo_t txInfo;

//	turn_radio_switch(RF_SWITCH_ON);

	if (LORAMAC_HANDLER_SUCCESS == LmHandlerSend(&AppData, LORAWAN_DEFAULT_CONFIRMED_MSG_STATE, &nextTxIn, false))
	{

	}
	else if (nextTxIn > 0)
	{
		APP_LOG(TS_ON, VLEVEL_L, "Next Tx in  : ~%d second(s)\r\n", (nextTxIn / 1000));
	}

//	turn_radio_switch(RF_SWITCH_OFF);
}





static void OnTxData(LmHandlerTxParams_t *params)
{
	//HAL_IWDG_Refresh(&hiwdg); // TODO: AMP 08/09/2025

	if ((params != NULL))
	{
		/* Process Tx event only if it is a mcps response to prevent some internal events (mlme) */
		if (params->IsMcpsConfirm != 0)
		{
			if(params->AppData.Port != 0)
			{
				APP_LOG(TS_OFF, VLEVEL_L, "- Port        %d \r\n",params->AppData.Port);
				APP_LOG(TS_OFF, VLEVEL_L, "- Fcnt        %d \r\n",params->UplinkCounter);
				APP_LOG(TS_OFF, VLEVEL_L, "- Data Rate   %d",params->Datarate);

				switch(params->Datarate)
				{
					case 5 : APP_LOG(TS_OFF, VLEVEL_L, " (SF7)\r\n");break;
					case 4 : APP_LOG(TS_OFF, VLEVEL_L, " (SF8)\r\n");break;
					case 3 : APP_LOG(TS_OFF, VLEVEL_L, " (SF9)\r\n");break;
					case 2 : APP_LOG(TS_OFF, VLEVEL_L, " (SF10)\r\n");break;
					case 1 : APP_LOG(TS_OFF, VLEVEL_L, " (SF11)\r\n");break;
					case 0 : APP_LOG(TS_OFF, VLEVEL_L, " (SF12)\r\n");break;
				}
			}
			else
			{
				APP_LOG(TS_OFF, VLEVEL_L, "- Fcnt        %d \r\n",params->UplinkCounter);
			}
		}
	}
}


static void OnRxData(LmHandlerAppData_t *appData, LmHandlerRxParams_t *params)
{
	//HAL_IWDG_Refresh(&hiwdg); // TODO: AMP 08/09/2025

	static const char *slotStrings[] = { "1", "2", "C", "C Multicast", "B Ping-Slot", "B Multicast Ping-Slot" };
	char is_join = 1;

	if ((appData != NULL) || (params != NULL))
	{
		if( appData->Port == 0)
		{
			is_join = 0;
		}
		else
		{
			APP_LOG(TS_OFF, VLEVEL_L, "\r\n");
			APP_LOG(TS_OFF, VLEVEL_L, "- Port        %d \r\n",appData->Port);
			APP_LOG(TS_OFF, VLEVEL_L, "- Slot        RX%s \r\n",slotStrings[params->RxSlot]);
			APP_LOG(TS_OFF, VLEVEL_L, "- Data Rate   %d \r\n",params->Datarate);
			APP_LOG(TS_OFF, VLEVEL_L, "- RSSI        %d dBm\r\n",params->Rssi);
			APP_LOG(TS_OFF, VLEVEL_L, "- SNR         %d dB\r\n",params->Snr);
		}

		switch (appData->Port)
		{
			case LORAWAN_SWITCH_CLASS_PORT:
				if (appData->BufferSize == 1)
				{
					APP_LOG_COLOR(GREEN);
					switch (appData->Buffer[0])
					{
						case 0: LmHandlerRequestClass(CLASS_A); APP_LOG(TS_OFF, VLEVEL_L, "Switch to class A\r\n");
						break;
						case 1: LmHandlerRequestClass(CLASS_B); APP_LOG(TS_OFF, VLEVEL_L, "Switch to class B\r\n");
						break;
						case 2: LmHandlerRequestClass(CLASS_C); APP_LOG(TS_OFF, VLEVEL_L, "Switch to class C\r\n");
						break;
						default:
						break;
					}
					APP_LOG_COLOR(RESET_COLOR);
				}
				break;


			default:  break;
		}

		if (is_join != 0)
		{

		}
	}
}
static void OnJoinRequest(LmHandlerJoinParams_t *joinParams)
{
	//HAL_IWDG_Refresh(&hiwdg); // TODO: AMP 08/09/2025

	if (joinParams != NULL)
	{
		if (joinParams->Status == LORAMAC_HANDLER_SUCCESS)
		{
			UTIL_TIMER_Stop(&JoinLedTimer);
			UTIL_TIMER_Stop(&JoinBackoffTimer);

			device_connection_retry_counter = 0;
			current_backoff_ms = 2000;

			if (joinParams->Mode == ACTIVATION_TYPE_ABP)
			{
				APP_LOG(TS_OFF, VLEVEL_L, "\r\n> ABP Activation mode\r\n");

			}
			else
			{
				APP_LOG(TS_OFF, VLEVEL_L, "\r\n> JOINED = OTAA!\r\n");
			}

			// Starts the RX USART2 process by interrupt
			UTIL_ADV_TRACE_StartRxProcess(byteReception);
		}
		else
		{
			APP_LOG_COLOR(RED);
			APP_LOG(TS_OFF, VLEVEL_L, "\r\n> JOIN FAILED...\r\n");

			device_connection_retry_counter++;

			if (device_connection_retry_counter >= LORAWAN_MAX_RETRY_JOIN_ATTEMPTS)
			{
				device_connection_retry_counter = 0;
				current_backoff_ms = 2000; /* Reset backoff to initial value */

				APP_LOG(TS_OFF, VLEVEL_L, "Maximum join attempts reached (%d). Reset Now\r\n", LORAWAN_MAX_RETRY_JOIN_ATTEMPTS);

				HAL_Delay(100);  /* Allow time for message transmission */

				UTIL_SEQ_PauseTask((1 << CFG_SEQ_Task_LmHandlerProcess));
				UTIL_SEQ_PauseTask((1 << CFG_SEQ_Task_LoRaSendOnTxTimerOrButtonEvent));


				NVIC_SystemReset();
			}


			APP_LOG(TS_OFF, VLEVEL_L, "Next join attempt in %lu ms\r\n", current_backoff_ms);


			UTIL_TIMER_SetPeriod(&JoinBackoffTimer, current_backoff_ms);
			UTIL_TIMER_Start(&JoinBackoffTimer);

			/* Double the backoff time for next attempt, but don't exceed maximum */
			current_backoff_ms = (current_backoff_ms * 2 <= max_backoff_ms) ?
					current_backoff_ms * 2 : max_backoff_ms;
		}
	}
}


static void OnJoinBackoffTimerEvent(void *context)
{
	//HAL_IWDG_Refresh(&hiwdg);

	/* Backoff period is over, try joining again */
	APP_LOG(TS_OFF, VLEVEL_L, "Backoff period ended, attempting to join\r\n");

	/* Trigger a new join attempt */
	LmHandlerJoin(ActivationType);
}


static void OnMacProcessNotify(void)
{
	//HAL_IWDG_Refresh(&hiwdg); // TODO: AMP 08/09/2025

	UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_LmHandlerProcess), CFG_SEQ_Prio_0);
}


static void OnTxTimerEvent(void *context)
{
	//HAL_IWDG_Refresh(&hiwdg); // TODO: AMP 08/09/2025

	/*Wait for next tx slot*/
	UTIL_TIMER_Start(&TxTimer);
}

static void OnTxTimerLedEvent(void *context)
{
	BSP_LED_Off(LED_GREEN) ;
}

static void OnRxTimerLedEvent(void *context)
{
	BSP_LED_Off(LED_BLUE) ;
}

static void OnJoinTimerLedEvent(void *context)
{
	BSP_LED_Toggle(LED_RED) ;
}


static void OnWatchdogRefreshTimerEvent(void *context)
{
	//HAL_IWDG_Refresh(&hiwdg); // TODO: AMP 08/09/2025
}


/**
  * @brief Interruption button Initialization Function
  * @param None
  * @retval None
  */
static void MX_BP_IT_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();

	 /*Configure GPIO pin: PA9, Center button */
	 GPIO_InitStruct.Pin = GPIO_PIN_9;
	 GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
	 GPIO_InitStruct.Pull = GPIO_NOPULL;
	 HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	 /*Configure GPIO pin: PA4, Left button */
	 GPIO_InitStruct.Pin = GPIO_PIN_4;
	 GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
	 GPIO_InitStruct.Pull = GPIO_NOPULL;
	 HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	 /*Configure GPIO pin: PA8, Down button */
	 GPIO_InitStruct.Pin = GPIO_PIN_8;
	 GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
	 GPIO_InitStruct.Pull = GPIO_NOPULL;
	 HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	 /* EXTI interrupt init*/
	 HAL_NVIC_SetPriority(EXTI9_5_IRQn, 1, 1);
	 HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

	 HAL_NVIC_SetPriority(EXTI4_IRQn, 0, 0);
	 HAL_NVIC_EnableIRQ(EXTI4_IRQn);
}
