/*****************************************************************************
* 	Nom du projet:       	CIRED Entree EnOcean
* 	Nom du fichier:			I2CDefs.c
*	Fichier dépendant:		I2CDefs.h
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
*	commentaite:
*	A chaque stop i²c rechercher l'adresse haute (traitement de faux appelle) et faire I2CCONbits.SCLREL = 1 (relachement de SCL)
*	Ces action doivent être faite le plus souvent possible
*
*****************************************************************************/

#include "Main.h"

/*****************************************************************************
*		Variables
*****************************************************************************/
int				I2C_Etat = I2C_STATE_READ_WRITE;


BOOL			I2C_Block_Ack_Perso = FALSE;

int				I2C_AdrH;

/*****************************************************************************
* 
*		Type		:	Processus I²C
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
BOOL I2C_Bus_Block = FALSE;
BOOL I2C_Bus_Block_Req = FALSE;
void I2C_Process()
{
	char    Temp;
	int		i, j;
	
	// traitement faux appelle i²c
	// si on a recu un stop sur le bus, on l'adresse haute
	if(I2CSTATbits.P)
	{
		I2CADD = I2C_AdrH;
		// relacher SCL
		I2CCONbits.SCLREL = 1;	
		
	}
	// antiblocage i²c
	I2C_Bus_Block = TRUE;
	j = 0;
	for(i=0 ; i<400 ; i++)
	{
		I2C_Delayus(10);
		if(SDA && SCL)
		{
			I2C_Bus_Block = FALSE;
			break;
		}		
	}	
	if(I2C_Bus_Block)
	{
		if(!I2C_Bus_Block_Req)
		{
			AlerteFlag[ALERTE_I2C].trigger = TRUE;			
			AlerteMail[ALERTE_I2C].trigger = TRUE;
		}
		I2C_Bus_Block_Req = TRUE;
		
		I2C_Init();
	}
	else
		I2C_Bus_Block_Req = FALSE;
	
	// erreur reception overflow
	if(I2CSTATbits.I2COV)
	{
		Temp = I2CRCV;
	    I2CSTATbits.I2COV = 0;
	}
	if(I2CSTATbits.IWCOL)
	{
		I2CTRN = 0;
		I2CSTATbits.IWCOL = 0;
		
	}    

	// signal le traffic i2c
	LED_I2C = !SCL;

	// relache scl
	I2CCONbits.SCLREL = 1;	
		
	I2C_Slave_Process();			 	    
			
}

/*****************************************************
*	init I2C
*	Prototype externe
*****************************************************/

void I2C_Init()
{
	I2C_AdrH = 0xF0;
	
	//Baud Rate.
	I2CBRG = 255; 
	
	IOSDA = 0;
	IOSCL = 0;

	IOSDA_CONTROL = 1;
	IOSCL_CONTROL = 1;
		
	SDA_CONTROL	= 0;
	SCL_CONTROL = 0;
	
	I2CRCV = 0x0000;
	I2CTRN = 0x0000;

	I2CADD = I2C_AdrH;	
	I2CMSK = 0x0000;
	I2CSTAT = 0;
		
	I2CCON = 0;
	I2CCON = 0x9640;//0x9600; // 0x9200

	// mode SMBUS on, changement des sueils i2c
	I2CCONbits.SMEN = 1;
	
	// active les interuptions de receptions i²c
	SI2CIE = 1;
	SI2CIF = 0;
	// priorité de l'interruption slave i²c
	SI2CIP = 3;
}

/*****************************************************
*
*	Delay par pas de 1µs
*
*****************************************************/
void I2C_Delayus(int us)
{
	int	i2cT1, i2cT2;

	for(i2cT1=0 ; i2cT1<us ; i2cT1++)
	{
		for(i2cT2=0 ; i2cT2<9 ; i2cT2++);
	}
}

/*****************************************************
*
*	Retourne si l'etat dans lequel se trouve le réseau I2C
*	permet l'éxécution de la commande
*
*	entrée : cmdState -> type de commande (I2C_STATE_WRITE ou I2C_STATE_READ)
*			 getState -> buffer dans lequel la réponse est stockée
*
*	sortie : true -> la commande peut être éxécutée
*			 false -> la commande ne peut pas être éxécuté
*
*****************************************************/
BOOL I2C_GetCmdState(int cmdState)
{

	// commande de lecture
	if(cmdState == I2C_CMD_READ)
	{
		// si le reseaux cired n'est pas en lecture
		if(I2C_Etat == I2C_STATE_WRITE || I2C_Etat == I2C_STATE_OFF)
			return FALSE;
		if(I2C_Etat == I2C_STATE_READ || I2C_Etat == I2C_STATE_READ_WRITE)
			return TRUE;
	}
	// commande d'écriture
	if(cmdState == I2C_CMD_WRITE)
	{
		// si le reseaux cired n'est pas en écriture
		if(I2C_Etat == I2C_STATE_READ || I2C_Etat == I2C_STATE_OFF)
			return FALSE;
		if(I2C_Etat == I2C_STATE_WRITE || I2C_Etat == I2C_STATE_READ_WRITE)
			return TRUE;
	}
	
	return FALSE;
	
}

/*****************************************************
*
*	Retourne l'etat dans lequel se trouve le réseau I2C
*
*	entrée : getState -> buffer dans lequel la réponse est stockée
*
*	sortie : aucune
*
*****************************************************/
void I2C_GetI2CState(char *getState)
{
	char buffer[64];
	
	// etat du reseaux
	switch(I2C_Etat)
	{
		case I2C_STATE_OFF:
			sprintf(buffer, "<reponse>CIRED_ETAT_%i</reponse>", CODE_I2C_STATE_OFF);
		break;
		
		case I2C_STATE_READ:
			sprintf(buffer, "<reponse>CIRED_ETAT_%i</reponse>", CODE_I2C_STATE_READ);
		break;
		
		case I2C_STATE_WRITE:
			sprintf(buffer, "<reponse>CIRED_ETAT_%i</reponse>", CODE_I2C_STATE_WRITE);
		break;
		
		case I2C_STATE_READ_WRITE:
			sprintf(buffer, "<reponse>CIRED_ETAT_%i</reponse>", CODE_I2C_STATE_ON);
		break;
		
	}
	sprintf(getState, buffer);
	
	
}


/*****************************************************************************
* 
*		Type		: controle des interruptions
*
*		commentaire	: 
*		
*   	Entrée		: bool active -> activer/désactiver les intérruptions
*                             
*****************************************************************************/
void I2C_InterruptionControl(BOOL active)
{
	
	if(active)
	{
	
		IEC0bits.T2IE = 1;
		IEC0bits.T1IE = 1;
				
		IEC1bits.INT1IE = 1;
	//	SI2CIE = 1; 
	
	}
	else
	{

		IEC0bits.T2IE = 0;
		IEC0bits.T1IE = 0;
				
		IEC1bits.INT1IE = 0;
		
	//	SI2CIE = 0; 
		
	}
}
	
