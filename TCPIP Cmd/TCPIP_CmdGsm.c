/*****************************************************************************
 * Projet             : Cired GSM - passerelle PIC24 / A7670G
 * Materiel           : PIC24EP256GP206, CC-MCore-A7670G-LABE
 * Compilation        : MPLAB IDE 8.92 / MPLAB C30 3.31 (syntaxe C89)
 * Mise a jour        : 15/11/2026
 * Historique         :
 *   2010-2018 : version historique SIM900 (commentaires conserves au besoin).
 *   2026      : migration A7670G, AT+CPMUTEMP, operateur en texte,
 *               temporisations SMS 50/52 s, suppression reboot quotidien.
 *   15/11/26  : commande Web reboot manuel distincte, surveillance des
 *               reponses AT et de l'automate, compteurs de diagnostic,
 *               recuperation PEN automatique optionnelle et temporisee.
 * Note : la configuration stable 65 h conserve AUTO_RECOVERY=0 par defaut.
 *****************************************************************************/

#include "../Main.h"

/*********************************************************************
*	Variables
*********************************************************************/
int		CmdGsm_i, CmdGsm_j, CmdGsm_k;

volatile unsigned int GSM_Debug_HTTP_Entree = 0;
volatile unsigned int GSM_Debug_HTTP_KeyOK = 0;
volatile unsigned int GSM_Debug_HTTP_CmdSMS = 0;
volatile char GSM_Debug_HTTP_Commande[40];

volatile unsigned int GSM_Debug_HTTP_SMS = 0;
extern volatile unsigned long GSM_Debug_UART_RX_Octets;

