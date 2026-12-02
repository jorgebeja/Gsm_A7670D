/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			Alerte.c
*	Fichier dépendant:		Alerte.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		2 décembre 2014
* 	Derniere modification:	
*
*****************************************************************************/

#include	"../Main.h"
#include "../A7670G_Config.h"

// flag d'alerte
ALERTE_FLAG		AlerteFlag[ALERTE_NUM];

// flag alerte mail
ALERTE_MAIL		AlerteMail[ALERTE_NUM];
int				AlerteMailPtr = 0;

// file d'attente des alertes
BOOL			AlerteFileUse = FALSE;
ALERTE_FILE		AlerteFile[ALERTE_FILE_TAILLE];
int				AlerteFilePtr = 0;

int				AlertePtr = 0;

int				Alerte_http_Ptr = 1;
char			Alerte_http_Sms[ALERTE_SMS_SIZE];
int				Alerte_http_Groupe[ALERTE_GROUPE_SIZE];

/* Adresse d'alerte sur 32 bits : coherent avec l'adressage EEPROM. */
DWORD           Alerte_Addr = 0;

/*****************************************************************************
* 
*		Type		:	Processus des timers d'alertes
*		
*		commentaire	: 	Fonction appelée dans le main (timer) toutes les secondes		
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Alerte_Timer()
{
	int	i;
	// traitement de file de timer
	for(i=0 ; i<ALERTE_NUM ; i++)
	{
		if(AlerteFlag[i].timerUse)
		{
			AlerteFlag[i].timer--;
			if(AlerteFlag[i].timer <= 0)
			{
				AlerteFlag[i].timerUse = FALSE;
				AlerteFlag[i].trigger = TRUE;
			}
		}
		if(AlerteMail[i].timerUse)
		{
			AlerteMail[i].timer--;
			if(AlerteMail[i].timer <= 0)
			{
				AlerteMail[i].timerUse = FALSE;
				AlerteMail[i].trigger = TRUE;
			}
		}
	}
}

/*****************************************************************************
* 
*		Type		:	Processus des alertes
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Alerte_Process()
{
	int		i, j;
	
	// attente des inits GSM terminée
	if(Gsm_Config_Type == GSM_CONFIG_NULL)
	{
		// si le flag alerte pointé est à 1
		if(AlerteFlag[AlertePtr].trigger < 0 || AlerteFlag[AlertePtr].trigger > 1)
			AlerteFlag[AlertePtr].trigger = 0;
			
		if(AlerteFlag[AlertePtr].trigger)
		{
			// si aucune alerte en cour
			if(!AlerteFileUse)
			{	
				// creation de la file de l'alerte
				Alerte_File_Create(AlertePtr);
				AlerteFileUse = TRUE;
			}
			// traitement de la file
			else
			{
				// si la file est utilisé et le message n'est pas encore envoyé
				if(AlerteFile[AlerteFilePtr].utilise && !AlerteFile[AlerteFilePtr].send)
				{
					// si le module Gsm fonctionne correctement, et aucune commande AT en cour
					if(!Gsm_AT_SMS_Send && !Gsm_AT_Start && !Gsm_AT_Notif && Gsm_Info_Reseaux_Service && Gsm_Info_Reseaux_Signal > 0 && !A7670G_SIM_ABSENT)
					{ 
						// numéro de téléphone de l'alerte
						Agenda_Read_Num(AlerteFile[AlerteFilePtr].agendaNum, AgendaTel);
					
						// requete d'envois
						Gsm_SMS_Send_Req(AgendaTel, GSM_SMS_SEND_TYPE_ALERTE);
					}		
				}
				// si le message à été correctement envoyé
				if(AlerteFile[AlerteFilePtr].utilise && AlerteFile[AlerteFilePtr].send)
				{
					AlerteFile[AlerteFilePtr].utilise = FALSE;
					AlerteFile[AlerteFilePtr].agendaNum = 0x00;
								
					AlerteFilePtr++;
				}
				
				// si la file d'attente est terminée
				if(!AlerteFile[AlerteFilePtr].utilise)
				{
					// file d'attente de nouveau dispo
					AlerteFileUse = 0;
					// efface flag d'alarme
					AlerteFlag[AlertePtr].trigger = FALSE;
					AlerteFlag[AlertePtr].save = TRUE;
				}
			}
		}
		else
			AlertePtr++;
		if(AlertePtr >= ALERTE_NUM)
			AlertePtr = 0;
	}
	

	// alerte mail

	if(AlerteMail[AlerteMailPtr].trigger)
	{

		// remonte l'information
		for(j=0 ; j<TCPIP_CLIENT_NUM ; j++)
		{
			if(tcpipClient[j].type == OBJET_CIRED_SERVEUR)
			{
				for(i=0 ; i<sizeof(tcpipClient[j].cmd) ; i++)
				{
					if(tcpipClient[j].cmd[i] == TCPIP_CLIENT_CMD_AUCUNE)
					{
						// commande de mise à jour ip sur serveur linux
						tcpipClient[j].cmd[i] = TCPIP_CLIENT_CMD_SERVEUR_LINUX_ALERTE_MAIL;
						// argument accossiée à la cmd
						tcpipClient[j].argument[i][0] = AlerteMailPtr;	
						break;				
					}
				}

				
			}
		}
		// on signal l'alerte traitée
		AlerteMail[AlerteMailPtr].trigger = FALSE;
		AlerteMail[AlerteMailPtr].save = TRUE;
	}
	
	// test si demande de sauvegarde d'etat des alertes
	for(i=0 ; i<ALERTE_NUM ; i++)
	{
		if(AlerteFlag[i].save)
			alerte_Write_Etat(TRUE, i);
		if(AlerteMail[i].save)
			alerte_Write_Etat(FALSE, i);
	}
	
	AlerteMailPtr++;
	if(AlerteMailPtr >= ALERTE_NUM)
		AlerteMailPtr = 0;
}

/*****************************************************************************
* 
*		Type		:	Formater tous les sms sauvegardés
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Alerte_Format_SMS()
{
	int	i;
	
	for(i=0 ; i<ALERTE_NUM ; i++)
	{
		Alerte_SMS_Write(i, " ");	
	}
}
/*****************************************************************************
* 
*		Type		:	Formater tous les sms sauvegardés
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Alerte_Format_GroupeAgenda()
{
	int	i, j;
	
	for(i=0 ; i<ALERTE_NUM ; i++)
	{
		for(j=0 ; j<ALERTE_GROUPE_SIZE ; j++)
			Alerte_GroupeAgenda_Write(i, j, 0x00);	
	}
}

/*****************************************************************************
* 
*		Type		:	Ecriture SMS d'une alerte
*		
*		commentaire	:	
*
*		Entrée		:	alerteNum -> numéro d'alerte
*						sms	-> message
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Alerte_SMS_Write(int alerteNum, char *sms)
{
    DWORD adresse;
    unsigned int j;
    BYTE valeur;

    /* Ne jamais ecrire hors de la zone reservee a une alerte. */
    if(alerteNum < 0 || alerteNum >= ALERTE_NUM || sms == NULL)
        return;

    adresse = EEPROM_ALERTE_DEBUT + ((DWORD)alerteNum * ALERTE_SIZE);
    Alerte_Addr = adresse;

    /* 159 caracteres maximum + terminateur, sans copie non bornee. */
    for(j = 0; j < (ALERTE_SMS_SIZE - 1) && sms[j] != '\0'; j++)
    {
        ClrWdt();
        valeur = (BYTE)sms[j];
        if(EEPROMReadByte(adresse + j) != valeur)
            EEPROMWriteByte(valeur, adresse + j);
    }

    /* Toujours terminer le texte sans deborder sur les groupes agenda. */
    if(EEPROMReadByte(adresse + j) != 0)
        EEPROMWriteByte(0, adresse + j);
}

