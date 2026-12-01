/*********************************************************************
*
*
*
*
*
*
*
*
*
 ********************************************************************/
#ifndef HARDWARE_PROFILE_H
#define HARDWARE_PROFILE_H

//#define	CARTE_10EDS3C
#define	CARTE_10EDS3D


#include "GenericTypeDefs.h"
#include "Compiler.h"

/********************************************************************
*
********************************************************************/
// Clock frequency value.
// PIC24EP processor
#define 	GetSystemClock()			(128000000ul)	      // Hz
#define 	GetInstructionClock()		(GetSystemClock()/2)
#define 	GetPeripheralClock()		GetInstructionClock()

/********************************************************************
* 								PIN RESET 
********************************************************************/
#define		RESET_IO_TRIS				TRISEbits.TRISE14
#define		RESET_IO					PORTEbits.RE14

/********************************************************************
* 								UART
********************************************************************/
#define		UART_TX_TRIS				TRISCbits.TRISC7
#define		UART_TX						PORTCbits.RC7

#define		UART_RX_TRIS				TRISCbits.TRISC8
#define		UART_RX						PORTCbits.RC8

#define		UART_CTS					PORTFbits.RF1
#define		UART_TRIS_CTS				TRISFbits.TRISF1
#define		UART_ODC_CTS				ODCFbits.ODF1

#define		UART_RTS					PORTDbits.RD6
#define		UART_TRIS_RTS				TRISDbits.TRISD6

#define		TRIS_UART_DTR				TRISBbits.TRISB12
//#define		UART_DTR					PORTBbits.RB12
#define		UART_DTR					LATBbits.LATB12

#define		TRIS_UART_DCD				TRISBbits.TRISB10
#define		UART_DCD					PORTBbits.RB10

/********************************************************************
* 								GSM
********************************************************************/
#define		TRIS_GSM_POK_IN				TRISBbits.TRISB13

//#define		GSM_POK_IN					PORTBbits.RB13
/* 25/11/2026 - Commande P/R par registre de sortie PIC24 */
#define 	GSM_POK_IN 					LATBbits.LATB13

#define		ODC_GSM_POK_IN				ODCBbits.ODCB13

#define		TRIS_GSM_RI					TRISBbits.TRISB11
#define		GSM_RI						PORTBbits.RB11

#define		TRIS_GSM_SIM_DETECT			TRISBbits.TRISB9
#define		GSM_SIM_DETECT				PORTBbits.RB9	

#define		TRIS_GSM_CTS				TRISFbits.TRISF1
#define		GSM_CTS						PORTFbits.RF1

#define		TRIS_GSM_STATUS				TRISAbits.TRISA10
#define		ODC_GSM_STATUS				ODCAbits.ODA10
#define		GSM_STATUS					PORTAbits.RA10

#define		TRIS_GSM_DCD				TRISBbits.TRISB10
#define		GSM_DCD						PORTBbits.RB10
	
#define		TRIS_GSM_RESET				TRISFbits.TRISF0
#define		ODC_GSM_RESET				ODCFbits.ODCF0
#define		GSM_RESET					PORTFbits.RF0
	        

#define		TRIS_GSM_PWM				TRISCbits.TRISC6
#define		GSM_PWM						PORTCbits.RC6

/********************************************************************
*		LED
********************************************************************/

#define		LED_GSM_SIGNAL_SERV_TRIS	(TRISBbits.TRISB15)
//#define		LED_GSM_SIGNAL_SERV			(PORTBbits.RB15)
#define		LED_GSM_SIGNAL_SERV			(LATBbits.LATB15)

#define		LED_GSM_RES1_TRIS			(TRISGbits.TRISG6)
#define		LED_GSM_RES1				(PORTGbits.RG6)
#define		LED_GSM_RES2_TRIS			(TRISGbits.TRISG7)
#define		LED_GSM_RES2				(PORTGbits.RG7)
#define		LED_GSM_RES3_TRIS			(TRISGbits.TRISG8)
#define		LED_GSM_RES3				(PORTGbits.RG8)
#define		LED_GSM_RES4_TRIS			(TRISAbits.TRISA11)
#define		LED_GSM_RES4				(PORTAbits.RA11)

#define		LED_TCPIP_TRIS				(TRISAbits.TRISA7)
#define		LED_TCPIP					(PORTAbits.RA7)

#define		LED_I2C_TRIS				(TRISBbits.TRISB14)
//#define		LED_I2C						(PORTBbits.RB14)
#define		LED_I2C						(LATBbits.LATB14)

/********************************************************************
*	 	Alimentation
********************************************************************/