/*********************************************************************
*
*	traitement des requetes pour les commandes GSM
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_Gsm()
{
	unsigned char	temp[255];
	
	
	unsigned int smsEncours; //debug
	unsigned int smsPause; //debug
	unsigned int smsTimeout; //debug
	unsigned int smsAttente; //debug
	
	
	BYTE 	*ptr;
	
	GSM_Debug_HTTP_Entree++;
		
	if(!strcmp(http_Requete.type, "gsm"))
	{
	

		for(CmdGsm_i=0 ; CmdGsm_i<strlen(http_Requete.reponse) ; CmdGsm_i++)
			http_Requete.reponse[CmdGsm_i] = 0x00;	
			
		// si la code de validation n'est pas correct
		if(!http_Requete.ciredKey)
		{
			sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_SECURITE_KEY_ERREUR);
			return FALSE;
		}

	GSM_Debug_HTTP_KeyOK++;


		// recupere la commande de sortie
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"cmd");
		sprintf(http_Requete.cmd, "%s",  ptr);
		
		
		strncpy((char*)GSM_Debug_HTTP_Commande,
        http_Requete.cmd, 39);

		GSM_Debug_HTTP_Commande[39] = '\0';
		
		
		/*********************************************************
		* mise à 1 d'un flag alerte
		*********************************************************/	
		if(!strcmp(http_Requete.cmd, "wAlerteFlag"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			CmdGsm_i = atoi((char*)ptr) - 1;
			if(CmdGsm_i >= 0 && CmdGsm_i < ALERTE_NUM)
			{
				AlerteFlag[CmdGsm_i].trigger = TRUE;
				AlerteFlag[CmdGsm_i].save = TRUE;
				sprintf(http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
				return TRUE;	
			}
			else
			{
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GSM_ALERTE_NUM_ERREUR);
				return FALSE;
			}
									
		}
		
		/*********************************************************
		* changement information des alertes
		*********************************************************/	
		if(!strcmp(http_Requete.cmd, "wAlerteInfo"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			CmdGsm_i = atoi((char*)ptr) - 1;
			if(CmdGsm_i >= 0 && CmdGsm_i < ALERTE_NUM)
			{
				// sms		
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"sms");
				strcpy((char*)temp, (char*)ptr);
				Nop();
				Nop();
				Nop();
				Alerte_SMS_Write((int)CmdGsm_i, (char*)temp);
				for(CmdGsm_j=0 ; CmdGsm_j<ALERTE_GROUPE_SIZE ; CmdGsm_j++)
				{
					sprintf((char*)http_Requete.argument, "groupe%i", CmdGsm_j);
					ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)http_Requete.argument);
					CmdGsm_k = atoi((char*)ptr);
					if(CmdGsm_k >= 0 && CmdGsm_k <= 10)
						Alerte_GroupeAgenda_Write(CmdGsm_i, CmdGsm_j, CmdGsm_k);	
					http_Requete.reponseEtat = 0;					
				}
				
				sprintf(http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
				return TRUE;		
			}
			else
			{
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GSM_ALERTE_NUM_ERREUR);
				return FALSE;
			}							
		}
		/*********************************************************
		* lecture information des alertes
		*********************************************************/	
		if(!strcmp(http_Requete.cmd, "rAlerteInfo"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			CmdGsm_i = atoi((char*)ptr) - 1;
			if(CmdGsm_i >= 0 && CmdGsm_i < ALERTE_NUM && CmdGsm_i != ALERTE_SYSTEME_INFO)
			{
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"param");
				if(!strcmp((char*)ptr, "groupe") || !strcmp((char*)ptr, "sms"))
				{
					sprintf(http_Requete.reponse, "<alerte>");
					
					Alerte_SMS_Read(CmdGsm_i, (char*)temp);
					http_Requete.reponseEtat = 0;
					if(temp[0] == 0x00 || temp[0] == 0xFF)
						sprintf((char*)temp, " ");
		

					if(!strcmp((char*)ptr, "groupe"))
					{
						for(CmdGsm_j=0 ; CmdGsm_j<ALERTE_GROUPE_SIZE ; CmdGsm_j++)
						{
							sprintf(http_Requete.reponse, "%s<groupe>%i</groupe>", http_Requete.reponse, Alerte_GroupeAgenda_Read(CmdGsm_i, CmdGsm_j));
							http_Requete.reponseEtat = 0;
						
						}
					}
					if(!strcmp((char*)ptr, "sms"))
					{									
						sprintf(http_Requete.reponse, "%s<sms>%s</sms>", http_Requete.reponse, temp);
					}
					
					sprintf(http_Requete.reponse, "%s</alerte><reponse>CIRED_OK</reponse>", http_Requete.reponse);
					return TRUE;	
				}
				else
				{
					sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GSM_ALERTE_PARAM_ERREUR);
					return FALSE;	
				}
			}
			else
			{
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GSM_ALERTE_NUM_ERREUR);
				return FALSE;
			}
		}
	
		/*********************************************************
		* changement information des agenda
		*********************************************************/	
		if(!strcmp(http_Requete.cmd, "wAgendaInfo"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			CmdGsm_i = atoi((char*)ptr) - 1;
			if(CmdGsm_i >= 0 && CmdGsm_i < AGENDA_NUM)
			{
				// groupe 
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"groupe");
				CmdGsm_j = atoi((char*)ptr);
				if(CmdGsm_j >= 0 && CmdGsm_j <= 10)
				{
					// téléphone
					ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"tel");
					Agenda_Write(CmdGsm_i, (char*)ptr, CmdGsm_j);
					http_Requete.reponseEtat = 0;
					

				}
				sprintf(http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
				
				return TRUE;		
	
			}
			else
			{
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GSM_AGENDA_NUM_ERREUR);
				return FALSE;
			}
		}
		/*********************************************************
		* activer/desactiver un agenda
		*********************************************************/	
		if(!strcmp(http_Requete.cmd, "wAgendaActif"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			CmdGsm_i = atoi((char*)ptr) - 1;
			if(CmdGsm_i >= 0 && CmdGsm_i < AGENDA_NUM)
			{
				// actif
				ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"actif");
				CmdGsm_j = atoi((char*)ptr);
				if(CmdGsm_j == 0)
					Agenda_Write_Actif(CmdGsm_i, FALSE);
				else
					Agenda_Write_Actif(CmdGsm_i, TRUE);
		
				sprintf(http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
				
				return TRUE;		
			}
		}
		/*********************************************************
		* lecture information des agenda
		*********************************************************/	
		if(!strcmp(http_Requete.cmd, "rAgendaInfo"))
		{
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"num");
			CmdGsm_i = atoi((char*)ptr) - 1;
			if(CmdGsm_i >= 0 && CmdGsm_i < AGENDA_NUM)
			{

				sprintf(http_Requete.reponse, "<agenda>");
					
				Agenda_Read_Num(CmdGsm_i, (char*)temp);
				if(temp[0] == 0x00)
					sprintf((char*)temp, " ");
				sprintf(http_Requete.reponse, "%s<tel>%s</tel>", http_Requete.reponse, temp);
			
				sprintf(http_Requete.reponse, "%s<groupe>%i</groupe>", http_Requete.reponse, Agenda_Read_Groupe(CmdGsm_i));
	
				sprintf(http_Requete.reponse, "%s<actif>%i</actif>", http_Requete.reponse, Agenda_Read_Actif(CmdGsm_i));
				http_Requete.reponseEtat = 0;
										
				sprintf(http_Requete.reponse, "%s</agenda><reponse>CIRED_OK</reponse>", http_Requete.reponse);

				return TRUE;	
			}
			else
			{
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_GSM_AGENDA_NUM_ERREUR);
				return FALSE;
			}
		}
		
		/*********************************************************
		* lecture information des agenda
		*********************************************************/	
  //mdifié par chatgpt probleme de file d'attente, anomallie au dela de 8 

