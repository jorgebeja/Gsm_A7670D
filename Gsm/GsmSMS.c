/*****************************************************************************
*
* 	Nom du projet:       	Cired Gsm
* 	Nom du fichier:			GsmSMS.c
*	Fichier dépendant:		GsmSMS.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		4 novembre 2010
* 	Derniere modification:	
*
*****************************************************************************/

#include "../Main.h"
#include "../A7670G_Config.h"

char	Gsm_SMS_Tx_Temp[255];

typedef struct
{
	char 	type[32];
	char 	sms[256];
	char	tel[AGENDA_TEL_SIZE];
	int 	index;
	
	char 	cmd[16];
	char	param[256];
	
	
	
}GSM_SMS_RX;
GSM_SMS_RX Gsm_SMS_Rx;

/*****************************************************************************
* 
*		Type		: Processus Gsm SMS
*
*		commentaire	: 
*		
*   	Entrée		: AUCUN
*		Sortie		: BOOL				
*                             
*****************************************************************************/
/* Une requete SMS reste reservee jusqu'a sa confirmation ou son abandon.
 * Pas de renvoi implicite si l'issue du dernier envoi est inconnue. */
static volatile BOOL Gsm_SMS_EnCours = FALSE;
static volatile BOOL Gsm_SMS_Timeout_Pending = FALSE;
static int Gsm_SMS_Direct_Index = -1;
static int Gsm_SMS_Alerte_Index = -1;
static volatile unsigned int Gsm_SMS_PauseSecondes = 0;
volatile unsigned int GSM_Debug_SMS_Confirmes = 0;
volatile unsigned int GSM_Debug_SMS_Incertains = 0;
/* 24/11/2026 - Diagnostic etapes envoi SMS */
volatile unsigned int GSM_Debug_SMS_Etape = 0;
volatile unsigned int GSM_Debug_SMS_Resultat = 0;


/* 24/11/2026 - Diagnostic SMS, lecture seule.
 * Acces aux variables static sans modifier l'automate SMS.
 */
void Gsm_SMS_LireDiagnostic(unsigned int *encours,
                            unsigned int *pause,
                            unsigned int *timeout)
{
    *encours = (unsigned int)(Gsm_SMS_EnCours ? 1 : 0);
    *pause = Gsm_SMS_PauseSecondes;
    *timeout = (unsigned int)(Gsm_SMS_Timeout_Pending ? 1 : 0);
}

/* Appele uniquement dans le contexte principal. 'confirme' signifie
 * +CMGS: suivi du OK final, et NON un simple echo du texte envoye. */
static void Gsm_SMS_Finaliser(BOOL confirme)
{
    int i;

    if(!Gsm_SMS_EnCours)
        return;

    if(Gsm_SMS_Direct_Index >= 0 &&
       Gsm_SMS_Direct_Index < GSM_SMS_FILE_SIZE)
    {
        i = Gsm_SMS_Direct_Index;
        Gsm_SMS_File[i].utilise = FALSE;
        memset(Gsm_SMS_File[i].telNum, 0, sizeof(Gsm_SMS_File[i].telNum));
        memset(Gsm_SMS_File[i].sms, 0, sizeof(Gsm_SMS_File[i].sms));
    }

    if(Gsm_SMS_Alerte_Index >= 0 &&
       Gsm_SMS_Alerte_Index < ALERTE_FILE_TAILLE)
    {
        /* 'send' sert ici a avancer la file, y compris en cas d'issue
         * inconnue. Sinon, le meme SMS d'alerte part en boucle. */
        AlerteFile[Gsm_SMS_Alerte_Index].send = TRUE;
    }

    if(confirme)
    	{
        GSM_Debug_SMS_Confirmes++;
        GSM_Debug_SMS_Etape = 1;
        }
    else
    {
        GSM_Debug_SMS_Incertains++;
        GSM_Debug_SMS_Etape = 2;
        /* Attendre 2 min apres un echec avant une autre tentative SMS.
         * Le PIC, l'I2C et HTTP continuent de fonctionner. */
        Gsm_SMS_PauseSecondes = 120;
    }

    Gsm_SMS_EnCours = FALSE;
    Gsm_SMS_Direct_Index = -1;
    Gsm_SMS_Alerte_Index = -1;
    Gsm_SMS_Send_Type = 0;
    Gsm_AT_SMS_Send = FALSE;
    Gsm_AT_SMS_Send_Valider = FALSE;
    Gsm_AT_SMS_Send_Timeout = 0;
}