/*****************************************************************************
* 
*		Type		:	Lecture SMS d'une alerte et d'un groupe
*		
*		commentaire	:	
*
*		Entrée		:	alerteNum -> numéro d'alerte
*						groupeNum -> numéro du groupe
*						sms	-> message
*		Sortie		:	NULL
*                                
*****************************************************************************/
/* 02/12/2026 - Ajout borne : copie au plus maxSrc caracteres de src a la
 * fin de dest, sans jamais depasser taille octets (zero final compris). */
static void Alerte_Ajouter(char *dest, const char *src, int maxSrc, int taille)
{
	int		l;

	l = (int)strlen(dest);
	while(maxSrc > 0 && *src != '\0' && l < taille - 1)
	{
		dest[l++] = *src++;
		maxSrc--;
	}
	dest[l] = '\0';
}

void Alerte_SMS_Read(int alerteNum, char *sms)
{
	char			buffer[180];
	int				i;
	
    if(sms == NULL || alerteNum < 0 || alerteNum >= ALERTE_NUM)
        return;

	if(alerteNum != ALERTE_SYSTEME_INFO)
	{
        /* Un message stocke occupe 160 octets au maximum. */
        Alerte_Addr = EEPROM_ALERTE_DEBUT + ((DWORD)alerteNum * ALERTE_SIZE);
        EEPROMReadArray(Alerte_Addr, (BYTE*)sms, ALERTE_SMS_SIZE - 1);
        sms[ALERTE_SMS_SIZE - 1] = 0x00;
	 	
	 	
	 	    // Ajouter le diagnostic uniquement au SMS de reboot debut debut
    if(alerteNum == ALERTE_REBOOT)
    {
        // Garder de la place pour les informations
        if(strlen(sms) > 100)
            sms[100] = '\0';

        sprintf(sms + strlen(sms),
                "\nRCON=%04X W=%u B=%u P=%u E=%u S=%u",
                GSM_Debug_Cause_Reset,
                (GSM_Debug_Cause_Reset & 0x0010) ? 1 : 0,
                (GSM_Debug_Cause_Reset & 0x0002) ? 1 : 0,
                (GSM_Debug_Cause_Reset & 0x0001) ? 1 : 0,
                (GSM_Debug_Cause_Reset & 0x0080) ? 1 : 0,
                (GSM_Debug_Cause_Reset & 0x0040) ? 1 : 0);
    }
	 //debug fin	
	 	
	}
	else
	{
		/* 02/12/2026 - Construction bornee a ALERTE_SMS_SIZE (taille max d'un
		 * SMS et taille minimale des buffers appelants). L'ancienne version
		 * debordait buffer[180] (4 cles de 128 car.) et utilisait
		 * sprintf(buffer, "%s...", buffer) (source = destination). */
		sms[0] = '\0';
		Alerte_Ajouter(sms, "login=", 6, ALERTE_SMS_SIZE);
		Alerte_Ajouter(sms, adminConfig.login, 16, ALERTE_SMS_SIZE);
		Alerte_Ajouter(sms, "\n\rpassword=", 12, ALERTE_SMS_SIZE);
		Alerte_Ajouter(sms, adminConfig.password, 16, ALERTE_SMS_SIZE);
		Alerte_Ajouter(sms, "\n\r\n\r", 4, ALERTE_SMS_SIZE);
		sprintf(buffer, "mode cryptage=%i\n\r", ciredCtx.mode);
		Alerte_Ajouter(sms, buffer, sizeof(buffer), ALERTE_SMS_SIZE);
		for(i=0 ; i<CIRED_CRYPTE_KEY_NUM ; i++)
		{
			sprintf(buffer, "ckey%i=", i+1);
			Alerte_Ajouter(sms, buffer, sizeof(buffer), ALERTE_SMS_SIZE);
			Alerte_Ajouter(sms, ciredCtx.key[i], CIRED_CRYPTE_KEY_SIZE, ALERTE_SMS_SIZE);
			Alerte_Ajouter(sms, "\n\r", 2, ALERTE_SMS_SIZE);
		}
		Alerte_Ajouter(sms, "\n\r", 2, ALERTE_SMS_SIZE);
		sprintf(buffer, "ipV4=%i.%i.%i.%i\n\r", AppConfig.MyIPAddr.v[0], AppConfig.MyIPAddr.v[1], AppConfig.MyIPAddr.v[2], AppConfig.MyIPAddr.v[3]);
		Alerte_Ajouter(sms, buffer, sizeof(buffer), ALERTE_SMS_SIZE);
		
						
	}
	
}

