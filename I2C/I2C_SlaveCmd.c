/*****************************************************************************
* 	Nom du projet:       	CIRED Entree EnOcean
* 	Nom du fichier:			I2C_SlaveCmd.c
*	Fichier dépendant:		I2C.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		28 septembre 2012
* 	Derniere modification:
*
*	===================================
*	Gere les commande I2C
*	===================================
*
*****************************************************************************/

#include "Main.h"

// sauvegarde des infos de la command en cour
unsigned char	I2C_Slave_Cmd_Buffer[16];

/*****************************************************************************
*
* 	Traitement des commandes  I2C
*
*****************************************************************************/
void I2C_Slave_CmdI2CMain(char cmd, char data)
{
	switch(cmd & 0xF0)
	{
		case I2C_CMD_ALERTE:
			I2C_Slave_CmdI2CAlerte(cmd, data);
		break;
		
		case I2C_CMD_CRYPTAGE:
			I2C_Slave_CmdI2CCryptage(cmd, data);
		break;
		
		case I2C_CMD_SYSTEME:
			I2C_Slave_CmdI2Systeme(cmd, data);
		break;
		
		
	}	   
		  
}

/*****************************************************************************
*
* 	Traitement des commandes I2C du type cryptage
*
*****************************************************************************/
void I2C_Slave_CmdI2CAlerte(char cmd, char data)
{
	int i;
	
	switch(cmd)
	{
		// mise à 1 d'un flag SMS/MAIL
		case I2C_CMD_ALERTE_SMS_TRIGGER:
		case I2C_CMD_ALERTE_MAIL_TRIGGER:
			I2C_Ptr++;
			if(I2C_Ptr == 1)
			{
				if(cmd == I2C_CMD_ALERTE_SMS_TRIGGER)
				{
					AlerteFlag[I2C_Slave_Buffer_RX-1].trigger = TRUE;
					AlerteFlag[I2C_Slave_Buffer_RX-1].save = TRUE;				
				}
				if(cmd == I2C_CMD_ALERTE_MAIL_TRIGGER)
				{
					AlerteMail[I2C_Slave_Buffer_RX-1].trigger = TRUE;
					AlerteMail[I2C_Slave_Buffer_RX-1].save = TRUE;
				}									  			    
				// fin de commande
				I2C_Slave_CmdI2C_End();	
			}	
		break;
		
		// mise à 1 d'un flag SMS/MAIL après un temps (secondes)
		case I2C_CMD_ALERTE_SMS_TRIGGER_TIMER:
		case I2C_CMD_ALERTE_MAIL_TRIGGER_TIMER:
			I2C_Ptr++;
			// numéro de flag
			if(I2C_Ptr == 1)
			{
				I2C_Slave_Cmd_Buffer[I2C_Ptr-1] = I2C_Slave_Buffer_RX-1;
			  			    

			}
			// valeur du timer
			if(I2C_Ptr == 2)
			{
				i = I2C_Slave_Cmd_Buffer[0];
				
				if(cmd == I2C_CMD_ALERTE_SMS_TRIGGER_TIMER)
				{
					// definis le timer utilisé
					AlerteFlag[i].timerUse = TRUE;
					AlerteFlag[i].timer = I2C_Slave_Buffer_RX;
				}
				if(cmd == I2C_CMD_ALERTE_MAIL_TRIGGER_TIMER)
				{
					// definis le timer utilisé
					AlerteMail[i].timerUse = TRUE;
					AlerteMail[i].timer = I2C_Slave_Buffer_RX;
				}  			    
				// fin de commande
				I2C_Slave_CmdI2C_End();	
			}	
		break;
		
		case I2C_CMD_ALERTE_SMS_INFO:
			AlerteFlag[ALERTE_SYSTEME_INFO].trigger = TRUE;			        			    
			// fin de commande
			I2C_Slave_CmdI2C_End();	
		break;
		

	}
}

