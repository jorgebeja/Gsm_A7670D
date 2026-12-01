#include "Main.h"

/*********************************************************************
*
*	traitement des requetes pour les commandes IR
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_IR()
{
	int	i, j, k;
	
	BYTE 	*ptr;
	
	unsigned char	temp[64], temp2[64];

	for(j=0 ; j<strlen(http_Requete.reponse) ; j++)
		http_Requete.reponse[j] = 0x00;	
		
	// si la code de validation n'est pas correct
	if(!http_Requete.ciredKey)
	{
		sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_SECURITE_KEY_ERREUR);
		return FALSE;
	}
	
	
	// reseaux cired désactivée
	if(I2C_Etat == I2C_STATE_OFF)
	{
		sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_STATE_OFF);
		return FALSE;
	}
			
	// adresse haute
	ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"adrh");
	sprintf((char*)temp, "%s", ptr);
	http_Requete.adrh = atoi((char*)temp);
	if(http_Requete.adrh != 0xF0 && http_Requete.adrh != 0xF2 && http_Requete.adrh != 0xF4 && http_Requete.adrh != 0xF6)
	{
		sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ADRH_ERREUR);
		return FALSE;
	}
		
	// adresse basse
	ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"adrl");
	sprintf((char*)temp, "%s", (char*)ptr);
	http_Requete.adrl = atoi((char*)temp);
	if(http_Requete.adrl != 0xE2 && http_Requete.adrl != 0xE3 && http_Requete.adrl != 0xE4)
	{
		sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ADRL_ERREUR);
		return FALSE;
	}
		
	// adresse haute incrémenté
	http_Requete.adrh_inc = http_Requete.adrh + 1;
			
	// recupere la commande de sortie
	ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmd");
	sprintf((char*)http_Requete.cmd, "%s", ptr);
			
	if(!strcmp(http_Requete.type, "ir"))
	{
		// recupere la commande de sortie
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmd");
		sprintf(http_Requete.cmd, "%s",  ptr);
		
		
		/*********************************************************
		* chargement des configs d'une commande
		*********************************************************/	
		if(!strcmp(http_Requete.cmd, "wCmdConfig"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			i = atoi((char*)ptr);
			if(i >= 1 && i <= 255)
			{
				// id de la commande maitre		
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"id");
				j = atoi((char*)ptr);
				
				// type de commanade (direct = 1, long = 2, long relaché = 3)
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmdType");
				k = 0;
				if(!strcmp((char*)ptr, "direct"))
					k = 1;
				if(!strcmp((char*)ptr, "long"))
					k = 2;		
				if(!strcmp((char*)ptr, "longRelache"))
					k = 3;
				if(k != 0)
				{
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X05%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, i, j, k);
					http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)http_Requete.reponse, 0);	
								
				}
			}
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
			if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
			if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);											
			return TRUE;
		}

		/*********************************************************
		* chargement des configs d'une commande
		*********************************************************/	
		else if(!strcmp(http_Requete.cmd, "rCmdId"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			i = atoi((char*)ptr);
			if(i >= 1 && i <= 255)
			{
				// type de commanade (direct = 1, long = 2, long relaché = 3)
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmdType");
				k = 0;
				if(!strcmp((char*)ptr, "direct"))
					k = 1;
				if(!strcmp((char*)ptr, "long"))
					k = 2;		
				if(!strcmp((char*)ptr, "longRelache"))
					k = 3;
				if(k != 0)
				{
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X0A%02X%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, i, k, http_Requete.adrh_inc);
					http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);	
						
					if(http_Requete.reponseEtat == I2C_OK)	
						sprintf(http_Requete.reponse, "<id>%i</id>", temp[0]);
					else
						sprintf(http_Requete.reponse, "<id> </id>");
				}
				if(http_Requete.reponseEtat == I2C_OK)
					sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
				else if(http_Requete.reponseEtat == I2C_ACK)
					sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
				else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
					sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
				return TRUE;
			}
			else
				return FALSE;
		}
		/*********************************************************
		* chargement des configs d'une commande
		*********************************************************/	
		else if(!strcmp(http_Requete.cmd, "rCmdTrame"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			i = atoi((char*)ptr);
			if(i >= 1 && i <= 255)
			{
				// type de commanade (direct = 1, long = 2, long relaché = 3)
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmdType");
				k = 0;
				if(!strcmp((char*)ptr, "direct"))
					k = 1;
				if(!strcmp((char*)ptr, "long"))
					k = 2;		
				if(!strcmp((char*)ptr, "longRelache"))
					k = 3;
				if(k != 0)
				{
					
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X0C%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, i, k);
					http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 0);	
					
					if(http_Requete.reponseEtat == I2C_OK)
					{
						DelayMs(500);
						
						http_Requete.reponse[0] = 0x00;
						for(i=0 ; i<10 ; i++)
						{
							sprintf(http_Requete.reponse, "%s<trame> ", http_Requete.reponse); 
							for(k=0 ; k<24 ; k++)
							{
								sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X0D%02X%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, i, k, http_Requete.adrh_inc);
								http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);	

								if(temp[0] == 0x00)
									break;
										
								sprintf(http_Requete.reponse, "%s%c", http_Requete.reponse, temp[0]);
								
								
							}
							sprintf(http_Requete.reponse, "%s </trame>", http_Requete.reponse); 						
						}	
					}
				}
				if(http_Requete.reponseEtat == I2C_OK)
					sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
				else if(http_Requete.reponseEtat == I2C_ACK)
					sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
				else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
					sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
				return TRUE;
			}
			else
				return FALSE;			
		}
		
		/*********************************************************
		* chargement des configs d'une commande
		*********************************************************/	
		else if(!strcmp(http_Requete.cmd, "rCmdCode"))
		{


			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X0BT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);	
					
			if(http_Requete.reponseEtat == I2C_OK)	
				sprintf(http_Requete.reponse, "<code>%i</code>", temp[0]);
			else
				sprintf(http_Requete.reponse, "<code> </code>");
		
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
			else if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
			else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
			return TRUE;
		}
		/*********************************************************
		* chargement des configs d'une commande
		*********************************************************/	
		else if(!strcmp(http_Requete.cmd, "rNom"))
		{
			temp[0] = -1;
			i = 0;
			do
			{
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XF6%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, i, http_Requete.adrh_inc);
				http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);
				
				temp2[i] = temp[0];
				i++;	
										
			}while(temp[0] != 0x00);
		

			if(http_Requete.reponseEtat == I2C_OK)	
				sprintf(http_Requete.reponse, "<nom>%s</nom>", temp2);
			else
				sprintf(http_Requete.reponse, "<nom> </nom>");	
			
		
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
			else if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
			else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
			return TRUE;									
		}
		/*********************************************************
		* chargement des trames d'une commande
		*********************************************************/	
		else if(!strcmp(http_Requete.cmd, "wCmdTrame"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"ptr");
			i = atoi((char*)ptr);
			if(i >= 1 && i <= 10)
			{
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X06%02X", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, i-1);
				// id de la commande maitre		
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"trame");
				for(i=0 ; i<strlen((char*)ptr) ; i++)
					sprintf((char*)http_Requete.trame, "%s%02X", http_Requete.trame, ptr[i]);
				sprintf((char*)http_Requete.trame, "%sP", http_Requete.trame);	
				http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)http_Requete.reponse, 0);					

			}
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
			if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
			if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);									
			return TRUE;
		}
	
		/*********************************************************
		* changement information des agenda
		*********************************************************/	
		else if(!strcmp(http_Requete.cmd, "wCmdValide"))
		{
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X07P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)http_Requete.reponse, 0);	
			
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
			if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
			if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);						
			return TRUE;
		}
		
		/*********************************************************
		* suppression d'une commande
		*********************************************************/	
		else if(!strcmp(http_Requete.cmd, "wCmdDelete"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			i = atoi((char*)ptr);
			if(i >= 1 && i <= 255)
			{
				// type de commanade (direct = 1, long = 2, long relaché = 3)
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmdType");
				j = 0;
				if(!strcmp((char*)ptr, "direct"))
					j = 1;
				if(!strcmp((char*)ptr, "long"))
					j = 2;		
				if(!strcmp((char*)ptr, "longRelache"))
					j = 3;
				if(j != 0)
				{
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X09%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, i, j);
					http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)http_Requete.reponse, 0);	
								
				}
			}
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
			if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
			if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);								
			return TRUE;
		}
		/*********************************************************
		* commande lecture version
		*********************************************************/
		else if(!strcmp(http_Requete.cmd, "version"))
		{
			// test si la command peu etre éxécutée
			if(!I2C_GetCmdState(I2C_CMD_READ))
			{
				I2C_GetI2CState(http_Requete.reponse);
				return FALSE;
			}
			
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XF1T%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 5);	
	
			if(http_Requete.reponseEtat == I2C_OK)	
				sprintf(http_Requete.reponse, "<version>%c%c.%c%c.%c</version>", temp[0], temp[1], temp[2], temp[3], temp[4]);
			else
				sprintf(http_Requete.reponse, "<version> </version>");
						
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
			else if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
			else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
			return TRUE;
		}
		/*********************************************************
		* commande lecture date de programmation
		*********************************************************/
		else if(!strcmp((char*)http_Requete.cmd, "progDate"))
		{
			// test si la command peu etre éxécutée
			if(!I2C_GetCmdState(I2C_CMD_READ))
			{
				I2C_GetI2CState(http_Requete.reponse);
				return FALSE;
			}
			
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XF0T%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 3);	
			sprintf((char*)http_Requete.reponse, "%i/%i/%i", temp[0], temp[1], temp[2]);
			
			if(http_Requete.reponseEtat == I2C_OK)	
				sprintf((char*)http_Requete.reponse, "<progDate>%i/%i/%i</progDate>", temp[0], temp[1], temp[2]);
			else
				sprintf(http_Requete.reponse, "<progDate> </progDate>");
						
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
			else if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
			else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);
			return TRUE;
		}
		/*********************************************************
		* commande changement adresse haute i²c
		*********************************************************/
		else if(!strcmp((char*)http_Requete.cmd, "adrHChange"))
		{
			// test si la command peu etre éxécutée
			if(!I2C_GetCmdState(I2C_CMD_WRITE))
			{
				I2C_GetI2CState((char*)http_Requete.reponse);
				return FALSE;
			}
			
			// groupe rgb
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"newAdrH");
			sprintf((char*)temp, "%s", ptr);
			http_Requete.argument[0] = atoi((char*)temp);
			if(http_Requete.argument[0] != 0xF0 && http_Requete.argument[0] != 0xF2 && http_Requete.argument[0] != 0xF4 && http_Requete.argument[0] != 0xF6)
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ADRH_ERREUR);
				return FALSE;
			}
			
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XF2%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
			
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)http_Requete.reponse, 0);		
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
			if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
			if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);		
			return TRUE;
		}
		/*********************************************************
		* commande reboot
		*********************************************************/
		else if(!strcmp((char*)http_Requete.cmd, "reboot"))
		{
			// test si la command peu etre éxécutée
			if(!I2C_GetCmdState(I2C_CMD_WRITE))
			{
				I2C_GetI2CState(http_Requete.reponse);
				return FALSE;
			}
			
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XF3P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
			
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)http_Requete.reponse, 0);	
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
			if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
			if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);		
			return TRUE;
		}
		/*********************************************************
		* commande format
		*********************************************************/
		else if(!strcmp(http_Requete.cmd, "format"))
		{
			// test si la command peu etre éxécutée
			if(!I2C_GetCmdState(I2C_CMD_WRITE))
			{
				I2C_GetI2CState(http_Requete.reponse);
				return FALSE;
			}
			
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XF4P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
			
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)http_Requete.reponse, 0);	
			if(http_Requete.reponseEtat == I2C_OK)
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
			if(http_Requete.reponseEtat == I2C_ACK)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
			if(http_Requete.reponseEtat == I2C_ACK_ADRH)
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);			
			return TRUE;
		}			
					
	}
	return FALSE;
}
