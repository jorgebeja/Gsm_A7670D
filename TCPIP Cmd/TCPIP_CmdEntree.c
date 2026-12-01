
#include "Main.h"

/*********************************************************************
*		Variables
*********************************************************************/
unsigned  char	ReponseEntree[64]; 

int	Entree_i, Entree_j;

/*********************************************************************
*
*	traitement des requetes pour les commandes d'entrée
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_Entree()
{
	BYTE 	*ptr;
	
	int		i = 0, j = 0, k = 0, l = 0;
	unsigned char	temp[64];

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
	if(http_Requete.adrl > 0xDF)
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
		
		for(i=0 ; i<4 ; i++)
		{
			if(temp[i] - '0' < 0 || temp[i] - '0' > 9)
	        {
	        	sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_PW);
	        	return TRUE;
	        }
		}
 
	    sprintf(http_Requete.trame, "S%02X%02X%02X%02XBE%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, (temp[0] - '0') * 0x10 + temp[1] - '0', (temp[2] - '0') * 0x10 + temp[3] - '0');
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
		
		sprintf(http_Requete.trame, "S%02X%02X%02X%02X7AT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 2);
	
		sprintf((char*)http_Requete.reponse, "<pw>%02X%02X</pw>", (char)ReponseEntree[0], (char)ReponseEntree[1]);
	
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);
		return TRUE;							
	}
		
	/*********************************************************
	* commande ecriture flag
	*********************************************************/
	if(!strcmp((char*)http_Requete.cmd, "wFlag"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de relais
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"flag");
		sprintf((char*)temp, "%s", ptr);
		if(!strcmp((char*)temp, "tous"))
		{
			// etat de relais
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"etat");
			sprintf((char*)temp, "%s", ptr);
			if(!strcmp((char*)temp, "0"))
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X2AP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
			else if(!strcmp((char*)temp, "1"))
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X3AP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
			else
			{
				sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ETAT_ERREUR);
				return FALSE;
			}
			
		}
		else
		{
			sprintf((char*)temp, "%s", ptr);
			http_Requete.argument[0] = atoi((char*)temp);
			if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 16)
			{
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_FLAG_ERREUR);
				return FALSE;
			}
			// timer
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
			sprintf((char*)temp, "%s", ptr);
			http_Requete.argument[2] = atoi((char*)temp);
							
			if(http_Requete.argument[0] == 16 && http_Requete.argument[2] == 0x00)http_Requete.argument[0] = 0;
					
			// etat de flag
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"etat");
			sprintf((char*)temp, "%s", ptr);
			http_Requete.argument[1] = atoi((char*)temp);
			if(http_Requete.argument[1] == 0)
				sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%XCP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
			else if(http_Requete.argument[1] == 1)
			{
	
				if(http_Requete.argument[2] != 0x00)
					sprintf(http_Requete.trame, "S%02X%02X%02X%02X6A%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.argument[2]);
				else				
					sprintf(http_Requete.trame, "S%02X%02X%02X%02X%XBP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
			}
			else if(http_Requete.argument[1] == 2)
			{	
				sprintf(http_Requete.trame, "S%02X%02X%02X%02X%X8P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);				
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
	* commande ecriture nom d'un flag
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "wFlagNom") || !strcmp((char*)http_Requete.cmd, "wFlagExNom"))	
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de flag
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"flag");
		j = atoi((char*)ptr) - 1;
		if(j+1 < 1 || j+1 > 16)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_FLAG_ERREUR);
			return FALSE;
		}
		// nom
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"nom");
		sprintf((char*)temp, "%s", ptr);
		
		if(!strcmp((char*)http_Requete.cmd, "wFlagNom"))
			k = 0x10;
		if(!strcmp((char*)http_Requete.cmd, "wFlagExNom"))
			k = 0x20;	
					
		for(i=0 ; i<32 ; i++)
		{
			
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XDE%02X%02X%02XP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, j+k, i, temp[i]);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, NULL, 0);
			
		}
		
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);
		return TRUE;
	
	}
	/*********************************************************
	* commande lecture nom d'un flag
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rFlagNom") || !strcmp((char*)http_Requete.cmd, "rFlagExNom"))	
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de flag
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"flag");
		j = atoi((char*)ptr) - 1;
		if(j+1 < 1 || j+1 > 16)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_FLAG_ERREUR);
			return FALSE;
		}
		
		if(!strcmp((char*)http_Requete.cmd, "rFlagNom"))
			l = 0x10;
		if(!strcmp((char*)http_Requete.cmd, "rFlagExNom"))
			l = 0x20;	
			
		if(!strcmp((char*)http_Requete.cmd, "rFlagNom"))
			sprintf((char*)temp, "<flag>");
		if(!strcmp((char*)http_Requete.cmd, "rFlagExNom"))
			sprintf((char*)temp, "<flagEx>");
						
		sprintf((char*)http_Requete.reponse, "%s<nom>", temp);			
		k = 0;
		for(i=0 ; i<32 ; i++)
		{
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XEE%02X%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, j+l, i, http_Requete.adrh_inc);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame,(char*)ReponseEntree, 1);
			if(ReponseEntree[0] != 0x00) k++;
			if(ReponseEntree[0] == 0x00) break;			
			sprintf((char*)http_Requete.reponse, "%s%c", (char*)http_Requete.reponse, ReponseEntree[0]);
		}
		
		if(!strcmp((char*)http_Requete.cmd, "rFlagNom"))
			sprintf((char*)temp, "</flag>");
		if(!strcmp((char*)http_Requete.cmd, "rFlagExNom"))
			sprintf((char*)temp, "</flagEx>");
			
		if(k == 0)
			sprintf((char*)http_Requete.reponse, "%s </nom>%s", (char*)http_Requete.reponse, (char*)temp);
		else
			sprintf((char*)http_Requete.reponse, "%s</nom>%s", (char*)http_Requete.reponse, (char*)temp);
		
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;
	}		
	/*********************************************************
	* commande lecture info scenario
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "wDefilement"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		// defilement on ou off
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"defilement");
		sprintf((char*)temp, "%s", ptr);
		if(!strcmp((char*)temp, "on"))	
		{
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X9AP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, NULL, 0);
		}
		if(!strcmp((char*)temp, "off"))	
		{
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X8AP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, NULL, 0);
		}

		if(http_Requete.reponseEtat == I2C_OK)
		{
			if(ReponseEntree[0] == 0x55)
				ReponseEntree[3] = 1;
			if(ReponseEntree[0] == 0xAA)
				ReponseEntree[3] = 0;								
			sprintf((char*)http_Requete.reponse, "<defilement>%s</defilement>", temp);
		}
		else
			sprintf((char*)http_Requete.reponse, "<defilement> </defilement>");
		
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;
	}
	/*********************************************************
	* commande lecture nom scenario
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rSceNom"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		sprintf((char*)http_Requete.reponse, "<nom>");
		
		for(i=0 ; i<32 ; i++)
		{
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XCE%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, i, http_Requete.adrh_inc);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 1);
			
			if(isprint(ReponseEntree[0]) && ReponseEntree[0] != '<' && ReponseEntree[0] != '>')
			{
			
				sprintf((char*)http_Requete.reponse, "%s%c", (char*)http_Requete.reponse, ReponseEntree[0]);
			}	
		}
		sprintf((char*)http_Requete.reponse, "%s</nom>", (char*)http_Requete.reponse);
				
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;
	}	
	
	
	/*********************************************************
	* commande lecture info scenario
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rSceInfo"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// en fonction de la version
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X1ET%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, 5);		
		temp[2] = 0x00;
		
		// si type 18 (entre pieuvre)
		if(!strcmp((char*)temp, "18"))
		{
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X7ET%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 10);
			if(http_Requete.reponseEtat == I2C_OK)
			{
				sprintf((char*)http_Requete.reponse, "<scenario>");
				// presence scenario
				if(ReponseEntree[0] == 0x55)
					sprintf((char*)http_Requete.reponse, "%s<present>1</present>", (char*)http_Requete.reponse);
				else
					sprintf((char*)http_Requete.reponse, "%s<present>0</present>", (char*)http_Requete.reponse);
				// erreur scénario
				sprintf((char*)http_Requete.reponse, "%s<erreurScenario>", (char*)http_Requete.reponse);
				if(ReponseEntree[1] == 0x55)
					sprintf((char*)http_Requete.reponse, "%s<trig>1</trig>", (char*)http_Requete.reponse);
				else
					sprintf((char*)http_Requete.reponse, "%s<trig>0</trig>", (char*)http_Requete.reponse);
				sprintf((char*)http_Requete.reponse, "%s<ptr>%02X</ptr>", (char*)http_Requete.reponse, ReponseEntree[2]);					
				sprintf((char*)http_Requete.reponse, "%s</erreurScenario>", (char*)http_Requete.reponse);
						
				// warning scenario
				sprintf((char*)http_Requete.reponse, "%s<warningScenario>", (char*)http_Requete.reponse);
				if(ReponseEntree[3] == 0x55)
					sprintf((char*)http_Requete.reponse, "%s<trig>1</trig>", (char*)http_Requete.reponse);
				else
					sprintf((char*)http_Requete.reponse, "%s<trig>0</trig>", (char*)http_Requete.reponse);
				sprintf((char*)http_Requete.reponse, "%s<ptr>%02X</ptr>", (char*)http_Requete.reponse, ReponseEntree[4]);					
				sprintf((char*)http_Requete.reponse, "%s</warningScenario>", (char*)http_Requete.reponse);
								
				// erreur ack
				sprintf((char*)http_Requete.reponse, "%s<erreurAck>", (char*)http_Requete.reponse);
				if(ReponseEntree[5] == 0x55)
					sprintf((char*)http_Requete.reponse, "%s<trig>1</trig>", (char*)http_Requete.reponse);
				else
					sprintf((char*)http_Requete.reponse, "%s<trig>0</trig>", (char*)http_Requete.reponse);
				sprintf((char*)http_Requete.reponse, "%s<ptr>%02X</ptr>", (char*)http_Requete.reponse, ReponseEntree[6]);					
				sprintf((char*)http_Requete.reponse, "%s</erreurAck>", (char*)http_Requete.reponse);				
										
				sprintf((char*)http_Requete.reponse, "%s</scenario>", (char*)http_Requete.reponse);	
			}						
		}
		// si type 06 (entree 16F84)
		if(!strcmp((char*)temp, "06"))
		{
			sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X7ET%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
			http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 3);
						
			if(http_Requete.reponseEtat == I2C_OK)
			{
				if(ReponseEntree[0] == 0x55)
					ReponseEntree[3] = 1;
				if(ReponseEntree[0] == 0xAA)
					ReponseEntree[3] = 0;				
					
					
				i = (ReponseEntree[1] & 0x02) >> 1;	
				j = ReponseEntree[1] & 0x01;	
				
				sprintf((char*)http_Requete.reponse, "<scenario>");	
				sprintf((char*)http_Requete.reponse, "%s<present>%i</present>", (char*)http_Requete.reponse, ReponseEntree[3]);
				// erreur scénario
				sprintf((char*)http_Requete.reponse, "%s<erreurScenario>", (char*)http_Requete.reponse);
				sprintf((char*)http_Requete.reponse, "%s<trig>%i</trig>", (char*)http_Requete.reponse, j);
				sprintf((char*)http_Requete.reponse, "%s<ptr>%02X</ptr>", (char*)http_Requete.reponse, ReponseEntree[2]);									
				sprintf((char*)http_Requete.reponse, "%s</erreurScenario>", (char*)http_Requete.reponse);
	
				// warning scenario
				sprintf((char*)http_Requete.reponse, "%s<warningScenario>", (char*)http_Requete.reponse);
				sprintf((char*)http_Requete.reponse, "%s<trig> </trig>", (char*)http_Requete.reponse);
				sprintf((char*)http_Requete.reponse, "%s<ptr> </ptr>", (char*)http_Requete.reponse);					
				sprintf((char*)http_Requete.reponse, "%s</warningScenario>", (char*)http_Requete.reponse);			
				// erreur ack
				sprintf((char*)http_Requete.reponse, "%s<erreurAck>", (char*)http_Requete.reponse);
				sprintf((char*)http_Requete.reponse, "%s<trig>%i</trig>", (char*)http_Requete.reponse, i);
				sprintf((char*)http_Requete.reponse, "%s<ptr>%02X</ptr>", (char*)http_Requete.reponse, ReponseEntree[2]);									
				sprintf((char*)http_Requete.reponse, "%s</erreurAck>", (char*)http_Requete.reponse);
				
				sprintf((char*)http_Requete.reponse, "%s</scenario>", (char*)http_Requete.reponse);	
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
	
	/*********************************************************
	* commande lecture contenu scenario
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rSceContent"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"ptr");
		sprintf((char*)temp, "%s", ptr);
		i = atoi((char*)temp);
		if(i < 1 && i > 255)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_SCE_PTR_ERREUR);
			return FALSE;
		}
			
		sprintf((char*)http_Requete.reponse, "<scenario>");
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X01%02XT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, i, http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 1);
		sprintf((char*)http_Requete.reponse, "%s<data>%02X</data>", (char*)http_Requete.reponse, ReponseEntree[0]);

		sprintf((char*)http_Requete.reponse, "%s</scenario>", (char*)http_Requete.reponse);	
			
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;
	}
	/*********************************************************
	* commande lecture contenu scenario
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rSceTaille"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		
		sprintf((char*)http_Requete.reponse, "<scenario>");
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X01FFT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 1);
		sprintf((char*)http_Requete.reponse, "%s<taille>%02X</taille>", (char*)http_Requete.reponse, ReponseEntree[0]-2);

		sprintf((char*)http_Requete.reponse, "%s</scenario>", (char*)http_Requete.reponse);	
			
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;
	}
	/*********************************************************
	* commande lecture flag
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rFlag"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de relais
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"flag");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 16)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_FLAG_ERREUR);
			return FALSE;
		}
		if(http_Requete.argument[0] == 16)http_Requete.argument[0] = 0;
		
		sprintf(http_Requete.trame, "S%02X%02X%02X%02X%XDT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0], http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 1);
		j = ReponseEntree[0] & 0x00FF;	
		if(j == 0x55)
			sprintf((char*)http_Requete.reponse, "<flag><etat>1</etat></flag>");
		else if(j == 0xAA)
			sprintf((char*)http_Requete.reponse, "<flag><etat>0</etat></flag>");
		else
			sprintf((char*)http_Requete.reponse, "<flag><etat> </etat></flag>");
				
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;
	}
		
	/*********************************************************
	* commande ecriture flag exclusif
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "wFlagEx"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_WRITE))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		// numéro de relais
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"flag");
		sprintf((char*)temp, "%s", ptr);
		http_Requete.argument[0] = atoi((char*)temp);
		if(http_Requete.argument[0] < 1 || http_Requete.argument[0] > 8)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_FLAG_ERREUR);
			return FALSE;
		}
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X%X9P", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.argument[0]);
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
	* commande lecture flag exclusif
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rFlagEx"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X0AT%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 1);
		j = ReponseEntree[0] & 0x00FF;	
		if(j > 0 && j <= 8)
			sprintf((char*)http_Requete.reponse, "<flagEx><etat>%i</etat></flagEx>", j);
		else
			sprintf((char*)http_Requete.reponse, "<flagEx><etat> </etat></flagEx>");

		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;	
	}
	/*********************************************************
	* commande lecture etat boucle
	*********************************************************/
	else if(!strcmp((char*)http_Requete.cmd, "rBoucle"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XAET%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 1);	
		j = ReponseEntree[0] & 0x00FF;
		if(j == 0x55)
			sprintf((char*)http_Requete.reponse, "<boucle><etat>1</etat></boucle>");
		else if(j == 0xAA)
			sprintf((char*)http_Requete.reponse, "<boucle><etat>0</etat></boucle>");
		else
			sprintf((char*)http_Requete.reponse, "<boucle><etat> </etat></boucle>");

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
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 5);
			
		if(http_Requete.reponseEtat == I2C_OK)	
			sprintf(http_Requete.reponse, "<version>%c%c.%c.%c%c</version>", ReponseEntree[0], ReponseEntree[1], ReponseEntree[2], ReponseEntree[3], ReponseEntree[4]);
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
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseEntree, 3);	

		if(http_Requete.reponseEtat == I2C_OK)	
			sprintf((char*)http_Requete.reponse, "<progDate>%i/%i/%i</progDate>", ReponseEntree[0], ReponseEntree[1], ReponseEntree[2]);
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
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X3EP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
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
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02X6EP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL);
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
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, NULL, 0);
	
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