if(!strcmp(http_Requete.cmd, "smsSend"))
{
    
    GSM_Debug_HTTP_CmdSMS++;
    
    // Chercher un emplacement libre
    for(CmdGsm_i = 0;
        CmdGsm_i < GSM_SMS_FILE_SIZE;
        CmdGsm_i++)
    {
        if(!Gsm_SMS_File[CmdGsm_i].utilise)
            break;
    }

    // File pleine : ne pas depasser le tableau
    if(CmdGsm_i >= GSM_SMS_FILE_SIZE)
    {
        sprintf(http_Requete.reponse,
                "<reponse>SMS_FILE_PLEINE</reponse>");
        return FALSE;
    }

    // Recuperer le numero
    ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"tel");
    if(ptr == NULL)
        return FALSE;

    strncpy(Gsm_SMS_File[CmdGsm_i].telNum,
            (char*)ptr,
            sizeof(Gsm_SMS_File[CmdGsm_i].telNum) - 1);

    Gsm_SMS_File[CmdGsm_i].telNum[
        sizeof(Gsm_SMS_File[CmdGsm_i].telNum) - 1] = '\0';

    // Recuperer le texte du SMS
    ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"sms");
    if(ptr == NULL)
        return FALSE;

    strncpy(Gsm_SMS_File[CmdGsm_i].sms,
            (char*)ptr,
            sizeof(Gsm_SMS_File[CmdGsm_i].sms) - 1);

    Gsm_SMS_File[CmdGsm_i].sms[
        sizeof(Gsm_SMS_File[CmdGsm_i].sms) - 1] = '\0';

    // Mettre le message en attente
    Gsm_SMS_File[CmdGsm_i].utilise = TRUE;
    
    GSM_Debug_HTTP_SMS++;

    sprintf(http_Requete.reponse,
            "<reponse>CIRED_OK</reponse>");

    http_Requete.reponseEtat = 0;
    return TRUE;
}

        /* Diagnostic GSM : disponible meme lorsque le modem est muet.
         * Exemple : type=gsm&cmd=health (reponse XML). */
        if(!strcmp(http_Requete.cmd, "health"))
        {
            sprintf(http_Requete.reponse,
                    "<gsm><tx>%lu</tx><rx>%lu</rx><err>%lu</err>"
                    "<silence>%lu</silence><alarme>%u</alarme>"
                    "<auto>%lu</auto><manuel>%lu</manuel></gsm>",
                    GSM_Debug_AT_Envoyes,
                    GSM_Debug_AT_Reponses,
                    GSM_Debug_AT_Echecs,
                    GSM_Debug_Silence_Secondes,
                    GSM_Debug_Health_Alarme,
                    GSM_Debug_Recovery_Auto,
                    GSM_Debug_Recovery_Manuel);
            return TRUE;
        }


