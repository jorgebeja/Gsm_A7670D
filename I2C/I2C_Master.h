#ifndef I2C_MASTER_H

/*****************************************************************************
* 	Nom du projet:       	CIRED GSM
* 	Nom du fichier:			I2C_Master.h
*	Fichier dépendant:		I2C.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		8 septembre 2011
* 	Derniere modification:
*
*	===================================
*	Gere les fonctions I2C du programme
*	===================================
*
*****************************************************************************/

/*****************************************************
*
*    Processus I²C Master	
*
*****************************************************/

char    I2C_Master_Process();
int		I2C_Master_Start();
int 	I2C_Master_Restart();
int 	I2C_Master_Stop();
int 	I2C_Master_Write(BYTE Value);
char	I2C_Master_Read();
int 	I2C_Master_Ack();
int 	I2C_Master_NotAck();

char 	I2C_Master_Send_Repeteur (char *I2CTrameWrite, char *I2CTrameRead, int NumRead);
char 	I2C_Master_Send (char *I2CTrameWrite, char *I2CTrameRead, int NumRead);

int 	I2C_Master_Prepare_Exe(int NumRead);
char 	I2C_Master_Prepare_Data (char Data);

/**********************************************************
*	
*	envois d'une trame I2C avec repeteur en cas d'erreur ACK
*
**********************************************************/
char I2C_Master_Send_Repeteur (char *I2CTrameWrite, char *I2CTrameRead, int NumRead);

#endif
