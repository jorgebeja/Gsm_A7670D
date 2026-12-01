
#include "Main.h"

/*********************************************************************
*		Variables
*********************************************************************/
unsigned  char	ReponseGW[64]; 

/*********************************************************************
*
*	traitement des requetes pour les commandes gateway
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_GateWay()
{
	BYTE 	*ptr;
	
	int		i, j;
	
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
		sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ADRH_ERREUR);
		return FALSE;
	}
		
	// adresse basse
	ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"adrl");
	sprintf((char*)temp, "%s", ptr);
	http_Requete.adrl = atoi((char*)temp);
	if(http_Requete.adrl != 0xE1 && http_Requete.adrl != 0xE6)
	{
		sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_ADRL_ERREUR);
		return FALSE;
	}
		
	// adresse haute incrémenté
	http_Requete.adrh_inc = http_Requete.adrh + 1;
			
	// recupere la commande de sortie
	ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmd");
	sprintf(http_Requete.cmd, "%s",  ptr);

	/*********************************************************
	* commande mode de cryptage
	*********************************************************/
	if(!strcmp(http_Requete.cmd, "rCrypteMode"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
					
		sprintf(http_Requete.trame, "S%02X%02X%02X%02X10T%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);

		http_Requete.reponseEtat = I2C_Master_Send_Repeteur(http_Requete.trame, http_Requete.reponse, 1);	


		sprintf(http_Requete.reponse, "<cryptage><mode>%i</mode></cryptage>", http_Requete.reponse[0]);
			
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
				
		return TRUE;				
	}
	/*********************************************************
	* commande mode de cryptage
	*********************************************************/
	else if(!strcmp(http_Requete.cmd, "rCiredReseaux"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
					
		sprintf(http_Requete.trame, "S%02X%02X%02X%02XF1T%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);

		http_Requete.reponseEtat = I2C_Master_Send_Repeteur(http_Requete.trame, http_Requete.reponse, 1);	

		
		i = j = 0;		
		if(http_Requete.reponse[0] == I2C_STATE_READ_WRITE || http_Requete.reponse[0] == I2C_STATE_WRITE)
			i = 1;
		if(http_Requete.reponse[0] == I2C_STATE_READ_WRITE || http_Requete.reponse[0] == I2C_STATE_READ)
			j = 1;	
					
		sprintf(http_Requete.reponse, "<reseaux><ecriture>%i</ecriture><lecture>%i</lecture></reseaux>", i, j);				
		if(http_Requete.reponseEtat == I2C_OK)
			sprintf((char*)http_Requete.reponse, "%s<reponse>CIRED_OK</reponse>", (char*)http_Requete.reponse);
		else if(http_Requete.reponseEtat == I2C_ACK)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRL);
		else if(http_Requete.reponseEtat == I2C_ACK_ADRH)
			sprintf(http_Requete.reponse, "%s<reponse>CIRED_ERREUR_%i</reponse>", (char*)http_Requete.reponse, CODE_I2C_ACK_ADRH);	
		return TRUE;		
						
	}
	else if(!strcmp((char*)http_Requete.cmd, "version"))
	{
		// test si la command peu etre éxécutée
		if(!I2C_GetCmdState(I2C_CMD_READ))
		{
			I2C_GetI2CState(http_Requete.reponse);
			return FALSE;
		}
		
		sprintf((char*)http_Requete.trame, "S%02X%02X%02X%02XF4T%02XQP", http_Requete.adrh, http_Requete.adrl, I2C_AdrH, I2C_ADRL, http_Requete.adrh_inc);
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, (char*)ReponseGW, 5);
			
		if(http_Requete.reponseEtat == I2C_OK)	
			sprintf(http_Requete.reponse, "<version>%c%c.%c.%c%c</version>", ReponseGW[0], ReponseGW[1], ReponseGW[2], ReponseGW[3], ReponseGW[4]);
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
		http_Requete.reponseEtat = I2C_Master_Send_Repeteur((char*)http_Requete.trame, http_Requete.reponse, 0);	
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
		sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_CMD_ERREUR);
		return FALSE;
	}
	return FALSE;
}	