/*****************************************************************
 * 24/11/2026 - Diagnostic des etats internes A7670G.
 *
 * Commande HTTP : type=gsm&cmd=healthEtat
 *
 * Ne modifie pas le fonctionnement du GSM.
 * Reponse separee pour eviter d'allonger le XML health.
 *****************************************************************/
if(!strcmp(http_Requete.cmd, "healthEtat"))
{
    sprintf(http_Requete.reponse,
            "<gsm_diag>"
            "<alim>%u</alim>"
            "<status>%u</status>"
            "<simulation>%u</simulation>"
            "<config_type>%u</config_type>"
            "<config_ptr>%d</config_ptr>"
            "<at_start>%u</at_start>"
            "<at_notif>%u</at_notif>"
            "<reset_req>%u</reset_req>"
            "</gsm_diag>",
            (unsigned int)(ALIM_GSM_CONTROL ? 1 : 0),
            (unsigned int)(GSM_STATUS ? 1 : 0),
            (unsigned int)(GSM_Debug_Simulation_Panne ? 1 : 0),
            (unsigned int)Gsm_Config_Type,
            (int)Gsm_Config_Ptr,
            (unsigned int)(Gsm_AT_Start ? 1 : 0),
            (unsigned int)(Gsm_AT_Notif ? 1 : 0),
            (unsigned int)(Gsm_Reset_SIM900_Request ? 1 : 0));

    return TRUE;
}





/*****************************************************************
 * 24/11/2026 - Diagnostic materiel UART1 A7670G.
 *
 * Commande : type=gsm&cmd=healthUart
 *
 * Lecture uniquement : ne modifie aucun registre.
 *****************************************************************/
if(!strcmp(http_Requete.cmd, "healthUart"))
{
    sprintf(http_Requete.reponse,
            "<uart>"
            "<uarten>%u</uarten>"
            "<utxen>%u</utxen>"
            "<rxie>%u</rxie>"
            "<rxif>%u</rxif>"
            "<oerr>%u</oerr>"
            "<tx_tris>%u</tx_tris>"
            "<rx_tris>%u</rx_tris>"
            "<tx_pps>%u</tx_pps>"
            "<rx_pps>%u</rx_pps>"
            "<rx_octets>%lu</rx_octets>"
            "</uart>",
            (unsigned int)U1MODEbits.UARTEN,
            (unsigned int)U1STAbits.UTXEN,
            (unsigned int)IEC0bits.U1RXIE,
            (unsigned int)IFS0bits.U1RXIF,
            (unsigned int)U1STAbits.OERR,
            (unsigned int)UART_TX_TRIS,
            (unsigned int)UART_RX_TRIS,
            (unsigned int)RPOR5bits.RP55R,
            (unsigned int)RPINR18bits.U1RXR,
            (unsigned long)GSM_Debug_UART_RX_Octets);

    return TRUE;
}




/*****************************************************************
 * 24/11/2026 - Diagnostic SMS simplifie.
 * Reponse XML courte pour MPLAB C30.
 *****************************************************************/
if(!strcmp(http_Requete.cmd, "healthSms"))
{
    Gsm_SMS_LireDiagnostic(&smsEncours,
                           &smsPause,
                           &smsTimeout);

    smsAttente = (unsigned int)
        (Gsm_SMS_File[Gsm_SMS_FilePtr].utilise ? 1 : 0);

    sprintf(http_Requete.reponse,
            "<sms>"
            "<attente>%u</attente>"
            "<encours>%u</encours>"
            "<pause>%u</pause>"
            "<timeout>%u</timeout>"
            "<service>%u</service>"
            "<signal>%d</signal>"
            "</sms>",
            smsAttente,
            smsEncours,
            smsPause,
            smsTimeout,
            (unsigned int)(Gsm_Info_Reseaux_Service ? 1 : 0),
            (int)Gsm_Info_Reseaux_Signal);

    return TRUE;
}


