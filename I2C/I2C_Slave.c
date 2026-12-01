/*****************************************************************************
* 	Nom du projet:       	CIRED Entree EnOcean
* 	Nom du fichier:			I2C_Slave.c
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

#include "Main.h"

/*****************************************************
*	variables
*****************************************************/ 
//
BOOL			I2C_Slave_Cmd_RX = FALSE;
char			I2C_Slave_Cmd;

// buffer et pointeur de transmission slave
char			I2C_Slave_Buffer_TX[16];
int				I2C_Slave_Buffer_TX_Ptr;

// nombre d'octet a transmettre au master
int				I2C_Slave_TX_Num = 0;

// buffer et pointeur de reception slave
unsigned char	I2C_Slave_Buffer_RX;
BOOL			I2C_Slave_RX_New = FALSE;


int				I2C_Slave_Adrh_Rx = 0;
int				I2C_Slave_Adrl_Rx = 0;

BOOL			I2C_Slave_Cmd_Start = FALSE;
/*****************************************************
*	Variables I2C slave
*****************************************************/
unsigned char I2C_Slave_Temp1, I2C_Slave_Temp2;

// info de commande i2c
unsigned char I2C_Cmd_Rx = FALSE;
unsigned char I2C_Ptr = 0;

int			  I2C_Slave_Info_Type;

/*****************************************************
*	interuption slave I2C
*****************************************************/	
#if defined I2CDEVICE2
	#define 	__SI2C2_ISR    				__attribute__((interrupt, shadow, auto_psv))
	#define		_SI2CInterrupt				__SI2C2_ISR _SI2C2Interrupt	
#endif
#if defined I2CDEVICE1
	#define 	__SI2C1_ISR    				__attribute__((interrupt, shadow, auto_psv))
	#define		_SI2CInterrupt				__SI2C1_ISR _SI2C1Interrupt
#endif	



/*****************************************************
*
*	interuption slave I2C
*
*****************************************************/
void _SI2CInterrupt(void)
{
	BOOL State = FALSE;
	int	 i;
	
	// lecture / ecriture ?
	if(!I2CSTATbits.R_W)
	{
		
		// sauvegarde octet recu
		I2C_Slave_Temp1 = I2CRCV;
		// reception adresse
		if(!I2CSTATbits.D_A)
		{
			// adresse haute recu ?	
			if(I2C_Slave_Temp1 == I2C_AdrH)
			    I2CADD = I2C_ADRL;
			else
			{
				// reception adresse, nouvelle commande
				I2C_Cmd_Rx = FALSE;
					    
			    I2CADD = I2C_AdrH;
			    
			    I2C_Slave_Cmd_RX = FALSE;
			    I2C_Slave_Cmd = 0;
			          
				// pointeur de donnée recu
				I2C_Slave_Buffer_TX_Ptr = 0;	
				I2C_Slave_Info_Type = I2C_SLAVE_ADR_COMP;
			}
		}
		// reception donnée
		else
		{

			switch(I2C_Slave_Info_Type)
			{
			    case I2C_SLAVE_ADR_COMP :
					I2C_Slave_Temp1 = ~I2C_Slave_Temp1;
					I2C_Slave_Temp2 = (I2C_AdrH & 0x0F) + I2C_ADRL;
					if(I2C_Slave_Temp2 == I2C_Slave_Temp1)
						// signal a l'emmeteur la bonne reception
						State = TRUE;
					I2C_Slave_Info_Type = I2C_SLAVE_ADRH_EMMETEUR;
			    break;
			    
			    case I2C_SLAVE_ADRH_EMMETEUR :
			        I2C_Slave_Temp2 = I2C_Slave_Temp1;
			        I2C_Slave_Info_Type = I2C_SLAVE_ADRH_EMMETEUR_COMP; 
			        State = TRUE;
			    break;
			    
			    case I2C_SLAVE_ADRH_EMMETEUR_COMP:
					I2C_Slave_Temp1 = ~I2C_Slave_Temp1;
					
					if(I2C_Slave_Temp2 == I2C_Slave_Temp1)
					{
						// signal a l'emmeteur la bonne reception
						State = TRUE;
						I2C_Slave_Info_Type = I2C_SLAVE_ADRL_EMMETEUR;
					}
					else
			            I2C_Slave_Info_Type = 0; 		
			    break;
			    
			    case I2C_SLAVE_ADRL_EMMETEUR :
			        I2C_Slave_Temp2 = I2C_Slave_Temp1;
			        I2C_Slave_Info_Type = I2C_SLAVE_ADRL_EMMETEUR_COMP;
			        State = TRUE; 
			    break;
			    
			    case I2C_SLAVE_ADRL_EMMETEUR_COMP:
					I2C_Slave_Temp1 = ~I2C_Slave_Temp1;
					
					if(I2C_Slave_Temp2 == I2C_Slave_Temp1)
					{
						// signal a l'emmeteur la bonne reception
						State = TRUE;
						I2C_Slave_Info_Type = I2C_SLAVE_DATA;
					}
					else
			            I2C_Slave_Info_Type = 0; 		
			    break;
			    
			    case I2C_SLAVE_DATA :
			        I2C_Slave_Temp2 = I2C_Slave_Temp1;
			        I2C_Slave_Info_Type = I2C_SLAVE_DATA_COMP; 
			        State = TRUE;
			    break;
			    
			    case I2C_SLAVE_DATA_COMP :
			        I2C_Slave_Temp1 = ~I2C_Slave_Temp1;
					if(I2C_Slave_Temp2 == I2C_Slave_Temp1)
					{
					    I2C_Slave_RX_New = TRUE;
					    I2C_Slave_Buffer_RX = I2C_Slave_Temp2;
					    
						// signal a l'emmeteur la bonne reception
						State = TRUE;
						I2C_Slave_Info_Type = I2C_SLAVE_DATA;
					}
					else
			            I2C_Slave_Info_Type = 0; 
			    break;
			}

			// signaler à l'emmeteur la bonne reception de l'octet ?
			if (State == TRUE)
			{
				// test si blocage d'ack perso
				if(!I2C_Block_Ack_Perso)
				{
			
					i = 0;
					while(!SDA_ETAT)
					{
						IOSDA_CONTROL = 1;
						i++;
						if(i > 400)
							goto i2c_slave_int_end;
					}
					I2C_Delayus(1);
					
					
					IOSDA_CONTROL = 0;SDA_CONTROL = 0;
					
					I2C_Delayus(22);	
					
					// relache SDA
					IOSDA_CONTROL = 1;
	
				}
								
				SI2CIE = 0;
				I2C_Slave_CmdI2C(I2C_Slave_Buffer_RX);	
i2c_slave_int_end:
				SI2CIE = 1;				
			}
		}	
	}
	else
	{
		I2C_Slave_Temp1 = I2CRCV;
		// mode lecture activée
		if(I2C_Slave_Info_Type == I2C_SLAVE_DATA_READ || I2C_Slave_Info_Type == I2C_SLAVE_DATA_READ_COMP)
		{	
			I2CTRN = I2C_Slave_Lecture();
					
			// si tous les octets on été envoyé, on arrête le mode lecture		
			if(I2C_Slave_Buffer_TX_Ptr == I2C_Slave_TX_Num)
				I2C_Slave_Info_Type = 0;
		}
	
	}
	I2CCONbits.SCLREL = 1;			         
	SI2CIF = 0;
	
}

