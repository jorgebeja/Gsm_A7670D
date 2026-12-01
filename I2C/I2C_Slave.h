#ifndef I2C_SLAVE_H

/*****************************************************************************
* 	Nom du projet:       	CIRED Entree EnOcean
* 	Nom du fichier:			I2C_Slave.h
*	Fichier dépendant:		I2C.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		28 septembre 2012
* 	Derniere modification:
*
*	===================================
*	Gere les fonctions I2C du programme
*	===================================
*
*****************************************************************************/

/*****************************************************
*
*	commande I2C
*
*****************************************************/

/*****************************************************
*
*	Processus I²C Slave	
*
*****************************************************/
char 	I2C_Slave_Process();
char 	I2C_Slave_Lecture();
void 	I2C_Slave_CmdI2C(char Data_Cmd_I2C);

/*****************************************************
*
*    Traitement fin de commande I2C
*
*****************************************************/
void I2C_Slave_CmdI2C_End();

typedef enum
{
	I2C_SLAVE_ADR_COMP = 0,
	I2C_SLAVE_ADRH_EMMETEUR,
	I2C_SLAVE_ADRH_EMMETEUR_COMP,
	I2C_SLAVE_ADRL_EMMETEUR,
	I2C_SLAVE_ADRL_EMMETEUR_COMP,
	I2C_SLAVE_DATA,
	I2C_SLAVE_DATA_COMP,
	I2C_SLAVE_DATA_READ,
	I2C_SLAVE_DATA_READ_COMP,
}I2C_SLAVE_INFO;

/*****************************************************
*	variables
*****************************************************/ 
//
// pointeur d'octet dans la commande
extern		BOOL	I2C_Slave_Buffer_RX_Ptr;

extern		char	I2C_Slave_Cmd;

// buffer et pointeur de transmission slave
extern		char	I2C_Slave_Buffer_TX[16];
extern		int		I2C_Slave_Buffer_TX_Ptr;
// nombre d'octet a transmettre au master
extern		int		I2C_Slave_TX_Num;

// buffer et pointeur de reception slave
extern		unsigned char	I2C_Slave_Buffer_RX;
extern		BOOL	I2C_Slave_RX_New;

extern		unsigned char I2C_Slave_Temp1, I2C_Slave_Temp2;

extern		unsigned char I2C_Ptr;
extern		int		I2C_Slave_Info_Type;

extern		BOOL	I2C_Slave_Cmd_Start;
#endif