/* 24/11/2026 - Diagnostic complementaire SMS */
if(!strcmp(http_Requete.cmd, "healthSmsSuite"))
{
    sprintf(http_Requete.reponse,
            "<sms_suite>"
            "<send>%u</send>"
            "<valider>%u</valider>"
            "<at_start>%u</at_start>"
            "<at_notif>%u</at_notif>"
            "<confirmes>%u</confirmes>"
            "<incertains>%u</incertains>"
            "</sms_suite>",
            (unsigned int)(Gsm_AT_SMS_Send ? 1 : 0),
            (unsigned int)(Gsm_AT_SMS_Send_Valider ? 1 : 0),
            (unsigned int)(Gsm_AT_Start ? 1 : 0),
            (unsigned int)(Gsm_AT_Notif ? 1 : 0),
            (unsigned int)GSM_Debug_SMS_Confirmes,
            (unsigned int)GSM_Debug_SMS_Incertains);

    return TRUE;
}


/* 24/11/2026 - Diagnostic derniere commande AT */
if(!strcmp(http_Requete.cmd, "healthAT"))
{
    sprintf(http_Requete.reponse,
            "<at>"
            "<type>%u</type>"
            "<start>%u</start>"
            "</at>",
            (unsigned int)Gsm_AT_Type,
            (unsigned int)(Gsm_AT_Start ? 1 : 0));

    return TRUE;
}



/* 24/11/2026 - Diagnostic des etapes d'envoi SMS */
if(!strcmp(http_Requete.cmd, "healthSmsEtape"))
{
    sprintf(http_Requete.reponse,
            "<sms_etape>"
            "<etape>%u</etape>"
            "<resultat>%u</resultat>"
            "</sms_etape>",
            (unsigned int)GSM_Debug_SMS_Etape,
            (unsigned int)GSM_Debug_SMS_Resultat);

    return TRUE;
}




		/*********************************************************
		* reboot manuel GSM + PIC : demande explicite depuis le Web
		*********************************************************/	
		
		/*********************************************************************
 * 23/11/2026 - Test de recuperation automatique A7670G.
 *
 * cmd=testPanne :
 * simule une absence de reponse AT pour le watchdog GSM.
 * Les vrais echanges UART continuent normalement.
 *
 * cmd=stopTestPanne :
 * annule la simulation et remet la surveillance a zero.
 *********************************************************************/

/* Demarrer une simulation de panne GSM */
if(!strcmp(http_Requete.cmd, "testPanne"))
{
    if(GSM_Debug_Simulation_Panne ||
       Gsm_Reset_SIM900_Request ||
       Gsm_Manual_Reboot_Request)
    {
        sprintf(http_Requete.reponse,
                "<reponse>TEST_DEJA_ACTIF</reponse>");
        return FALSE;
    }

    GSM_Debug_Silence_Secondes = 0;
    GSM_Debug_Health_Alarme = 0;
    Gsm_Recovery_Auto_Request = FALSE;

    GSM_Debug_Simulation_Panne = 1;

    sprintf(http_Requete.reponse,
            "<reponse>CIRED_OK</reponse>");

    return TRUE;
}

/* Annuler la simulation de panne GSM */
if(!strcmp(http_Requete.cmd, "stopTestPanne"))
{
    GSM_Debug_Simulation_Panne = 0;
    GSM_Debug_Silence_Secondes = 0;
    GSM_Debug_Health_Alarme = 0;

    /* Annuler uniquement une demande automatique
     * qui n'a pas encore commence la coupure PEN.
     */
    if(!Gsm_Reset_SIM900_Request)
        Gsm_Recovery_Auto_Request = FALSE;

    sprintf(http_Requete.reponse,
            "<reponse>CIRED_OK</reponse>");

    return TRUE;
}
		
// fin test panne		
		
		if(!strcmp(http_Requete.cmd, "reboot"))
		{
            /* Reboot DEMANDE PAR L'UTILISATEUR uniquement.
             * PEN bas 60 s, puis redemarrage complet du PIC par WDT.
             * Independant de A7670G_AUTO_RECOVERY et USE_PEN_RECOVERY. */
            Gsm_Manual_Reboot_Request = TRUE;
            mainRebootTimer = 0;
				
			sprintf(http_Requete.reponse, "<reponse>CIRED_OK</reponse>");
				
			return TRUE;		

		}
								
	}
	return FALSE;
	
}
