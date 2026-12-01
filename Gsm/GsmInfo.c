/*****************************************************************************
*
* 	Nom du projet:       	Cired Gsm
* 	Nom du fichier:			GsmInfo.c
*	Fichier dépendant:		GsmInfo.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		16 novembre 2010
* 	Derniere modification:	
*
*****************************************************************************/

#include "Main.h"
#include "../A7670G_Config.h"

/*****************************************************************************
* 
*		Type		:	Traitement des notifications AT information
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_AT_Info_Notification(int CmdType)
{
	switch(CmdType)
	{
		case GSM_RESP_TYPE_INFO_IMEI :
			Gsm_AT_Imei_Notification();
		break;
		
		case GSM_RESP_TYPE_INFO_VERSION_ID:
		    Gsm_AT_Version_Id_Notification();
		break;
	
	}
}

/*****************************************************************************
* 
*		Type		:	Traitement des notifications AT imei
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_AT_Imei_Notification()
{
    int i, j;
    if(strstr((char*)Uart_Buffer_Rx, "\r\nOK\r\n"))
    {
        /* Extract first 15 consecutive digits, independent of AT echo. */
        j = 0;
        for(i=0; Uart_Buffer_Rx[i] != 0; i++)
        {
            if(Uart_Buffer_Rx[i] >= '0' && Uart_Buffer_Rx[i] <= '9')
            {
                if(j < 15) Gsm_Info_Imei[j++] = Uart_Buffer_Rx[i];
                if(j == 15) break;
            }
            else j = 0;
        }
        if(j == 15)
        {
            Gsm_AT_Notif = TRUE;
            Gsm_Config_Ptr++;
        }
    }
    if(strstr((char*)Uart_Buffer_Rx, "ERROR"))
    {
        Gsm_AT_Notif = TRUE;
    }
}

/*****************************************************************************
* 
*		Type		:	Traitement des notifications AT Version id
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_AT_Version_Id_Notification()
{
	int i, j;
	Gsm_Resp_Str = strstr(Uart_Buffer_Rx, "\r\nOK\r\n");
	if(Gsm_Resp_Str)
	{
		// signal la bonne reception de la reponse AT
		Gsm_AT_Notif = TRUE;
				
		// on recupere le numéro imei
		j = 0;
		for(i=18 ; i<=40 ; i++)
		{
			Gsm_Info_Version[j] = Uart_Buffer_Rx[i];
			j++;
		}
		Gsm_Config_Ptr++;
	}
	Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, "ERROR:");
	if(Gsm_Resp_Str)
	{
		// en cas d'erreur, on place l'erreur dans le buffer de rapport
		strcpy(Gsm_Error_Raport_String, Uart_Buffer_Rx);
			
		// signal la bonne reception de la reponse AT
		Gsm_AT_Notif = TRUE;	
	}
}

/*****************************************************************************
* 
*		Type		:	Initialisation information du Gsm
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	BOOL	init information terminée
*                                
*****************************************************************************/
void Gsm_Info_Init()
{
	// si carte présente ?
	if(!A7670G_SIM_ABSENT)
	{
		if(Gsm_Config_Ptr == 0)
			Gsm_AT_Envois("AT+CGSN", GSM_RESP_TYPE_INFO_IMEI);

		if(Gsm_Config_Ptr == 1)
			Gsm_AT_Envois("AT+GMR", GSM_RESP_TYPE_INFO_VERSION_ID);
								
		if(Gsm_Config_Ptr > 1)
		{
			Gsm_Config_Ptr = 0;
			Gsm_Config_Type = GSM_CONFIG_NULL;

		}
		
	}
}