/* Appele de l'interruption timer : aucun traitement long ici. */
void Gsm_SMS_Signaler_Timeout(void)
{
    if(Gsm_SMS_EnCours)
        Gsm_SMS_Timeout_Pending = TRUE;
}

/* Toujours appele depuis main(), meme si STA est bas ou si le modem
 * n'est plus initialise. La file ne doit jamais rester bloquee. */
void Gsm_SMS_Controle(void)
{
    if(Gsm_SMS_Timeout_Pending ||
       (Gsm_SMS_EnCours && !Gsm_AT_SMS_Send &&
        !Gsm_AT_SMS_Send_Valider && !Gsm_AT_Start))
    {
        Gsm_SMS_Timeout_Pending = FALSE;
        Gsm_AT_Start = FALSE;
        Gsm_AT_Notif = FALSE;
        Gsm_AT_TimeOut = 0;
        UART_Buffer_Flush();
        Gsm_SMS_Finaliser(FALSE);
    }
}

/* Base de temps 1 s. Ne jamais decrementer en boucle principale. */
void Gsm_SMS_Timer(void)
{
    if(Gsm_SMS_PauseSecondes > 0)
        Gsm_SMS_PauseSecondes--;
}

void Gsm_SMS_Process()
{
    /* File directe : une seule requete a la fois. */
    if(Gsm_SMS_File[Gsm_SMS_FilePtr].utilise)
    {
        if(!Gsm_SMS_EnCours && !Gsm_SMS_PauseSecondes &&
           !Gsm_AT_SMS_Send && !Gsm_AT_Start && !Gsm_AT_Notif &&
           Gsm_Info_Reseaux_Service && Gsm_Info_Reseaux_Signal > 0 &&
           !A7670G_SIM_ABSENT)
        {
            strcpy(Gsm_SMS_Tx, Gsm_SMS_File[Gsm_SMS_FilePtr].sms);
            Gsm_SMS_Send_Req(Gsm_SMS_File[Gsm_SMS_FilePtr].telNum,
                             GSM_SMS_SEND_TYPE_DIRECT);
        }
    }
    else
    {
        Gsm_SMS_FilePtr++;
        if(Gsm_SMS_FilePtr >= GSM_SMS_FILE_SIZE)
            Gsm_SMS_FilePtr = 0;
    }

    if(!Gsm_SMS_EnCours && !Gsm_AT_SMS_Send &&
       !Gsm_AT_Start && !Gsm_AT_Notif &&
       Gsm_Info_Reseaux_Service && Gsm_Info_Reseaux_Signal > 0 &&
       !A7670G_SIM_ABSENT)
    {
        if(Gsm_SMS_Req_Liste)
            Gsm_AT_Envois("AT+CMGL=\"ALL\"", GSM_RESP_TYPE_SMS_LIST);
        if(Gsm_SMS_Req_Del)
        {
            sprintf(Gsm_Buffer1, "AT+CMGD=%i", Gsm_SMS_Rx.index);
            Gsm_AT_Envois(Gsm_Buffer1, GSM_RESP_TYPE_SMS_DELETE);
        }
    }

    /* Corps du SMS, uniquement APRES le prompt du modem. */
    if(Gsm_SMS_EnCours && Gsm_AT_SMS_Send_Valider &&
       !Gsm_AT_Start && !Gsm_AT_Notif)
    {    
        if(Gsm_AT_Envois(Gsm_SMS_Tx_Temp, GSM_RESP_TYPE_SMS_SEND))
        
        
        {
	        GSM_Debug_SMS_Etape = 3;
            Gsm_AT_SMS_Send_Valider = FALSE;
         }
    }

    Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, "\r\n+CMTI: \"SM\",");
}

