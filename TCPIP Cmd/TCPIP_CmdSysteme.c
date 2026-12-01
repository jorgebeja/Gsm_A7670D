
#include "Main.h"

/*********************************************************************
*
*	traitement des requetes pour les commandes d'entrée
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_Systeme()
{
	BYTE 	*ptr;
	
	int				i, j;

	unsigned char	temp[64], temp2[64];

	for(j=0 ; j<strlen(http_Requete.reponse) ; j++)
		http_Requete.reponse[j] = 0x00;	
		
	// si la code de validation n'est pas correct
	if(!http_Requete.ciredKey)
	{
		sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_SECURITE_KEY_ERREUR);
		return FALSE;
	}
	
	
		
	// recupere la commande de sortie
	ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmd");
	sprintf((char*)http_Requete.cmd, (char*)ptr);
	
	/*********************************************************
	* commande envois d'une trame
	*********************************************************/
	if(!strcmp((char*)http_Requete.cmd, "trame"))
	{
		// reseaux cired désactivée
		if(I2C_Etat == I2C_STATE_OFF)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_STATE_OFF);
			return FALSE;
		}
	
		// nombre de lecture
		j = 0;
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"rNum");
		j = atoi((char*)ptr);
		if(j > 8) j = 0;
		
		// nombre de lecture à faire
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"trame");		
		sprintf((char*)http_Requete.trame, (char*)ptr);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)temp, j);
		
		temp2[0] = 0;
		if(j > 0)
			sprintf((char*)http_Requete.reponse, "<lecture>");
		for(i=0 ; i<j ; i++)
			sprintf((char*)http_Requete.reponse, "%s<data>%02X</data>", http_Requete.reponse, temp[i]);
		if(j > 0)	
			sprintf((char*)http_Requete.reponse, "%s</lecture>", (char*)http_Requete.reponse);	
			
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		
	}

	/*********************************************************
	* tester une adresse
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "adrTest"))
	{
		// reseaux cired désactivée
		if(I2C_Etat == I2C_STATE_OFF)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i<reponse>", CODE_I2C_STATE_OFF);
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
		if(http_Requete.adrl == 0xEF)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ADRL_ERREUR);
			return FALSE;
		}
		sprintf((char*)http_Requete.trame, "S%02X%02XP", http_Requete.adrh, http_Requete.adrl);
		http_Requete.reponseEtat = I2C_Master_Send((char*)http_Requete.trame, (char*)temp, 0);
		
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRL);
		if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_I2C_ACK_ADRH);
	}								
	/*********************************************************
	* droits ecriture/lecture on/off
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "wDroitsEcriture"))
	{
		// numéro de relais	
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"etat");
		j = atoi((char*)ptr);
		if(j == 1 || j == 2 || j == 0)
		{
			adminConfig.droitsEcriture = j;
		}
		if(j == 2)
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"temps");
			adminConfig.droitsEcritureTimeout = atoi((char*)ptr);			
		}
		config_Write_Droits();

		sprintf((char*)http_Requete.reponse, "<droits>");			
		sprintf((char*)http_Requete.reponse, "%s<ecriture>%i</ecriture>", (char*)http_Requete.reponse, adminConfig.droitsEcriture);
		sprintf((char*)http_Requete.reponse, "%s<ecritureTO>%i</ecritureTO>", (char*)http_Requete.reponse, adminConfig.droitsEcritureTimeout);			
		sprintf((char*)http_Requete.reponse, "%s</droits><reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);


	
	}
	/*********************************************************
	* droits ecriture/lecture on/off
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "reboot"))
	{
		mainReboot = TRUE;
		mainRebootTimer = 0;
		sprintf((char*)http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
	
	}
	/*********************************************************
	* droits ecriture/lecture on/off
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "wDroitsLecture"))
	{
		// numéro de relais	
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"etat");
		j = atoi((char*)ptr);
		if(j == 1 || j == 0)
		{
			adminConfig.droitsLecture = j;
		}
		config_Write_Droits();

		sprintf((char*)http_Requete.reponse, "<droits>");			
		sprintf((char*)http_Requete.reponse, "%s<lecture>%i</lecture>", (char*)http_Requete.reponse, adminConfig.droitsLecture);		
		sprintf((char*)http_Requete.reponse, "%s</droits><reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);

		
	}
	/*********************************************************
	* lecture objet connecté
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "rObjet"))
	{
		// numéro de relais	
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"ptr");
		j = atoi((char*)ptr) -  1;
		if(j < 0 && j >= TCPIP_CLIENT_NUM)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_OC_NUM);
			return FALSE;
		}
		
		if(tcpipClient[j].type != OBJET_RIEN)
		{
			sprintf((char*)http_Requete.reponse, "<objet>");			
			sprintf((char*)http_Requete.reponse, "%s<nom>%s</nom>", (char*)http_Requete.reponse, tcpipClient[j].nom);
			sprintf((char*)http_Requete.reponse, "%s<url>%s</url>", (char*)http_Requete.reponse, tcpipClient[j].serverName);	
			sprintf((char*)http_Requete.reponse, "%s<port>%i</port>", (char*)http_Requete.reponse,  tcpipClient[j].port);
			if(!strcmp(tcpipClient[j].login, ""))
				sprintf((char*)http_Requete.reponse, "%s<login> </login>", (char*)http_Requete.reponse);	
			else
				sprintf((char*)http_Requete.reponse, "%s<login>%s</login>", (char*)http_Requete.reponse, tcpipClient[j].login);	
			if(!strcmp(tcpipClient[j].password, ""))
				sprintf((char*)http_Requete.reponse, "%s<password> </password>", (char*)http_Requete.reponse);	
			else				
				sprintf((char*)http_Requete.reponse, "%s<password>%s</password>", (char*)http_Requete.reponse,  tcpipClient[j].password);			
			sprintf((char*)http_Requete.reponse, "%s<type>%i</type>", (char*)http_Requete.reponse,  tcpipClient[j].type);
			if(tcpipClient[j].type == OBJET_CIRED_GATEWAY_ENOCEAN)
				sprintf((char*)http_Requete.reponse, "%s<typeNom>OBJET_CIRED_GATEWAY_ENOCEAN</typeNom>", (char*)http_Requete.reponse);		
			if(tcpipClient[j].type == OBJET_CIRED_GATEWAY_GSM)
				sprintf((char*)http_Requete.reponse, "%s<typeNom>OBJET_CIRED_GATEWAY_GSM</typeNom>", (char*)http_Requete.reponse);			
			if(tcpipClient[j].type == OBJET_CIRED_SERVEUR)		
				sprintf((char*)http_Requete.reponse, "%s<typeNom>OBJET_CIRED_GATEWAY_SERVEUR</typeNom>", (char*)http_Requete.reponse);
			if(tcpipClient[j].type == OBJET_WATTLET_WEB)				
				sprintf((char*)http_Requete.reponse, "%s<typeNom>OBJET_WATTLET_WEB</typeNom>", (char*)http_Requete.reponse);							
			sprintf((char*)http_Requete.reponse, "%s</objet><reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
					
		}
		
	}
	/*********************************************************
	* ecriture objet connecté
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "wObjet"))
	{
		// numéro de relais	
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"ptr");
		j = atoi((char*)ptr) -  1;
		if(j < 0 && j >= TCPIP_CLIENT_NUM)
		{
			sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_OC_NUM);
			return FALSE;
		}
	
		// nom
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"nom");
		sprintf((char*)tcpipClient[j].nom, "%s", ptr);	
		// serverName
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"url");
		sprintf((char*)tcpipClient[j].serverName, "%s", ptr);
		// port
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"port");
		tcpipClient[j].port = atoi((char*)ptr);
		// type
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"objType");
		tcpipClient[j].type = atoi((char*)ptr);										
		
		// login
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"login");
		if(strcmp((char*)ptr, ""))
			sprintf((char*)tcpipClient[j].login, "%s", ptr);
		else
			tcpipClient[j].login[0] =  0x00;
					
		// password
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"password");
		if(strcmp((char*)ptr, ""))
			sprintf((char*)tcpipClient[j].password, "%s", ptr);
		else
			tcpipClient[j].password[0] =  0x00;
						
		// sauvegarde
		config_Write_tcpipClient(j);
		
		sprintf(http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
		
	}					
	else
	{
		sprintf((char*)http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CMD_ERREUR);
		return FALSE;
	}
	return TRUE;		
		
	
}

