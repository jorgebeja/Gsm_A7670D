#ifndef I2C_SLAVECMD_H

/*****************************************************************************
* 	Nom du projet:       	CIRED GSM
* 	Nom du fichier:			I2C_SlaveCmd.h
*	Fichier dépendant:		I2C.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		8 septembre 2011
* 	Derniere modification:
*
*	===================================
*	Gere les commande I2C
*	===================================
*
*****************************************************************************/

#define	I2C_CMD_ALERTE						0x00
#define	I2C_CMD_ALERTE_MAIL_TRIGGER			0x00
#define	I2C_CMD_ALERTE_MAIL_TRIGGER_TIMER	0x01
#define	I2C_CMD_ALERTE_SMS_TRIGGER			0x06
#define	I2C_CMD_ALERTE_SMS_TRIGGER_TIMER	0x07
#define	I2C_CMD_ALERTE_SMS_INFO				0x08


#define	I2C_CMD_CRYPTAGE					0x10
#define	I2C_CMD_CRYPTAGE_READ				0x10
#define	I2C_CMD_CRYPTAGE_WRITE				0x11
#define	I2C_CMD_KEY_READ					0x12
#define	I2C_CMD_KEY_WRITE					0x13


#define	I2C_CMD_SYSTEME						0xF0
#define	I2C_CMD_SYSTEME_CIRED_RESEAUX_READ	0xF1
#define	I2C_CMD_SYSTEME_ADRH_CHANGE			0xF2
#define I2C_CMD_SYSTEME_REBOOT				0xF3
#define	I2C_CMD_SYSTEME_VERSION				0xF4
#define	I2C_CMD_SYSTEME_I2C_DROIT			0xF5
	
/*****************************************************************************
*
* 	Traitement des commandes  I2C
*
*****************************************************************************/
void I2C_Slave_CmdI2CMain(char cmd, char data);

/*****************************************************************************
*
* 	Traitement des commandes  I2C
*
*****************************************************************************/
void I2C_Slave_CmdI2CCryptage(char cmd, char data);
void I2C_Slave_CmdI2Systeme(char cmd, char data);
void I2C_Slave_CmdI2CAlerte(char cmd, char data);

#endif