/*****************************************************************************
* 
*		Type		:	Traitement des notifications AT SMS
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	TRUE : notification recu et traité
*						FALSE: aucune notification recu
*                                
*****************************************************************************/
void Gsm_AT_SMS_Notification(int CmdType)
{
	switch(CmdType)
	{
		// notification SMS
		case GSM_RESP_TYPE_SMS_READ_NOTIF :
		    //Hilo_SMS_Read = TRUE;
		break;
		
		
		// config sms
		case GSM_RESP_TYPE_SMS_CONFIG :
			Gsm_Notif_SMS_Config();
		break;
		
		// lecture d'un sms non lu
		case GSM_RESP_TYPE_SMS_READ :
		//	Hilo_Notif_SMS_Read();
		break;
		
		// lecture de tous les sms non lu
		case GSM_RESP_TYPE_SMS_LIST :
			Gsm_Notif_SMS_List();
		break;
		
		// suppression d'un sms
		case GSM_RESP_TYPE_SMS_DELETE :
			Gsm_Notif_SMS_Delete();
		break;
				
		// notification d'un envois de sms		
		case GSM_RESP_TYPE_SMS_SEND_NOTIF :
		    Gsm_Notif_SMS_Send_Notif();
		break;
		
		// envois d'un sms
		case GSM_RESP_TYPE_SMS_SEND :
		    Gsm_Notif_SMS_Send();
		break;
	}
}
		
/*****************************************************************************
* 
*		Type		: Initialisation Gsm SMS
*
*		commentaire	: 
*		
*   	Entrée		: AUCUN
*		Sortie		: BOOL				
*                             
*****************************************************************************/
void Gsm_SMS_Init()
{
	if(!A7670G_SIM_ABSENT)
	{
		// on envois la commande AT de configuration des parametres MMS
		if(Gsm_Config_Ptr == 0)
			Gsm_AT_Envois("AT+CMGF=1", GSM_RESP_TYPE_SMS_CONFIG);
		if(Gsm_Config_Ptr == 1)
			Gsm_AT_Envois("AT+CPMS=\"SM\"", GSM_RESP_TYPE_SMS_CONFIG);		
		if(Gsm_Config_Ptr == 2)
			Gsm_AT_Envois("AT+CNMI=1,1,0,0,0", GSM_RESP_TYPE_SMS_CONFIG);
		if(Gsm_Config_Ptr == 3)
			Gsm_AT_Envois("AT+CMGD=1,4", GSM_RESP_TYPE_SMS_CONFIG);
									
		if(Gsm_Config_Ptr > 3)
		{
			Gsm_Config_Ptr = 0;
			Gsm_Config_Type = GSM_CONFIG_INFO;
		}
	}
}

