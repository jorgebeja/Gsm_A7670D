#include "Main.h"

/*********************************************************************
*
*	traitement des requetes pour les commandes DMX
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_Dmx()
{
	BYTE 	*ptr;
	
	int			i, j;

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
	if(http_Requete.adrl != 0xE0)
	{
		sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ADRL_ERREUR);
		return FALSE;
	}
		
	// adresse haute incrémenté
	http_Requete.adrh_inc = http_Requete.adrh + 1;
			
	// recupere la commande de sortie
	ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmd");
	sprintf((char*)http_Requete.cmd, "%s", ptr);
	
	/*********************************************************
	* commande ecriture de canal
	*********************************************************/
	if(!strcmp(http_Requete.cmd, "wCanalVal"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"canal");
		sprintf((char*)temp, "%s", ptr);		
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CANAL_ERREUR);
			return FALSE;
		}
		// valeur du timer
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
		sprintf((char*)temp, "%s", ptr);	
		http_Requete.argument[2] = atoi((char*)temp);
			
		// sauvegarde
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"save");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[3] = atoi((char*)temp);
		if(http_Requete.argument[3] > 1)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_SAVE_ERREUR);
			return FALSE;
		}
						
				
		// valeur du canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"valeur");
		sprintf((char*)temp, "%s", ptr);
		if(!strcmp((char*)temp, "eeprom"))
		{
			if(http_Requete.argument[2] > 0)
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X52%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);
			else
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X42%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
			
		}
		else if(!strcmp((char*)temp, "random"))
		{
			if(http_Requete.argument[2] > 0)
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X72%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);
			else
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X62%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
		}	
		else
		{
			http_Requete.argument[1] = atoi((char*)temp);

			// si variation
			if(http_Requete.argument[2] > 0)
			{
				// si sauvegarde
				if(http_Requete.argument[3] == 1)
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X32%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2]);
				else
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X22%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2]);

			}
			else
			{
				// si sauvegarde
				if(http_Requete.argument[3] == 1)
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X12%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1]);
				else
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X02%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1]);
			}	

		}		
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur(http_Requete.trame, http_Requete.reponse, 0);
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);	
		return TRUE;
	}
	/*********************************************************
	* commande incrément/décrément d'un canal
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "wCanalInc" ) || !strcmp(http_Requete.cmd, "wCanalDec"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"canal");
		sprintf((char*)temp, "%s", (char*)ptr);		
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CANAL_ERREUR);
			return FALSE;
		}
		// valeur du canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"valeur");
		sprintf((char*)temp, "%s", (char*)ptr);	
		http_Requete.argument[1] = atoi((char*)temp);

		if(http_Requete.argument[1] < 1)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_VALEUR_ERREUR);
			return FALSE;
		}		
		// valeur du timer
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
		sprintf((char*)temp, "%s", (char*)ptr);	
		http_Requete.argument[2] = atoi((char*)temp);
						
		// sauvegarde
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"save");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[3] = atoi((char*)temp);
		if(http_Requete.argument[3] > 1)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_SAVE_ERREUR);
			return FALSE;
		}
						
				

		if(!strcmp(http_Requete.cmd, "wCanalInc"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X04%02X%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2], http_Requete.argument[3]);		
		if(!strcmp(http_Requete.cmd, "wCanalDec"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X14%02X%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2], http_Requete.argument[3]);

		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, http_Requete.reponse, 0);
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);	
		return TRUE;
	}
	/*********************************************************
	* commande incrément/décrément d'un canal
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "wCanalVarOn" ) || !strcmp(http_Requete.cmd, "wCanalVarOff"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		

	
		if(!strcmp(http_Requete.cmd, "wCanalVarOn" ))
		{
			// numéro de canal
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"canal");
			sprintf((char*)temp, "%s", (char*)ptr);		
			http_Requete.argument[0] = atoi((char*)temp);
			
			if(http_Requete.argument[0] < 1)
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CANAL_ERREUR);
				return FALSE;
			}
			
						
			// valeur du timer
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
			sprintf((char*)temp, "%s", (char*)ptr);	
			http_Requete.argument[1] = atoi((char*)temp);
			
			// numéro de trame
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			sprintf((char*)temp, "%s", (char*)ptr);		
			http_Requete.argument[2] = atoi((char*)temp);
			
			if(http_Requete.argument[2] < 1)
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_TRAME_NUM);
				return FALSE;
			}			
		}			
		

		if(!strcmp(http_Requete.cmd, "wCanalVarOn"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X03%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2]);		
		if(!strcmp(http_Requete.cmd, "wCanalVarOff"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X23P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);

		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, http_Requete.reponse, 0);
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);	
		return TRUE;
	}
	/*********************************************************
	* commande incrément/décrément d'un canal
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "wGroupeVarOn" ) || !strcmp(http_Requete.cmd, "wGroupeVarOff"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		
		if(!strcmp(http_Requete.cmd, "wGroupeVarOn" ))
		{
			// numéro de groupe
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
			sprintf((char*)temp, "%s", (char*)ptr);		
			http_Requete.argument[0] = atoi((char*)temp);
			
			if(http_Requete.argument[0] < 1)
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
				return FALSE;
			}
						
			// valeur du timer
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
			sprintf((char*)temp, "%s", (char*)ptr);	
			http_Requete.argument[1] = atoi((char*)temp);
			
			// numéro de trame
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			sprintf((char*)temp, "%s", (char*)ptr);		
			http_Requete.argument[2] = atoi((char*)temp);
			
			if(http_Requete.argument[2] < 1)
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_TRAME_NUM);
				return FALSE;
			}			
		}			

		if(!strcmp(http_Requete.cmd, "wGroupeVarOn"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X53%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2]);		
		if(!strcmp(http_Requete.cmd, "wGroupeVarOff"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X73P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);

		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, http_Requete.reponse, 0);
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);	
		return TRUE;
	}		
	/*********************************************************
	* commande lecture de canal
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "rCanalVal"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"canal");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		
		if(http_Requete.argument[0] < 1)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CANAL_ERREUR);
			return FALSE;
		}
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X16%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		
		temp[0] = 0x00;
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);		
		sprintf((char*)http_Requete.reponse, "<canal><valeur>%i</valeur>", temp[0]);
		
		// lecture valeur sauvegardée
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X26%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		temp[0] = 0x00;
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);		
		sprintf((char*)http_Requete.reponse, "%s<valeur_sauvegarde>%i</valeur_sauvegarde></canal>", (char*)http_Requete.reponse, temp[0]);
			
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);		
		return TRUE;
	}	
	/*********************************************************
	* commande ecriture de groupe d'un canal
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "wCanalGroupe"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		// numéro de groupe
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		// pointeur sur le groupe
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"ptr");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[1] = atoi((char*)temp);
		if(http_Requete.argument[1] > 32)
		{
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
						
		// numéro de canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"canal");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[2] = atoi((char*)temp);
		
		sprintf(http_Requete.trame, "S%02X%02X%02X%02X85%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2]);	

		http_Requete.reponseEtat = I2C_Master_Send_Repeteur(http_Requete.trame, http_Requete.reponse, 0);	
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);
		return TRUE;
	}	
	/*********************************************************
	* commande lecture de groupe d'un canal
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "rCanalGroupe"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de groupe
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CANAL_ERREUR);
			return FALSE;
		}
		// pointeur sur le groupe
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"ptr");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[1] = atoi((char*)temp);
		if(http_Requete.argument[1] < 1 || http_Requete.argument[1] > 32)
		{
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CANAL_ERREUR);
			return FALSE;
		}
		
		sprintf(http_Requete.trame, "S%02X%02X%02X%02X95%02X%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.adrh_inc);

		temp[0] = 0x00;
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);
			
		sprintf((char*)http_Requete.reponse, "<canal><groupe>%i</groupe></canal>", temp[0]);
	
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;
	}
	
	/*********************************************************
	* commande ecriture de offset d'un canal
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "wCanalOffset"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"canal");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[0] = atoi((char*)temp);

		if(http_Requete.argument[0] < 1)
		{
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CANAL_ERREUR);
			return FALSE;
		}
		
		// valeur offset du canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"valeur");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[1] = atoi((char*)temp);

		// offset du canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"offset");
		sprintf((char*)temp, "%s", (char*)ptr);
		if(!strcmp((char*)temp, "bas"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X25%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1]);	
		else if(!strcmp((char*)temp, "haut"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X05%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1]);	
		else
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_OFFSET_ERREUR);
			return FALSE;
		}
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
	* commande lecture de offset d'un canal
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "rCanalOffset"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"canal");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[0] = atoi((char*)temp);

		if(http_Requete.argument[0] < 1)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CANAL_ERREUR);
			return FALSE;
		}
		
		
		// offset 
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"offset");
		sprintf((char*)temp, "%s", (char*)ptr);
		if(!strcmp((char*)temp, "bas"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X35%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		else if(!strcmp((char*)temp, "haut"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X15%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);	
		else
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_OFFSET_ERREUR);
			return FALSE;
		}
		temp2[0] = 0x00;
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp2, 1);	
		sprintf((char*)http_Requete.reponse, "<canal><offset><%s>%i</%s></offset></canal>", temp, temp2[0], temp);
	
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;
	}			
	/*********************************************************
	* commande ecriture d'un groupe
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "wGroupeVal"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de groupe
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		// valeur du timer
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[1] = atoi((char*)temp);	
					
		// valeur du groupe
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"valeur");
		sprintf((char*)temp, "%s", ptr);
		if(!strcmp((char*)temp, "eeprom"))
		{
			// si variation
			if(http_Requete.argument[1] > 0)
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XD2%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1]);
			else
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XC2%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
			
		}
		else if(!strcmp((char*)temp, "random"))
		{
			// si variation
			if(http_Requete.argument[1] > 0)
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XF2%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1]);
			else
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XE2%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
				
		}
		else
		{
			// sauvegarde la valeur
			sprintf((char*)temp, "%s", (char*)ptr);
			http_Requete.argument[3] = atoi((char*)temp);
			
			// demande de sauvegarde
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"save");
			sprintf((char*)temp, "%s", (char*)ptr);
			http_Requete.argument[2] = atoi((char*)temp);
			if(http_Requete.argument[2] > 1)
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_SAVE_ERREUR);
				return FALSE;
			}
				
	
			// si variation
			if(http_Requete.argument[1] > 0)
			{
				// si sauvegarde
				if(http_Requete.argument[2])
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XB2%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[3], http_Requete.argument[1]);
				else
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XA2%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[3], http_Requete.argument[1]);
			}
			else
			{
				// si sauvegarde
				if(http_Requete.argument[2])				
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X92%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[3]);
				else
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X82%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[3]);
								
			}

		}		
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
	* commande ecriture d'un groupe
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "wGroupeDimmer"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de groupe
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		// valeur du timer
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[1] = atoi((char*)temp);	
					
		// valeur du groupe
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"dimmer");
		sprintf((char*)temp, "%s", ptr);
		if(!strcmp((char*)temp, "eeprom"))
		{
			// si variation
			if(http_Requete.argument[1] > 0)
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X3F%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1]);
			else
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X1F%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
			
		}
		else
		{
			// sauvegarde la valeur
			sprintf((char*)temp, "%s", (char*)ptr);
			http_Requete.argument[3] = atoi((char*)temp);
			
			// demande de sauvegarde
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"save");
			sprintf((char*)temp, "%s", (char*)ptr);
			http_Requete.argument[2] = atoi((char*)temp);
			if(http_Requete.argument[2] > 1)
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_SAVE_ERREUR);
				return FALSE;
			}
				
		

			
			if(http_Requete.argument[3] > 100)
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_VALEUR_ERREUR);
				return FALSE;
			}	
			// si variation
			if(http_Requete.argument[1] > 0)
			{
				// si sauvegarde
				if(http_Requete.argument[2])
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X2F%02X%02X%02X01P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[3], http_Requete.argument[1]);
				else
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X2F%02X%02X%02X00P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[3], http_Requete.argument[1]);
			}
			else
			{
				// si sauvegarde
				if(http_Requete.argument[2])				
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X0F%02X%02X01P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[3]);
				else
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X0F%02X%02X00P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[3]);
								
			}

		}		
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
	* commande incrément/décrément d'un groupe
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "wGroupeInc" ) || !strcmp((char*)http_Requete.cmd, "wGroupeDec"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", (char*)ptr);		
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		// valeur du canal
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"valeur");
		http_Requete.argument[1] = atoi((char*)ptr);

		if(http_Requete.argument[1] < 1)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_VALEUR_ERREUR);
			return FALSE;
		}		
		// valeur du timer
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
		sprintf((char*)temp, "%s", (char*)ptr);	
		http_Requete.argument[2] = atoi((char*)temp);
				
		// sauvegarde
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"save");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[3] = atoi((char*)temp);
		if(http_Requete.argument[3] > 1)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_SAVE_ERREUR);
			return FALSE;
		}
						
				

		if(!strcmp((char*)http_Requete.cmd, "wGroupeInc"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X84%02X%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2], http_Requete.argument[3]);		
		if(!strcmp((char*)http_Requete.cmd, "wGroupeDec"))
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X94%02X%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2], http_Requete.argument[3]);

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
	* commande lecture de canal
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rGroupeVal") || !strcmp((char*)http_Requete.cmd, "rGroupeDimmer"))
	{

		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de groupe
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", (char*)ptr);
		http_Requete.argument[0] = atoi((char*)temp);

	
		if(http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}

		if(!strcmp((char*)http_Requete.cmd, "rGroupeDimmer"))
			http_Requete.argument[0] += 32;
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X86%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		temp[0] = 0x00;	
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);
		sprintf((char*)http_Requete.reponse, "<groupe><valeur>%i</valeur></groupe>", temp[0]);
	
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;
	}
	/*********************************************************
	* commande activer variation rgb
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "wRgbVar"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"rgb");
		sprintf((char*)temp, "%s", ptr);
		if(!strcmp((char*)temp, "off"))
		{
			sprintf(http_Requete.trame, "S%02X%02X%02X%02X47%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
		}
		else
		{

			if(!strcmp((char*)temp, "rgb"))
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X07%02X", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);	
			if(!strcmp((char*)temp, "rg"))
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X17%02X", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
			if(!strcmp((char*)temp, "rb"))
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X27%02X", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
			if(!strcmp((char*)temp, "gb"))
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X37%02X", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
				
			// timer
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
			sprintf((char*)temp, "%s", ptr);
			http_Requete.argument[1] = atoi((char*)temp);

			sprintf((char*)http_Requete.trame, "%s%02XP", http_Requete.trame, http_Requete.argument[1]);
				

		}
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
	* commande lecture variation rgb activé ?
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rRgbVar"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XB7%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		temp[0] = 0x00;	
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);
		
		
		if(temp[0] == 1)
			sprintf(http_Requete.reponse, "<rgb><variation><type>rgb</type></variation></rgb>");		
		else if(temp[0] == 2)
			sprintf(http_Requete.reponse, "<rgb><variation><type>rg</type></variation></rgb>");
		else if(temp[0] == 3)
			sprintf(http_Requete.reponse, "<rgb><variation><type>rb</type></variation></rgb>");
		else if(temp[0] == 4)
			sprintf(http_Requete.reponse, "<rgb><variation><type>gb</type></variation></rgb>");
		else if(temp[0] == 0)
			sprintf(http_Requete.reponse, "<rgb><variation><type>off</type></variation></rgb>");
		else
			sprintf(http_Requete.reponse, "<rgb><variation><type> </type></variation></rgb>");
															
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;													
	}
	/*********************************************************
	* commande lecture timer rgb
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "rRgbTimer"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X97%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		temp[0] = 0x00;	
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);	
			
		sprintf(http_Requete.reponse, "<rgb><variation><timer>%i</timer></variation></rgb>", temp[0]);		
											
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;	
	}
	/*********************************************************
	* commande lecture timer rgb
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "wRgbTimer"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		// valeur du timer
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
		sprintf((char*)temp, "%s", ptr);	
		http_Requete.argument[1] = atoi((char*)temp);

		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XA7%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1]);

		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 0);
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);	
	
		return TRUE;
	}
	/*********************************************************
	* commande ecriture offset rgb
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "wRgbOffset"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		// couleur
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"couleur");
		sprintf((char*)temp, "%s", ptr);
		if(!strcmp((char*)temp, "rouge"))
			i = 1;
		else if(!strcmp((char*)temp, "vert"))
			i = 2;			
		else if(!strcmp((char*)temp, "bleu"))
			i = 3;
		else	
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_COULEUR_ERREUR);
			return FALSE;
		}
		
		// max-min
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"offset");
		sprintf((char*)temp, "%s", ptr);
		if(!strcmp((char*)temp, "haut"))
			j = 1;
		else if(!strcmp((char*)temp, "bas"))
			j = 2;	
		else
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_OFFSET_ERREUR);
			return FALSE;
		}			
		// valeur
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"valeur");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[1] = atoi((char*)temp);
				
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X57%02X%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], i, j, http_Requete.argument[1]);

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
	* commande lecture offset rgb
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rRgbOffset"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X67%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		for(i=0 ; i<6 ; i++)temp[i] = 0x00;
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 6);
		
		
		// rouge
		sprintf(http_Requete.reponse, "<rgb><rouge><max>%i</max><min>%i</min></rouge>", temp[0], temp[1]);		
		// vert 
		sprintf(http_Requete.reponse, "%s<vert><max>%i</max><min>%i</min></vert>", http_Requete.reponse, temp[2], temp[3]);
		// bleu
		sprintf(http_Requete.reponse, "%s<bleu><max>%i</max><min>%i</min></bleu></rgb>", http_Requete.reponse, temp[4], temp[5]);
											
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);
		return TRUE;			
	}
	/*********************************************************
	* commande ecriture couleur RGB
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "wRgbCouleur"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		// groupe rouge
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"rouge");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[1] = atoi((char*)temp);
				
		// groupe vert
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"vert");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[2] = atoi((char*)temp);
		
		// groupe bleu
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"bleu");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[3] = atoi((char*)temp);

		// valeur du timer
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
		sprintf((char*)temp, "%s", ptr);	
		http_Requete.argument[4] = atoi((char*)temp);
			
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XD7%02X%02X%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2], http_Requete.argument[3], http_Requete.argument[4]);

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
	* commande ecriture couleur RGB
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "wRgbCouleurRandom"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		// valeur du timer
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
		sprintf((char*)temp, "%s", ptr);	
		http_Requete.argument[1] = atoi((char*)temp);
			
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X87%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1]);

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
	* commande lecture couleur rgb
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rRgbCouleur"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XC7%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		for(i=0 ; i<3 ; i++)temp[i] = 0x00;
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 3);

		// rouge
		sprintf(http_Requete.reponse, "<rgb><rouge><valeur>%i</valeur></rouge>", temp[0]);		
		// vert 
		sprintf(http_Requete.reponse, "%s<vert><valeur>%i</valeur></vert>", http_Requete.reponse, temp[1]);
		// bleu
		sprintf(http_Requete.reponse, "%s<bleu><valeur>%i</valeur></bleu></rgb>", http_Requete.reponse, temp[2]);
				
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);				
		return TRUE;
	}

	/*********************************************************
	* commande ecriture groupe RGB
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "wRgbGroupe"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}
		// groupe rouge
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"rouge");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[1] = atoi((char*)temp);
		if(http_Requete.argument[1] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_RGB_ERREUR);
			return FALSE;
		}
				
		// groupe vert
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"vert");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[2] = atoi((char*)temp);
		if(http_Requete.argument[2] > 32)
		{
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_RGB_ERREUR);
			return FALSE;
		}
				
		// groupe bleu
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"bleu");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[3] = atoi((char*)temp);
		if(http_Requete.argument[3] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_RGB_ERREUR);
			return FALSE;
		}
				
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XF7%02X%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1], http_Requete.argument[2], http_Requete.argument[3]);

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
	* commande lecture groupe RGB
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rRgbGroupe"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState((char*)http_Requete.reponse);
			return FALSE;
		}
		
		// groupe rgb
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 32)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GROUPE_ERREUR);
			return FALSE;
		}

		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XE7%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		for(i=0 ; i<3 ; i++) temp[i] = 0x00;
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 3);	
		
		// rouge
		sprintf(http_Requete.reponse, "<rgb><rouge><groupe>%i</groupe></rouge>", temp[0]);		
		// vert 
		sprintf(http_Requete.reponse, "%s<vert><groupe>%i</groupe></vert>", http_Requete.reponse, temp[1]);
		// bleu
		sprintf(http_Requete.reponse, "%s<bleu><groupe>%i</groupe></bleu></rgb>", http_Requete.reponse, temp[2]);

		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);					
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
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X1ET%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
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
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X0ET%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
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
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X2E%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
		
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
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X6EP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
		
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
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X7EP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
		
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)http_Requete.reponse, 0);	
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);			
		return TRUE;
	}			
	else 
	{
		sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CMD_ERREUR);
		return FALSE;
	}
	return FALSE;	
		
}