#define		TRIS_ALIM_GEN_PROBE			TRISAbits.TRISA1
#define		ALIM_GEN_PROBE				ORTAbits.RA1
#define		ANSEL_ALIM_GEN_PROBE		ANSELAbits.ANSA1

#define		TRIS_ALIM_GEN_COMPARATEUR	TRISBbits.TRISB0
#define		ALIM_GEN_COMPARATEUR		ORTBbits.RB0
#define		ANSEL_ALIM_GEN_COMPARATEUR	ANSELBbits.ANSB0

#define		TRIS_ALIM_BAT_PROBE			TRISBbits.TRISB1
#define		ANSEL_ALIM_BAT_PROBE		ANSELBbits.ANSB1

#define		TRIS_ALIM_BAT_CONTROL		TRISCbits.TRISC2
#define		ALIM_BAT_CONTROL			PORTCbits.RC2

#define		TRIS_ALIM_GSM_CONTROL		TRISAbits.TRISA0
#define		ALIM_GSM_CONTROL			PORTAbits.RA0

/********************************************************************
*		ENCX24J600 I/O pins
********************************************************************/
#define		ENC100_INTERFACE_MODE		0

#define		ENC100_CS_TRIS				(TRISCbits.TRISC4)
#define		ENC100_CS_IO				(LATCbits.LATC4)
	
#define		ENC100_SCK_TRIS				(TRISCbits.TRISC3)	
#define		ENC100_SDO_TRIS				(TRISAbits.TRISA4)	
#define		ENC100_SDI_TRIS				(TRISAbits.TRISA9)	
#define 	ENC100_INT_TRIS				(TRISCbits.TRISC5)	
	
#define 	ENC100_SSPBUF				(SPI1BUF)
#define 	ENC100_SPISTAT				(SPI1STAT)
#define 	ENC100_SPISTATbits			(SPI1STATbits)
#define 	ENC100_SPICON1				(SPI1CON1)
#define 	ENC100_SPICON2				(SPI1CON2)

#define		ENC100_LEDA_TRIS			(TRISCbits.TRISC15)
#define		ENC100_LEDA					(PORTCbits.RC15)
#define		ENC100_LEDB_TRIS			(TRISEbits.TRISE12)
#define		ENC100_LEDB					(PORTEbits.RE12)

/********************************************************************
*	I2C
********************************************************************/

//#define		I2CDEVICE1
#define 	I2CDEVICE2

#define		SDA							PORTEbits.RE15
#define		SCL							PORTEbits.RE13

#define 	IOSDA_CONTROL				TRISEbits.TRISE15
#define		SDA_CONTROL					LATEbits.LATE15
#define		ODC_SDA_CONTROL				ODCEbits.ODCE15
#define		SDA_ETAT					PORTEbits.RE15

#define 	IOSCL_CONTROL				TRISEbits.TRISE13
#define		SCL_CONTROL					LATEbits.LATE13
#define		ODC_SCL_CONTROL				ODCEbits.ODCE13

#define		IOSDA						TRISAbits.TRISA8		
#define 	IOSCL						TRISBbits.TRISB4


#define		I2CRCV						I2C2RCV
#define		I2CTRN						I2C2TRN

#define		I2CADD 						I2C2ADD
#define		I2CMSK 						I2C2MSK 

#define		I2CSTAT 					I2C2STAT
#define		I2CSTATbits 				I2C2STATbits
	
#define		I2CCON 						I2C2CON
#define		I2CCONbits 					I2C2CONbits

#define		I2CBRG						I2C2BRG

#define		SI2CIE						IEC3bits.SI2C2IE
#define		SI2CIF						IFS3bits.SI2C2IF
#define		SI2CIP						IPC12bits.SI2C2IP


/*********************************************************************
* IOS FOR EEPROM
*********************************************************************/


#define		EEPROM_SS_PORT				LATBbits.LATB5
#define 	EEPROM_SS_TRIS				TRISBbits.TRISB5
	       
#define 	EEPROM_WP             		LATCbits.LATC10
#define 	EEPROM_WP_TRIS         		TRISCbits.TRISC10
	        
#define 	EEPROM_HOLD            		LATCbits.LATC13
#define 	EEPROM_HOLD_TRIS       		TRISCbits.TRISC13

#define		EEPROM_SCK_TRIS				TRISBbits.TRISB8
#define		EEPROM_SDI_TRIS				TRISBbits.TRISB6
#define		EEPROM_SDO_TRIS				TRISBbits.TRISB7
					
/* A7670G CC-MCore-A7670G-LABE: carrier exposes no SIM_DETECT pin.
 * Software uses AT+CPIN? to interrogate SIM; legacy gate bypassed. */
#define A7670G_SIM_ABSENT 0

#endif
