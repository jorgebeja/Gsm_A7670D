/*****************************************************************************
*
* 	Nom du projet:       	Cired Gsm
* 	Nom du fichier:			GsmRtcc.c
*	Fichier dépendant:		GsmRtcc.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		5 novembre 2010
* 	Derniere modification:	
*
*****************************************************************************/

#include "Main.h"
#include "../A7670G_Config.h"

/*****************************************************************************
* 
*		Type		:	Traitement des notifications AT RTC
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	TRUE : notification recu et traité
*						FALSE: aucune notification recu
*                                
*****************************************************************************/
void Gsm_AT_RTCC_Notification(int CmdType)
{
	switch(CmdType)
	{
		// lecture RTCC
		case GSM_RESP_TYPE_RTCC_READ:
			Gsm_Notif_RTCC_Read();
		break;
		
		// ecriture sur la rtcc
		case GSM_RESP_TYPE_RTCC_WRITE :
			Gsm_Notif_RTCC_Write();
		break;
	}
}

/*****************************************************************************
* 
*		Type		:	Traitement Notification lecture date
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Notif_RTCC_Read()
{
	// test si la notification recu est bien celle d'un lecture de date
	Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, "\r\nOK\r\n");
	if(strstr(Uart_Buffer_Rx, "+CCLK:") && Gsm_Resp_Str)
	{
		// signal la bonne reception de la reponse AT
		Gsm_AT_Notif = TRUE;
		
		/*i = strlen(Uart_Buffer_Rx);
		j = 0;
		while(Uart_Buffer_Rx[j] != '"' && j < i)
		    j++;
		j++;
		k = l = 0;
		while(Uart_Buffer_Rx[j] != '"' && j < i)
		{
		    Temp[k] = Uart_Buffer_Rx[j];
		    k++;
		    j++;
		    if(k == 2)
		    {
			    // lecture année
			    if(l == 0)
				    Date.yr = atoi(Temp);
				// lecture mois
				if(l == 1)
				    Date.mth = atoi(Temp);
				// lecture jour
				if(l == 2)
				    Date.day = atoi(Temp);
				// lecture heure
				if(l == 3)
				    Date.hr = atoi(Temp);
				// lecture minute
				if(l == 4)
				    Date.min = atoi(Temp);
				// lecture seconde
				if(l == 5)
				    Date.sec = atoi(Temp);
				l++;
			    j++;
			    k = 0;
			}
		}
		
		Rtcc_SetWkDay();

		// test si la date lu est antérieur à celle de synchro
		if(Date.yr <= SYNC_YEAR)
		{
			Date.yr = SYNC_YEAR;
			Date.mth = SYNC_MONTH;
			Date.day = SYNC_DAY;
			Date.wkd = SYNC_WKDAY;
			Date.hr = 0;
			Date.min = 0;
			Date.sec = 0;
			
			Hilo_RTCC_Write = TRUE;
		}
		// fin de lecture de la date
		Hilo_RTCC_Read = FALSE;	
		

		    
		// date configurée
		RTCC_Date_Ok = TRUE;
		*/
		
		// si en mode config
		if(Gsm_Config_Type == GSM_CONFIG_GEN)
		    Gsm_Config_Ptr++;
	}
	Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, (char*)"ERROR:");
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
*		Type		:	Traitement Notification écriture date
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Notif_RTCC_Write()
{
/*	Temp = strstr(Hilo_Buffer_Notif, "\r\nOK\r\n\0");
	if(strcmp(Temp, "\r\nOK\r\n") == 0)				
	// test si la notification de date à bien été éffectué 
		Hilo_RTCC_Write = FALSE;	*/
}

