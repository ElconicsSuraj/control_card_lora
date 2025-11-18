#define ACTIVATION_MODE     		ABP
#define CLASS						CLASS_A
#define SPREADING_FACTOR    		12
#define ADAPTIVE_DR         		false
#define CONFIRMED           		false
#define APP_PORT                	2

#define SEND_BY_PUSH_BUTTON 		false
#define FRAME_DELAY         		15000
#define PAYLOAD_1234				true
#define PAYLOAD_TEMPERATURE    		false
#define PAYLOAD_HUMIDITY   			false
#define CAYENNE_LPP_         		false
#define LOW_POWER           		false


#define devEUI_						{0x14, 0x08, 0x20, 0x25, 0x00, 0x00, 0x00, 0x01}

// Configuration for ABP Activation Mode
#define devAddr_ 					( uint32_t )0x00000000
//#define nwkSKey_ 					00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00
//#define appSKey_ 					00,00,00,00,00,00,00,00,00,00,00,00,00,00,00,00

#define nwkSKey_       01,23,45,67,89,AB,CD,EF,10,32,54,76,98,BA,DC,FE
#define appSKey_       10,32,54,76,98,BA,DC,FE,01,23,45,67,89,AB,CD,EF


// Configuration for OTAA Activation Mode
#define appKey_						4A,0D,99,A9,FB,81,21,ED,CC,E2,A9,7B,5C,CB,63,01
#define appEUI_				    	{0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01}