/*****************************************************************************
*
* 	Traitement des commandes I2C du type cryptage
*
*****************************************************************************/
void I2C_Slave_CmdI2CCryptage(char cmd, char data)
{
	switch(cmd)
	{
		case I2C_CMD_CRYPTAGE_READ:
			I2C_Slave_Buffer_TX[0] = ciredCtx.mode;
			        			    
			// nombre d'octet a transmettre au master
			I2C_Slave_TX_Num = 1;	
			I2C_Slave_Info_Type = I2C_SLAVE_DATA_READ;

			// fin de commande
			I2C_Slave_CmdI2C_End();		
		break;
		
		case I2C_CMD_CRYPTAGE_WRITE:
			I2C_Ptr++;
			if(I2C_Ptr == 1)
			{
				ciredCtx.mode = I2C_Slave_Buffer_RX;
				// sauvegarde du mode sur l'eeprom
				config_Write_cMode();
				        			    
				// fin de commande
				I2C_Slave_CmdI2C_End();	
			}	
		break;
		
		case I2C_CMD_KEY_READ:
			I2C_Ptr++;
			// numéro de clé
			if(I2C_Ptr == 1)
				I2C_Slave_Cmd_Buffer[I2C_Ptr-1] = I2C_Slave_Buffer_RX;
			// index de clé
			if(I2C_Ptr == 2)
			{		
				if(I2C_Slave_Buffer_RX <= strlen(ciredCtx.key[I2C_Slave_Cmd_Buffer[0]]) && I2C_Slave_Cmd_Buffer[0] < CIRED_CRYPTE_KEY_NUM)		
					I2C_Slave_Buffer_TX[0] = ciredCtx.key[I2C_Slave_Cmd_Buffer[0]][I2C_Slave_Buffer_RX];
				else
					I2C_Slave_Buffer_TX[0] = 0x00;
					        			    
				// nombre d'octet a transmettre au master
				I2C_Slave_TX_Num = 1;	
				I2C_Slave_Info_Type = I2C_SLAVE_DATA_READ;
	
				// fin de commande
				I2C_Slave_CmdI2C_End();
			}	
		break;
	}
}

/*****************************************************************************
*
* 	Traitement des commandes I2C du type systeme
*
*****************************************************************************/
void I2C_Slave_CmdI2Systeme(char cmd, char data)
{
	unsigned char cmdB = cmd;
	switch(cmdB)
	{	
		case I2C_CMD_SYSTEME_CIRED_RESEAUX_READ:
			I2C_Slave_Buffer_TX[0] = I2C_Etat;
			        			    
			// nombre d'octet a transmettre au master
			I2C_Slave_TX_Num = 1;	
			I2C_Slave_Info_Type = I2C_SLAVE_DATA_READ;

			// fin de commande
			I2C_Slave_CmdI2C_End();
		break;

		
		case I2C_CMD_SYSTEME_ADRH_CHANGE:
			I2C_Ptr++;
			// numéro de flag
			if(I2C_Ptr == 1)
			{
				I2C_AdrH = (I2C_Slave_Buffer_RX-1)*2+I2C_ADRH;
				 
				config_Write_I2CAdrH();
				      			    
				// fin de commande
				I2C_Slave_CmdI2C_End();	
			}
		break;
		
		case I2C_CMD_SYSTEME_REBOOT:
			
			Gsm_Reset_SIM900_Request = TRUE;
			mainRebootTimer = 0;
		
			
			// fin de commande
			I2C_Slave_CmdI2C_End();	
		break;
		
		case I2C_CMD_SYSTEME_VERSION:
		
			I2C_Slave_Buffer_TX[0] = VERSION_TYPE_1;
		    I2C_Slave_Buffer_TX[1] = VERSION_TYPE_2;
			I2C_Slave_Buffer_TX[2] = VERSION_CARTE;	
			I2C_Slave_Buffer_TX[3] = VERSION_SOFT_1;
		    I2C_Slave_Buffer_TX[4] = VERSION_SOFT_2;
						        			    
			// nombre d'octet a transmettre au master
			I2C_Slave_TX_Num = 5;	
			I2C_Slave_Info_Type = I2C_SLAVE_DATA_READ;

			// fin de commande
			I2C_Slave_CmdI2C_End();
			
		break;
		
		case I2C_CMD_SYSTEME_I2C_DROIT:
			I2C_Ptr++;
			// etat i²C
			if(I2C_Ptr <= 2)
				I2C_Slave_Cmd_Buffer[I2C_Ptr-1] = I2C_Slave_Buffer_RX;
			// index de clé
			if(I2C_Ptr == 2)
			{
				// I2C_STATE_OFF = 0			
				// I2C_STATE_READ_WRITE = 1
				// I2C_STATE_READ = 2
				// I2C_STATE_WRITE = 3
				if(I2C_Slave_Cmd_Buffer[0] > 3)
					I2C_Slave_Cmd_Buffer[0] = 0;
					
				I2C_Etat = I2C_Slave_Cmd_Buffer[0];
				
				// sauvegarde de l'etat ?
				if(I2C_Slave_Cmd_Buffer[1])
					config_Write_reseauxCired();
		  			    
				// fin de commande
				I2C_Slave_CmdI2C_End();	
			}
		break;
		
	}
}