/*****************************************************************************
* 
*		Type		:	Ecriture d'un groupe agenda d'une alerte
*		
*		commentaire	:	
*
*		Entrée		:	alerteNum -> numéro d'alerte
*						groupeNum -> numéro du groupe
*						groupeAgenda -> groupe agenda
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Alerte_GroupeAgenda_Write(int alerteNum, int groupeNum, int groupeAgenda)
{
    DWORD adresse;
    BYTE valeur;

    if(alerteNum < 0 || alerteNum >= ALERTE_NUM ||
       groupeNum < 0 || groupeNum >= ALERTE_GROUPE_SIZE)
        return;

    adresse = EEPROM_ALERTE_DEBUT + ((DWORD)alerteNum * ALERTE_SIZE) +
              ALERTE_SMS_SIZE + groupeNum;
    Alerte_Addr = adresse;
    valeur = (BYTE)groupeAgenda;
    if(EEPROMReadByte(adresse) != valeur)
        EEPROMWriteByte(valeur, adresse);
}

/*****************************************************************************
* 
*		Type		:	Lecture d'un groupe agenda d'une alerte
*		
*		commentaire	:	
*
*		Entrée		:	alerteNum -> numéro d'alerte
*						groupeNum -> numéro du groupe
*		Sortie		:	groupe agenda
*                                
*****************************************************************************/
char Alerte_GroupeAgenda_Read(int alerteNum, int groupeNum)
{
    /* Interdire l'acces aux zones de configuration voisines. */
    if(alerteNum < 0 || alerteNum >= ALERTE_NUM ||
       groupeNum < 0 || groupeNum >= ALERTE_GROUPE_SIZE)
        return 0;
    Alerte_Addr = EEPROM_ALERTE_DEBUT + ((DWORD)alerteNum * ALERTE_SIZE) +
                  ALERTE_SMS_SIZE + groupeNum;
    return EEPROMReadByte(Alerte_Addr);
}