/*****************************************************************************
* 
*		Type		: Requete d'envois d'un sms
*
*		commentaire	: 
*		
*   	Entrée		: telNum -> numéro de téléphone
*		Sortie		: Requete effectuée TRUE/FALSE			
*                             
*****************************************************************************/
BOOL Gsm_SMS_Send_Req(char *telNum, int type)
{
    if(Gsm_SMS_EnCours || Gsm_SMS_PauseSecondes ||
       Gsm_AT_SMS_Send_Valider || Gsm_AT_SMS_Send ||
       Gsm_AT_Start || Gsm_AT_Notif ||
       !Gsm_Info_Reseaux_Service || Gsm_Info_Reseaux_Signal <= 0)
        return FALSE;        

    if(strlen(telNum) >= AGENDA_TEL_SIZE)
        return FALSE;

    sprintf(Gsm_Buffer1, "AT+CMGS=\"%s\"\r\n", telNum);
    if(!Gsm_AT_Envois(Gsm_Buffer1, GSM_RESP_TYPE_SMS_SEND_NOTIF))
        return FALSE;

        GSM_Debug_SMS_Etape = 1;
        GSM_Debug_SMS_Resultat = 0;


    Gsm_SMS_Send_Type = type;
    Gsm_AT_SMS_Send = TRUE;
    Gsm_SMS_EnCours = TRUE;
    Gsm_SMS_Timeout_Pending = FALSE;
    Gsm_SMS_Direct_Index = -1;
    Gsm_SMS_Alerte_Index = -1;
    if(type == GSM_SMS_SEND_TYPE_DIRECT)
        Gsm_SMS_Direct_Index = Gsm_SMS_FilePtr;
    else if(type == GSM_SMS_SEND_TYPE_ALERTE)
        Gsm_SMS_Alerte_Index = AlerteFilePtr;

    return TRUE;
}
/*****************************************************************************
* 
*		Type		:	Traitement Notification envois d'un sms
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Notif_SMS_Send_Notif()
{
    int i;
    char *rx = (char*)Uart_Buffer_Rx;

    if(strstr(rx, "+CMS ERROR") || strstr(rx, "+CME ERROR") ||
       strstr(rx, "\r\nERROR\r\n"))
    {
        Gsm_AT_Notif = TRUE;
        Gsm_SMS_Finaliser(FALSE);
        return;
    }

    /* L'echo de AT+CMGS n'est PAS le prompt. Attendre '>'. */
    if(strchr(rx, '>') != NULL)
    {
      
      GSM_Debug_SMS_Etape = 2;
      
        Gsm_AT_Notif = TRUE;
        Gsm_AT_SMS_Send_Valider = TRUE;
        strncpy(Gsm_SMS_Tx_Temp, Gsm_SMS_Tx,
                sizeof(Gsm_SMS_Tx_Temp) - 3);
        Gsm_SMS_Tx_Temp[sizeof(Gsm_SMS_Tx_Temp) - 3] = '\0';
        i = strlen(Gsm_SMS_Tx_Temp);
        Gsm_SMS_Tx_Temp[i] = 0x1A;
        Gsm_SMS_Tx_Temp[i + 1] = 0x0D;
        Gsm_SMS_Tx_Temp[i + 2] = '\0';
    }
}
/*****************************************************************************
* 
*		Type		:	Traitement envois d'un sms
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Notif_SMS_Send()
{
    char *rx = (char*)Uart_Buffer_Rx;

    if(strstr(rx, "+CMS ERROR") || strstr(rx, "+CME ERROR") ||
       strstr(rx, "\r\nERROR\r\n"))
    {
        Gsm_AT_Notif = TRUE;
        Gsm_SMS_Finaliser(FALSE);
        return;
    }

    /* Confirmation reelle de l'acceptation du SMS par le modem.
     * Une copie du texte envoye dans RX ne signifie PAS succes. */
    if(strstr(rx, "+CMGS:") && strstr(rx, "\r\nOK\r\n"))
    {
        
        GSM_Debug_SMS_Etape = 4;
        
        Gsm_AT_Notif = TRUE;
        Gsm_SMS_Finaliser(TRUE);
    }
}
/*****************************************************************************
* 
*		Type		:	Traitement notification d'un SMS recu
*		
*		commentaire	:
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_SMS_Notif()
{

}

/*****************************************************************************
* 
*		Type		:	Traitement Notification configuration SMS
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Notif_SMS_Config()
{
	Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, "\r\nOK\r\n");
	if(Gsm_Resp_Str)
	{
		// signal la bonne reception de la reponse AT
		Gsm_AT_Notif = TRUE;
		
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
*		Type		:	Traitement Notification lecture d'un SMS
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Notif_SMS_Read()
{

}

/*****************************************************************************
* 
*		Type		:	Traitement Notification Listing de tous les sms
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Notif_SMS_List()
{
	int		i, j, k, l;

	// demande de listages de sms non lus
	//Hilo_SMS_List_UnRead = FALSE;	
	Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, "\r\nOK\r\n");
	if(strstr(Uart_Buffer_Rx, "+CMGL:") && Gsm_Resp_Str)
	{
		j = k = l = 0;

		for(i=23 ; i<strlen(Uart_Buffer_Rx) ; i++)
		{
					
			if(Uart_Buffer_Rx[i] == ',' || Uart_Buffer_Rx[i] == '\n')
			{
				Gsm_Buffer1[j++] = 0x00;
				if(k == 0)
					Gsm_SMS_Rx.index = atoi(Gsm_Buffer1);
				if(k == 1)
					strcpy(Gsm_SMS_Rx.type, Gsm_Buffer1);
				if(k == 2)
					strcpy(Gsm_SMS_Rx.tel, Gsm_Buffer1);
				if(k == 6)
					strcpy(Gsm_SMS_Rx.sms, Gsm_Buffer1);
				k++;
				
				j = 0;				
			}
			else
			{
				if(Uart_Buffer_Rx[i] != '"' && Uart_Buffer_Rx[i] != '\r')
					Gsm_Buffer1[j++] = Uart_Buffer_Rx[i];
			}
		}
		// on test si le numéro recu est dans l'agenda 
		for(i=0 ; i<AGENDA_NUM ; i++)
		{
			Agenda_Read_Num(i, Gsm_Buffer1);
			Nop();
			Nop();
			j = Agenda_Read_Actif(i);
			if(j == 1)
			{
				Agenda_Read_Num(i, Gsm_Buffer1);
				j = 0;
				// on test les 8 dernier numéro
				for(k=0 ; k<8 ; k++)
				{
					if(Gsm_Buffer1[strlen(Gsm_Buffer1)-k] == Gsm_SMS_Rx.tel[strlen(Gsm_SMS_Rx.tel)-k])
						j++;
				}
				// si le numéro est répertorié
				if(j == 8)
				{
					// traitement du sms recu
					j = 0; 
					k = 0;
					for(i=0 ; i<strlen(Gsm_SMS_Rx.sms) ; i++)
					{
						if(Gsm_SMS_Rx.sms[i] == '=' || Gsm_SMS_Rx.sms[i] == ';')
						{
							Gsm_Buffer1[j++] = 0;
							j = 0;
							if(Gsm_SMS_Rx.sms[i] == '=')
								strcpy(Gsm_SMS_Rx.cmd, Gsm_Buffer1);
							else
							{
								strcpy(Gsm_SMS_Rx.param, Gsm_Buffer1);
									


								// traitement de l'argument
								// mot de passe
								if(strcmp(Gsm_SMS_Rx.cmd, "pw") == 0)
								{
									if(!strcmp("", adminConfig.password))
										k = 1;
									else
									{
										if(!strcmp(Gsm_SMS_Rx.param, adminConfig.password))
											k = 1;
										else 
											k = 0;
									}
									if(k == 0)
									{
										sprintf(Gsm_Buffer1, "pw : %s\n\rERR", Gsm_SMS_Rx.param);			
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);	
										goto gsm_sms_list_end;								
									}
								}																
								// changement clé de cryptage 1, 2, 3, 4
								else if(!strcmp(Gsm_SMS_Rx.cmd, "wck0") && k == 1)
								{
									strcpy(ciredCtx.key[0], Gsm_SMS_Rx.param);
									config_Write_cKey(0);
									
									// preparation du sms à envoyer		
									sprintf(Gsm_Buffer1, "wck0 : %s\n\rOK", ciredCtx.key[0]);			
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);										
									goto gsm_sms_list_end;
								}	
								else if(!strcmp(Gsm_SMS_Rx.cmd, "wck1") && k == 1)
								{
									strcpy(ciredCtx.key[1], Gsm_SMS_Rx.param);
									config_Write_cKey(1);
									
									// preparation du sms à envoyer					
									sprintf(Gsm_Buffer1, "wck1 : %s\n\rOK", ciredCtx.key[1]);			
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);										
									goto gsm_sms_list_end;
								}
								else if(!strcmp(Gsm_SMS_Rx.cmd, "wck2") && k == 1)
								{
									strcpy(ciredCtx.key[2], Gsm_SMS_Rx.param);
									config_Write_cKey(2);

									// preparation du sms à envoyer					
									sprintf(Gsm_Buffer1, "wck2 : %s\n\rOK", ciredCtx.key[2]);			
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);	
									goto gsm_sms_list_end;
								}
								else if(!strcmp(Gsm_SMS_Rx.cmd, "wck3") && k == 1)
								{
									strcpy(ciredCtx.key[3], Gsm_SMS_Rx.param);
									config_Write_cKey(3);
									
									// preparation du sms à envoyer					
									sprintf(Gsm_Buffer1, "wck3 : %s\n\rOK", ciredCtx.key[3]);			
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);									
									goto gsm_sms_list_end;
								}
								// lecture clé de cryptage
								else if(!strcmp(Gsm_SMS_Rx.cmd, "rck") && k == 1)
								{
									j = atoi(Gsm_SMS_Rx.param);
									if(j < 0 || j > 3)
									{
										// preparation du sms à envoyer	
										sprintf(Gsm_Buffer1, "rck : %s\n\rERR", Gsm_SMS_Rx.param);
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);							
										goto gsm_sms_list_end;
									}
									
									// preparation du sms à envoyer	
									sprintf(Gsm_Buffer1, "rck%i = %s\n\rOK", j, ciredCtx.key[j]);
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);							
									goto gsm_sms_list_end;
								}								
								
								// changement mode de cryptage
								else if(!strcmp(Gsm_SMS_Rx.cmd, "wcm") && k == 1)
								{
									j = atoi(Gsm_SMS_Rx.param);
									if(j != 0 && j != 1)
									{
										// preparation du sms à envoyer	
										sprintf(Gsm_Buffer1, "wcm : %s\n\rERR", Gsm_SMS_Rx.param);
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);							
										goto gsm_sms_list_end;
									}
									ciredCtx.mode = j;
									config_Write_cMode();
									
									// preparation du sms à envoyer					
									sprintf(Gsm_Buffer1, "wcm : %i\n\rOK", ciredCtx.mode);			
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);
									
									goto gsm_sms_list_end;									
								}	
								
								// changement des droits d'écriture d'administration
								else if(!strcmp(Gsm_SMS_Rx.cmd, "wadw") && k == 1)
								{
									j = 0;
									if(!strcmp(Gsm_SMS_Rx.param, "off")|| !strcmp(Gsm_SMS_Rx.param, "on"))
										j = 1;
									i = atoi(Gsm_SMS_Rx.param);
									if(i > 0 && i < 65536)
										j = 1;		
									if(j == 0)
									{
										// preparation du sms à envoyer	
										sprintf(Gsm_Buffer1, "wadw : %s\n\rERR", Gsm_SMS_Rx.param);
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);							
										goto gsm_sms_list_end;
									}
									
									if(!strcmp(Gsm_SMS_Rx.param, "off"))
										adminConfig.droitsEcriture = ADMIN_DROITS_OFF;
									else if(!strcmp(Gsm_SMS_Rx.param, "on"))
										adminConfig.droitsEcriture = ADMIN_DROITS_ON;
									else
									{								
										adminConfig.droitsEcritureTimeout = atoi(Gsm_SMS_Rx.param);
										adminConfig.droitsEcriture = ADMIN_DROITS_TIMEOUT;
									}		
									// preparation du sms à envoyer
									sprintf(Gsm_Buffer1, "wadw : %s\n\rOK", Gsm_SMS_Rx.param);			
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);	
									// sauvegarde sur eeprom
									config_Write_Droits();
											
									goto gsm_sms_list_end;									
								}
								// lecture des droits d'écriture d'administration
								else if(!strcmp(Gsm_SMS_Rx.cmd, "radw") && k == 1)
								{
									j = 0;
									if(!strcmp(Gsm_SMS_Rx.param, "?"))
										j = 1;
				
									if(j == 0)
									{
										// preparation du sms à envoyer	
										sprintf(Gsm_Buffer1, "radw : %s\n\rERR", Gsm_SMS_Rx.param);
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);							
										goto gsm_sms_list_end;
									}
									
									if(adminConfig.droitsEcriture == ADMIN_DROITS_OFF)
										sprintf(Gsm_Buffer1, "radw = off\n\rOK");
									else if(adminConfig.droitsEcriture == ADMIN_DROITS_ON)
										sprintf(Gsm_Buffer1, "radw = on\rOK");
									else if(adminConfig.droitsEcriture == ADMIN_DROITS_TIMEOUT)
										sprintf(Gsm_Buffer1, "radw = %i\rOK", adminConfig.droitsEcritureTimeout);		
									// preparation du sms à envoyer	
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);						
									goto gsm_sms_list_end;									
								}
								
								// changement des droits de lecture d'administration
								else if(!strcmp(Gsm_SMS_Rx.cmd, "wadr") && k == 1)
								{
									j = 0;
									if(!strcmp(Gsm_SMS_Rx.param, "off") || !strcmp(Gsm_SMS_Rx.param, "on"))
										j = 1;	
									if(j == 0)
									{
										// preparation du sms à envoyer	
										sprintf(Gsm_Buffer1, "wadr : %s\n\rERR", Gsm_SMS_Rx.param);
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);							
										goto gsm_sms_list_end;
									}
									
									if(!strcmp(Gsm_SMS_Rx.param, "off"))
										adminConfig.droitsLecture = FALSE;
									else if(!strcmp(Gsm_SMS_Rx.param, "on"))
										adminConfig.droitsLecture = TRUE;
																			
									// preparation du sms à envoyer
									sprintf(Gsm_Buffer1, "wadr : %s\n\rOK", Gsm_SMS_Rx.param);			
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);
									
									// sauvegarde sur eeprom
									config_Write_Droits();						
									goto gsm_sms_list_end;									
								}
								// lecture des droits de lecture d'administration
								else if(!strcmp(Gsm_SMS_Rx.cmd, "radr") && k == 1)
								{
									j = 0;
									if(!strcmp(Gsm_SMS_Rx.param, "?"))
										j = 1;
					
									if(j == 0)
									{
										// preparation du sms à envoyer	
										sprintf(Gsm_Buffer1, "radr : %s\n\rERR", Gsm_SMS_Rx.param);
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);							
										goto gsm_sms_list_end;
									}
									
									if(adminConfig.droitsLecture)
										sprintf(Gsm_Buffer1, "radr = on\n\rOK");
									else
										strcpy(Gsm_Buffer1, "radr = off\n\rOK");
									// preparation du sms à envoyer	
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);						
									goto gsm_sms_list_end;									
								}

								// changement des droits cired
								else if(!strcmp(Gsm_SMS_Rx.cmd, "wrc") && k == 1)
								{
									if(!strcmp(Gsm_SMS_Rx.param, "r"))
										I2C_Etat = I2C_STATE_READ;
									else if(!strcmp(Gsm_SMS_Rx.param, "w"))
										I2C_Etat = I2C_STATE_WRITE;
									else if(!strcmp(Gsm_SMS_Rx.param, "rw"))
										I2C_Etat = I2C_STATE_READ_WRITE;
									else if(!strcmp(Gsm_SMS_Rx.param, "off"))
										I2C_Etat = I2C_STATE_OFF;	
									else
									{
										sprintf(Gsm_Buffer1, "wrc : %s\n\rERR", Gsm_SMS_Rx.param);
			
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);						
										goto gsm_sms_list_end;	
									}																			
									// sauvegarde sur eeprom
									config_Write_reseauxCired();
									
									// preparation du sms à envoyer
									sprintf(Gsm_Buffer1, "wrc : %s\n\rOK", Gsm_SMS_Rx.param);			
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);						
									goto gsm_sms_list_end;									
								}
								// lecture des droits cired
								else if(!strcmp(Gsm_SMS_Rx.cmd, "rrc") && k == 1)
								{
									j = 0;
									if(!strcmp(Gsm_SMS_Rx.param, "?"))
										j = 1;
										
									if(j == 0)
									{
										// preparation du sms à envoyer	
										sprintf(Gsm_Buffer1, "rrc : %s\n\rERR", Gsm_SMS_Rx.param);
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);							
										goto gsm_sms_list_end;
									}				
									if(I2C_Etat == I2C_STATE_READ)
										strcpy(Gsm_Buffer1, "rrc = r\n\rOK");	
									else if(I2C_Etat == I2C_STATE_WRITE)
										strcpy(Gsm_Buffer1, "rrc = w\n\rOK");	
									else if(I2C_Etat == I2C_STATE_READ_WRITE)
										strcpy(Gsm_Buffer1, "rrc = rw\n\rOK");	
									else if(I2C_Etat == I2C_STATE_OFF)
										strcpy(Gsm_Buffer1, "rrc = off\n\rOK");
									else
									{
										sprintf(Gsm_Buffer1, "rrc : %s\n\rERR", Gsm_SMS_Rx.param);
			
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);						
										goto gsm_sms_list_end;	
									}
						
									// preparation du sms à envoyer		
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);						
									goto gsm_sms_list_end;									
								}
								// changement zone cired (adresse haute i2c) 1 = 0xF0, 2 = 0xF2 , 3 = 0xF4 , 4 = 0xF6
								else if(!strcmp(Gsm_SMS_Rx.cmd, "czone") && k == 1)
								{
									/* 02/12/2026 : valider AVANT de modifier l'adresse I2C active */
									l = (atoi(Gsm_SMS_Rx.param)-1)*2 + 0xF0;
									if(l != 0xF0 && l != 0xF2 && l != 0xF4 && l != 0xF6)
									{
										sprintf(Gsm_Buffer1, "czone : %s\n\rERR", Gsm_SMS_Rx.param);
			
										Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);						
										goto gsm_sms_list_end;											
									}
									I2C_AdrH = l;
									config_Write_I2CAdrH();
									
									// preparation du sms à envoyer		
									sprintf(Gsm_Buffer1, "czone : %s-%02X\n\rOK", Gsm_SMS_Rx.param, I2C_AdrH);			
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);										
									goto gsm_sms_list_end;
								}
								else
								{
									// preparation du sms à envoyer		
									sprintf(Gsm_Buffer1, "cmd : %s\n\rERR", Gsm_SMS_Rx.cmd);			
									Gsm_SMS_Prepare_File(Gsm_Buffer1, Gsm_SMS_Rx.tel);										
									goto gsm_sms_list_end;
								}
																																																

								Gsm_SMS_Rx.cmd[0] = 0x00;
								Gsm_SMS_Rx.param[0] = 0x00;																							
							}
						
						}
						else
						{
							if(Gsm_SMS_Rx.sms[i] != '=' && Gsm_SMS_Rx.sms[i] != ';')
								Gsm_Buffer1[j++] = Gsm_SMS_Rx.sms[i];
							if(j > 127)
							{
								// argument trop long, on ne traite pas
								goto gsm_sms_list_end;							
							}
						}
					}
					goto gsm_sms_list_end;
				}
			}			
		}
