
#include "Main.h"

unsigned  char	ReponseSortie[64]; 

/*********************************************************************
*
*	traitement des requetes pour les commandes de sortie
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_Sortie()
{
	BYTE 	*ptr;
	
	int		j;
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
		sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ADRH_ERREUR);
		return FALSE;
	}
		
	// adresse basse
	ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"adrl");
	sprintf((char*)temp, "%s", ptr);
	http_Requete.adrl = atoi((char*)temp);
	if(http_Requete.adrl < 0xF0)
	{
		sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ADRL_ERREUR);
		return FALSE;
	}
		
	// adresse haute incrémenté
	http_Requete.adrh_inc = http_Requete.adrh + 1;
			
	// recupere la commande de sortie
	ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmd");
	sprintf((char*)http_Requete.cmd, "%s",  ptr);

	/*********************************************************
	* commande ecriture code d'installation
	*********************************************************/
	if(!strcmp((char*)http_Requete.cmd, "wPassword"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		// code
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"pw");
		sprintf((char*)temp, "%s", ptr);
		
			
		sprintf(http_Requete.trame, "S%02X%02X%02X%02XAE%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, (temp[0] - '0') * 0x10 + temp[1] - '0', (temp[2] - '0') * 0x10 + temp[3] - '0');
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, NULL, 0);
	
	
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);
		return TRUE;							
	}
	/*********************************************************
	* commande lecture code d'installation
	*********************************************************/
	if(!strcmp((char*)http_Requete.cmd, "rPassword"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		// code
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"pw");
		sprintf((char*)temp, "%s", ptr);
		
		sprintf(http_Requete.trame, "S%02X%02X%02X%02X9ET%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 2);
	
		sprintf((char*)http_Requete.reponse, "<pw>%02X%02X</pw>", (char)temp[0], (char)temp[1]);
	
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);
		return TRUE;							
	}
		
	/*********************************************************
	* commande ecriture etat relais
	*********************************************************/	
	if(!strcmp((char*)http_Requete.cmd, "wRelais"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de relais	
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"relais");
		sprintf((char*)temp, "%s", ptr);
		if(!strcmp((char*)temp, "tous"))
		{

			// etat de relais
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"etat");
			sprintf((char*)temp, "%s", ptr);
			
			if(!strcmp((char*)temp, "cycle"))
			{
				// nombre d'impulsion						
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"impNbr");
				sprintf((char*)temp, "%s", ptr);
				http_Requete.argument[1] = atoi((char*)temp);
				if(http_Requete.argument[1] < 1 || http_Requete.argument[1] > 8)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_IMP_NBR_ERREUR);
					return FALSE;
				}
				// nombre de cycle
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cycleNbr");
				sprintf((char*)temp, "%s", ptr);
				http_Requete.argument[2] = atoi((char*)temp);
				if(http_Requete.argument[2] < 1 || http_Requete.argument[2] > 8)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CYCLE_NBR_ERREUR);
					return FALSE;
				}				
				// durée d'un impulsion
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"impTemps");
				sprintf((char*)temp, "%s", ptr);
				http_Requete.argument[3] = atoi((char*)temp);
				if(http_Requete.argument[3] < 1)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_TEMPS_ERREUR);
					return FALSE;
				}								
				// durée entre chaque cycle
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cycleTemps");
				sprintf((char*)temp, "%s", ptr);
				http_Requete.argument[4] = atoi((char*)temp);
				if(http_Requete.argument[4] < 1)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_TEMPS_ERREUR);
					return FALSE;
				}				
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X7E%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, 16*http_Requete.argument[1]+http_Requete.argument[2], http_Requete.argument[3], http_Requete.argument[4]);			
			}
			else if(!strcmp((char*)temp, "0"))
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X2EP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
			else if(!strcmp((char*)temp, "1"))
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X3EP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
			else
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ETAT_ERREUR);
				return FALSE;
			}
		}
		else
		{
			http_Requete.argument[0] = atoi((char*)temp);
			if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 12)
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_RELAIS_ERREUR);
				return FALSE;
			}
			
			// temps en milliseconde
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
			sprintf((char*)temp, "%s", ptr);
			http_Requete.argument[2] = atoi((char*)temp);
		
						
			// etat de relais
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"etat");
			sprintf((char*)temp, "%s", ptr);
			//
			if(!strcmp((char*)temp, "0") || !strcmp((char*)temp, "1") || !strcmp((char*)temp, "2"))
			{
				http_Requete.argument[1] = atoi((char*)temp);
				if(http_Requete.argument[1] != 0 && http_Requete.argument[1] != 1 && http_Requete.argument[1] != 2)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ETAT_ERREUR);
					return FALSE;
				}		
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%X%XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[1]);
			}
			if(!strcmp((char*)temp, "pulseRap") || !strcmp((char*)temp, "pulseLent") | !strcmp((char*)temp, "pulseMinute"))
			{
				// rapide
				if(!strcmp((char*)temp, "pulseRap") && http_Requete.argument[2] >= 1)
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%X9%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);

				if(!strcmp((char*)temp, "pulseLent") && http_Requete.argument[2] >= 1)
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%XA%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);

				if(!strcmp((char*)temp, "pulseMinute") && http_Requete.argument[2] >= 1)
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%XB%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);

				if(http_Requete.argument[2] < 1)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_TEMPS_ERREUR);
					return FALSE;
				}								
			}
			
			
			if(!strcmp((char*)temp, "pulseInvRap") || !strcmp((char*)temp, "pulseInvLent") || !strcmp((char*)temp, "pulseInvMinute"))
			{
				// rapide
				if(!strcmp((char*)temp, "pulseInvRap"))
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%X7%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);

				// lent
				if(!strcmp((char*)temp, "pulseInvLent"))
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%X8%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);

				// minute
				if(!strcmp((char*)temp, "pulseInvMinute"))
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%X6%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);				
		
				if(http_Requete.argument[2] < 1)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_TEMPS_ERREUR);
					return FALSE;
				}				
			}
			if(!strcmp((char*)temp, "cycle"))
			{
				// nombre d'impulsion						
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"impNbr");
				sprintf((char*)temp, "%s", ptr);
				http_Requete.argument[1] = atoi((char*)temp);
				if(http_Requete.argument[1] < 1 || http_Requete.argument[1] > 8)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_IMP_NBR_ERREUR);
					return FALSE;
				}
				// nombre de cycle
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cycleNbr");
				sprintf((char*)temp, "%s", ptr);
				http_Requete.argument[2] = atoi((char*)temp);
				if(http_Requete.argument[2] < 1 || http_Requete.argument[2] > 8)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CYCLE_NBR_ERREUR);
					return FALSE;
				}				
				// durée d'un impulsion
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"impTemps");
				sprintf((char*)temp, "%s", ptr);
				http_Requete.argument[3] = atoi((char*)temp);

				if(http_Requete.argument[3] < 1)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_TEMPS_ERREUR);
					return FALSE;
				}												
				// durée entre chaque cycle
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cycleTemps");
				sprintf((char*)temp, "%s", ptr);
				http_Requete.argument[4] = atoi((char*)temp);

				if(http_Requete.argument[4] < 1)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_TEMPS_ERREUR);
					return FALSE;
				}
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%XC%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], 16*http_Requete.argument[1]+http_Requete.argument[2], http_Requete.argument[3], http_Requete.argument[4]);
				
			}
						
			if(!strcmp((char*)temp, "clignRap") || !strcmp((char*)temp, "clignLent") || !strcmp((char*)temp, "clignMinute"))
			{
				// rapide
				if(!strcmp((char*)temp, "clignRap") && http_Requete.argument[2] >= 1)
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%X3%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);

				//  lent
				if(!strcmp((char*)temp, "clignLent") && http_Requete.argument[2] >= 1)
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%X4%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);

				// minute
				if(!strcmp((char*)temp, "clignMinute") && http_Requete.argument[2] >= 1)
					sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%X5%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);			

				if(http_Requete.argument[2] < 1)
				{
					sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_TEMPS_ERREUR);
					return FALSE;
				}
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
	* sauvegarde des relais
	*********************************************************/	
	else if(!strcmp((char*)http_Requete.cmd, "saveRelais"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X4EP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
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
	* commande lecture etat relais
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rRelais"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
					
		// numéro de relais
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"relais");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 12)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_RELAIS_ERREUR);
			return FALSE;
		}
		
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%XDT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);	
		
		j = temp[0] & 0x00FF;
		if(j == 0x55)
			sprintf((char*)http_Requete.reponse, "<relais><etat>1</etat></relais>");
		else if(j == 0xAA)
			sprintf((char*)http_Requete.reponse, "<relais><etat>0</etat></relais>");
		else
			sprintf((char*)http_Requete.reponse, "<relais><etat> </etat></relais>");
						
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;
	}
	/*********************************************************
	* commande lecture identifiant relais
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rRelaisId"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
			
		// numéro de relais
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"relais");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 12)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_RELAIS_ERREUR);
			return FALSE;
		}
	
		for(j=0 ; j<12 ; j++)
		{
			temp[0] = 0x00;
			
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X4F%02X%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], j, http_Requete.adrh_inc);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 1);	
			if(temp[0] < 0x21 || temp[0] > 0xA8)
				temp2[j] = 0x00;
			else
				temp2[j] = temp[0];			
		}	
		if(strlen((char*)temp2) == 0)
			sprintf((char*)http_Requete.reponse, "<relais><id> </id></relais>");	
		else
			sprintf((char*)http_Requete.reponse, "<relais><id>%s</id></relais>", temp2);	
					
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
	else if(!strcmp((char*)http_Requete.cmd, "version"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X1ET%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseSortie, 5);
			
		if(http_Requete.reponseEtat == I2C_OK)	
			sprintf(http_Requete.reponse, "<version>%c%c.%c.%c%c</version>", ReponseSortie[0], ReponseSortie[1], ReponseSortie[2], ReponseSortie[3], ReponseSortie[4]);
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
				
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X6FP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)http_Requete.reponse, 0);	
	
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);	
		return TRUE;			
		
	}
	/*********************************************************
	* commande format
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "format"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
				
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X0FP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)http_Requete.reponse, 0);	

		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);	
					
		return TRUE;	
	}
	/*********************************************************
	* changement adresse haute
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "adrhChange"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de relais
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"adrhN");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] != 0xF0 && http_Requete.argument[0] != 0xF2 && http_Requete.argument[0] != 0xF4 && http_Requete.argument[0] != 0xF6)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ADRH_ERREUR);
			return FALSE;
		}
		sprintf(http_Requete.trame, "S%02X%02X%02X%02X8E%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, NULL, 1);
	
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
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






	