/*****************************************************
*
*    Traitement des transmissions slave	
*
*****************************************************/
char I2C_Slave_Lecture()
{
	unsigned char Buffer;
				
	if(I2C_Slave_Info_Type == I2C_SLAVE_DATA_READ)
	{ 
		I2C_Slave_Info_Type = I2C_SLAVE_DATA_READ_COMP;	
		Buffer = I2C_Slave_Buffer_TX[I2C_Slave_Buffer_TX_Ptr];
		return Buffer;
	}
	if(I2C_Slave_Info_Type == I2C_SLAVE_DATA_READ_COMP)
	{
		I2C_Slave_Info_Type = I2C_SLAVE_DATA_READ;
		Buffer = ~I2C_Slave_Buffer_TX[I2C_Slave_Buffer_TX_Ptr];
		I2C_Slave_Buffer_TX_Ptr++;
		return Buffer;
	}
	return 0;
}

/*****************************************************
*
*	
*
*****************************************************/
char I2C_Slave_Process()
{
	
	return 0;
}

/*****************************************************
*
*    Traitement des commandes I²C recu	
*
*****************************************************/
void I2C_Slave_CmdI2C(char Data_Cmd_I2C)
{
	// signal le debut de la commande
	I2C_Slave_Cmd_Start = TRUE;
	
	// nouvelle donnée recu
	if(!I2C_Slave_RX_New)
	    return;
	I2C_Slave_RX_New = FALSE;
	
	// commande recu ?   
    if(!I2C_Slave_Cmd_RX)
    {
	    I2C_Slave_Cmd = Data_Cmd_I2C;
	    I2C_Slave_Cmd_RX = TRUE;
	   	// pointeur d'octet de commande
		I2C_Ptr = -1;
	}
	
	if(I2C_Slave_Cmd_RX)
	{
		I2C_Slave_CmdI2CMain(I2C_Slave_Cmd, Data_Cmd_I2C);
	}
	
	return;

}

/*****************************************************
*
*    Traitement fin de commande I2C
*
*****************************************************/
void I2C_Slave_CmdI2C_End()
{
	// numéro de commande
	I2C_Slave_Cmd = 0; 
	// info numéro de commande traité
	I2C_Slave_Cmd_RX = FALSE;
	// pointeur d'octet de commande
	I2C_Ptr = 0;
	
	I2CADD = I2C_AdrH;
	
	// signal le debut de la commande
	I2C_Slave_Cmd_Start = FALSE;
}