/*****************************************************************************
* 
*		Type		:	Creation de la file d'attente d'une alerte
*		
*		commentaire	:	
*
*		Entrée		:	alerteNum -> numéro d'alerte
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Alerte_File_Create(int alerteNum)
{
	int		i, j, k, l;

	// efface la file précédente, par sécurité
	for(i=0 ; i<ALERTE_FILE_TAILLE ; i++)
	{
		AlerteFile[i].agendaNum = -1;
		AlerteFile[i].send = FALSE;
		AlerteFile[i].utilise = FALSE;
	}
		
	l = 0;
	// lecture des groupes agenda de l'alerte
	for(i=0 ; i<ALERTE_GROUPE_SIZE ; i++)
	{
		j = Alerte_GroupeAgenda_Read(alerteNum, i);
		// si le groupe est non null
		if(j > 0)
		{
			//
			for(k=0 ; k<AGENDA_NUM ; k++)
			{
				if(Agenda_Read_Groupe(k) == j && Agenda_Read_Actif(k))
				{
					// sauvegarde du pointeur 
					AlerteFile[l].agendaNum = k;
					// signal la file utilise
					AlerteFile[l].utilise = TRUE;
					// sms non envoyée
					AlerteFile[l].send = FALSE;
					l++;
				}
			}
		}
	}
	
	// si il y a au moins un element dans la file
	if(l > 0)
	{	
		// sms de l'alerte
		// si c'est l'alerte information système, aucune lecture sms
		Gsm_SMS_Tx[0] = 0;
		Alerte_SMS_Read(alerteNum, Gsm_SMS_Tx);
		if(Gsm_SMS_Tx[0] == 0x00)
		{
			for(i=0 ; i<ALERTE_FILE_TAILLE ; i++)
			{
				AlerteFile[i].agendaNum = -1;
				AlerteFile[i].send = FALSE;
				AlerteFile[i].utilise = FALSE;
			}
		}		
		// init du pointeur
		AlerteFilePtr = 0;
	}
}