gsm_sms_list_end:
		// signal la bonne reception de la reponse AT
		Gsm_AT_Notif = TRUE;
		
		Gsm_SMS_Req_Liste = FALSE;
	
		Gsm_SMS_Req_Del = TRUE;
			
	}
	// si aucun message non lu
	if(strcmp(Gsm_Resp_Str, "\r\nOK\r\n") == 0)
	{
		// signal la bonne reception de la reponse AT
		Gsm_AT_Notif = TRUE;
		
	    Gsm_SMS_Req_Liste = FALSE;	
	}		    	
}

/*****************************************************************************
* 
*		Type		:	Traitement Notification Suppresion d'un sms
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Notif_SMS_Delete()
{
	Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, "\r\nOK\r\n");
	if(Gsm_Resp_Str)
	{
		// signal la bonne reception de la reponse AT
		Gsm_AT_Notif = TRUE;
		
		Gsm_SMS_Req_Del = FALSE;
	}
}

/*****************************************************************************
* 
*		Type		:	préparation d'un sms dans la file d'attente d'envois sms
*		
*		commentaire	:	
*
*		Entrée		:	sms -> sms à préparer, telnum -> numéro de téléphone
*		Sortie		:	emplacément configuré ou non
*                                
*****************************************************************************/
BOOL Gsm_SMS_Prepare_File(char* sms, char* telnum)
{
	int	i;
	
	// on choisis un emplacement libre
	for(i=0 ; i<GSM_SMS_FILE_SIZE ; i++)
	{
		if(!Gsm_SMS_File[i].utilise)
			break;
	}
	if(i >= GSM_SMS_FILE_SIZE)
		return FALSE;
	strncpy(Gsm_SMS_File[i].telNum, telnum, AGENDA_TEL_SIZE - 1);
	Gsm_SMS_File[i].telNum[AGENDA_TEL_SIZE - 1] = 0;
	strncpy(Gsm_SMS_File[i].sms, sms, ALERTE_SMS_SIZE - 1);
	Gsm_SMS_File[i].sms[ALERTE_SMS_SIZE - 1] = 0;							
	Gsm_SMS_File[i].utilise = TRUE;	
	
	return TRUE;
}

