/*****************************************************************************
 * Projet             : Cired GSM - passerelle PIC24 / A7670G
 * Materiel           : PIC24EP256GP206, CC-MCore-A7670G-LABE
 * Compilation        : MPLAB IDE 8.92 / MPLAB C30 3.31 (syntaxe C89)
 * Mise a jour        : 15/11/2026
 * Historique         :
 *   2010-2018 : version historique SIM900 (commentaires conserves au besoin).
 *   2026      : migration A7670G, AT+CPMUTEMP, operateur en texte,
 *               temporisations SMS 50/52 s, suppression reboot quotidien.
 *   19/11/26  : correctif affichage SIM et barres reseau :
 *               effacer le signal visible si SIM absente, controle SIM
 *               toutes les 30 s hors reseau, CME 13 non assimilable
 *               a une carte absente. Aucun reboot automatique ajoute.
 *   19/11/26  : etat SIM logiciel via AT+CPIN? au demarrage puis
 *               interrogation toutes les 300 s, sans contact RB9.
 *               HTTPPrint_gsm_sim conserve le protocole existant.
 *   15/11/26  : commande Web reboot manuel distincte, surveillance des
 *               reponses AT et de l'automate, compteurs de diagnostic,
 *               recuperation PEN automatique optionnelle et temporisee.
 * Note : la configuration stable 65 h conserve AUTO_RECOVERY=0 par defaut.
 *****************************************************************************/

#include "../Main.h"
#include "../A7670G_Config.h"

// variables
// information sur le type de commande AT envoyé
GSM_AT_TYPE		Gsm_AT_Type;

//debug
volatile char GSM_Debug_Commande[40];




int				Gsm_AT_TimeOut = 0;
int				Gsm_AT_TimeOutPtr = 0;

BOOL			Gsm_AT_Start = FALSE;
BOOL			Gsm_AT_Notif = FALSE;
BOOL			Gsm_AT_SMS_Send = FALSE;
BOOL			Gsm_AT_SMS_Send_Valider = FALSE;
int				Gsm_AT_SMS_Send_Timeout = 0;

int				Gsm_AT_Notif_Err_Ptr = 0;

// code PIN
char			Gsm_CodePin[4];
BOOL			Gsm_CodePinError = FALSE;

// Init Gsm
GSM_CONFIG_TYPE	Gsm_Config_Type = GSM_CONFIG_GEN;
// pointeur de config au init
int				Gsm_Config_Ptr = 0;

// information Gsm
char			Gsm_Info_Imei[32];
char			Gsm_Info_Version[32];

char			Gsm_Info_Battery = 0;
int				Gsm_Info_Reseaux_Signal = 0;
int				Gsm_Info_Reseaux_Signal_Save = 4;
BOOL			Gsm_Info_Reseaux_Service = FALSE;
char			Gsm_Info_Reseaux_Service_Nom[32];
BOOL			Gsm_Info_Reseaux_Init = FALSE;

// forcer la demande de connexion au service
BOOL			Gsm_Info_Reseaux_Service_Force = FALSE;

char			Gsm_Reseaux_Signal_Timeout = 0;
char			Gsm_Reseaux_Service_Timeout = 0;
int				Gsm_Reseaux_Count = 0;

// SMS
BOOL			Gsm_SMS_Send_Type = 0;
BOOL			Gsm_SMS_Received = FALSE;
BOOL			Gsm_SMS_MemFull = FALSE;

// timeout requete liste des sms recu
int				Gsm_SMS_Req_Liste_TimeOut = 0;
BOOL			Gsm_SMS_Req_Liste = FALSE;	

// demande suppression sms
BOOL			Gsm_SMS_Req_Del = FALSE;

// requete gsm
// pointeur cmd signal et service
int				Gsm_Req_Indicator_control_Timeout = 0;
BOOL			Gsm_Req_Indicator_control_Test = FALSE;
int				Gsm_Req_Indicator_Control_Ptr = 0;

// pointeur cmd temperature module et barrery
int				Gsm_Req_Temp_Timeout = 0;
BOOL			Gsm_Req_Temp_Test = FALSE;
int				Gsm_Req_Temp_Ptr = 0;

// buffer sms d'envois
char			Gsm_SMS_Tx[256];

// file d'attente d'envois de sms
GSM_SMS_FILE	Gsm_SMS_File[GSM_SMS_FILE_SIZE];
int				Gsm_SMS_FilePtr = 0;

// demande de reset gsm
BOOL			Gsm_Reset_Req = FALSE;
// demande de reset gsm + resrt AT
BOOL			Gsm_Reset_AT = FALSE;


// timer de reinit gsm en cas d'un trop long temps sans reseaux
int				Gsm_Timer_ReInit = 0;

// buffer temp
char			Gsm_Buffer1[256];
char			Gsm_Buffer2[256];

// 
char			*Gsm_Resp_Str;
char			*Gsm_Resp2_Str;

// Error repport
BOOL			Gsm_Error_Repport_Req = FALSE;
int				Gsm_Error_Repport_Count = 0;
char			Gsm_Error_Raport_String[128];
char			Gsm_Error_Raport_New = FALSE;

// reinit SIM900
double		Gsm_Reset_SIM900_TimeOut = 0;
BOOL			Gsm_Reset_SIM900_Request = FALSE;

int				Gsm_Reset_SIM900_Shutdown_Timer = 0;


// température
double			Gsm_Temp_Op = 0;


/* Presence SIM lue dans le modem. Inconnu tant que CPIN? n'a pas repondu.
 * Le retour HTTP utilise cet etat en cache (aucune commande AT dans HTTP). */
volatile unsigned char Gsm_SIM_Etat = GSM_SIM_INCONNUE;
static volatile unsigned int Gsm_SIM_DelaiInterrogation = 0;
static volatile unsigned int Gsm_SIM_AgeEtat = 0;

volatile unsigned int GSM_Debug_AT_Test_Envoye = 0;
static volatile unsigned long A7670_Seconds = 0;

/* Surveillance GSM independante de l'etat de la commande SMS.
 * Tous les compteurs sont en RAM, visibles par HTTP (cmd=health).
 * Le timer 1 seconde evolue meme si l'automate SMS reste occupe. */
volatile unsigned long GSM_Debug_AT_Envoyes = 0;
volatile unsigned long GSM_Debug_AT_Reponses = 0;
volatile unsigned long GSM_Debug_AT_Echecs = 0;
volatile unsigned long GSM_Debug_Recovery_Auto = 0;
volatile unsigned long GSM_Debug_Recovery_Manuel = 0;
volatile unsigned long GSM_Debug_Silence_Secondes = 0;
volatile unsigned int GSM_Debug_Health_Alarme = 0;
volatile unsigned int GSM_Debug_Simulation_Panne = 0;  /* debug panne*/

volatile BOOL Gsm_Manual_Reboot_Request = FALSE;
volatile BOOL Gsm_Recovery_Auto_Request = FALSE;
static volatile unsigned long Gsm_Health_Grace = 0;
static volatile unsigned long Gsm_Health_LastRecovery = 0;
static volatile BOOL Gsm_Health_AlreadyRecovered = FALSE;
static volatile BOOL Gsm_Health_CommandSent = FALSE;
static BOOL Gsm_Recovery_IsManual = FALSE;

/* 25/11/2026 - Retour PEN : impulsion P/R mesuree sur Freestrong.
 * Phase 1 : RB13 haut pendant 130 ms apres PEN haut.
 * KeepLow : conserver RB13 bas apres l'impulsion, y compris si Gsm_Init
 * ou Gsm_PowerON sont rappeles. Timer TCP/IP, sans attente bloquante. */
static BOOL A7670_PR_RecoveryPending = FALSE;
/* 25/11/2026 - Attente non bloquante entre PEN haut et front RB13. */
static BOOL A7670_PR_WaitRise = FALSE;
static BOOL A7670_PR_KeepLow = FALSE;
static DWORD A7670_PR_RecoveryTick = 0;

/* 25/11/2026 - DEMARRAGE PIC : une seule impulsion P/R.
 * Apres la duree demandee, RB13 est force a 0 et ne sera plus
 * relache par Gsm_Init() ni Gsm_PowerON(). Non bloquant (Timer1). */
static BOOL A7670_PR_BootStarted = FALSE;
static BOOL A7670_PR_BootPending = FALSE;
static DWORD A7670_PR_BootTick = 0;

static volatile unsigned int Gsm_Manual_ReplyDelay = 0;

/* Reponse valide du modem : OK ou erreur AT complete = UART vivante.
 * Ne pas confondre echec d'un SMS et absence de communication UART. */
static void Gsm_Health_Reply(void)
{
    GSM_Debug_AT_Reponses++;
    
    /* debug simulation de panne */
    if(GSM_Debug_Simulation_Panne == 0)
   {
	   GSM_Debug_Silence_Secondes = 0;
	   GSM_Debug_Health_Alarme = 0;
	}
    
   // GSM_Debug_Silence_Secondes = 0;
   // GSM_Debug_Health_Alarme = 0;
    Gsm_Health_CommandSent = FALSE;
}

/* A appeler depuis Gsm_Timer, jamais d'attente bloquante. */
static void Gsm_Health_OneSecond(void)
{
    if(!ALIM_GSM_CONTROL || Gsm_Reset_SIM900_Request)
        return;

    if(Gsm_Health_Grace < A7670G_HEALTH_GRACE_SECONDS)
    {
        Gsm_Health_Grace++;
        return;
    }

    /* Une initialisation qui ne commence jamais (STA bas) doit aussi
     * etre diagnostiquee. Si STA est haut, il faut au moins une
     * tentative de commande AT pour qualifier le silence. */
    if(GSM_STATUS && !Gsm_Health_CommandSent && GSM_Debug_AT_Envoyes == 0)
        return;

    if(GSM_Debug_Silence_Secondes < 0xFFFFFFFFUL)
        GSM_Debug_Silence_Secondes++;
    if(GSM_Debug_Silence_Secondes < A7670G_HEALTH_SILENCE_SECONDS)
        return;

    GSM_Debug_Health_Alarme = 1;
#if A7670G_AUTO_RECOVERY
    /* Le silence AT, pas la perte d'enregistrement au reseau, autorise PEN.
     * Cooldown protege le PIC et le modem contre les boucles de reset. */
    if(!Gsm_Manual_Reboot_Request && !Gsm_Reset_SIM900_Request &&
       (!Gsm_Health_AlreadyRecovered ||
        (A7670_Seconds - Gsm_Health_LastRecovery) >= A7670G_HEALTH_RETRY_SECONDS))
    {
        Gsm_Recovery_Auto_Request = TRUE;
    }
#endif
}



/* Interprete uniquement des reponses complètes d'AT+CPIN?.
 * Aucune ecriture EEPROM ; la presence SIM reste independante du reseau LTE.
 * Retourne TRUE si l'echange AT est termine (meme avec erreur). */
static BOOL Gsm_SIM_LireReponse(void)
{
    char *rx;
    rx = (char*)Uart_Buffer_Rx;

    if(strstr(rx, "+CPIN:") != NULL && strstr(rx, "\r\nOK\r\n") != NULL)
    {
        if(strstr(rx, "+CPIN: READY") != NULL)
            Gsm_SIM_Etat = GSM_SIM_READY;
        else if(strstr(rx, "+CPIN: SIM PIN") != NULL)
            Gsm_SIM_Etat = GSM_SIM_PIN;
        else if(strstr(rx, "+CPIN: SIM PUK") != NULL)
            Gsm_SIM_Etat = GSM_SIM_PUK;
        else
            Gsm_SIM_Etat = GSM_SIM_INCONNUE;

        Gsm_SIM_AgeEtat = 0;
        return TRUE;
    }

    /* CME ERROR 10 = SIM non inseree, selon la nomenclature AT. */
    if(strstr(rx, "+CME ERROR: 10") != NULL ||
       strstr(rx, "SIM not inserted") != NULL ||
       strstr(rx, "SIM NOT INSERTED") != NULL)
    {
        Gsm_SIM_Etat = GSM_SIM_ABSENTE;
        Gsm_SIM_AgeEtat = 0;
        /* SIM absente confirmee : invalider aussi le service et les barres.
         * CSQ peut encore mesurer le signal radio sans carte SIM. */
        Gsm_Info_Reseaux_Service = FALSE;
        Gsm_Info_Reseaux_Signal = 0;
        Gsm_Info_Reseaux_Signal_Save = 0;
        Gsm_Info_Reseaux_Init = TRUE;
        Gsm_Info_Reseaux_Service_Nom[0] = '\0';
        return TRUE;
    }

    /* +CME ERROR: 13 = SIM failure : une lecture ponctuelle ne prouve
     * ni l'absence de carte, ni une panne permanente. Reessayer plus tot.
     * Ne pas effacer un etat READY precedemment confirme. */
    if(strstr(rx, "+CME ERROR: 13") != NULL ||
       strstr(rx, "SIM failure") != NULL)
    {
        if(Gsm_SIM_DelaiInterrogation < 270)
            Gsm_SIM_DelaiInterrogation = 270;
        return TRUE;
    }

    if(strstr(rx, "\r\nERROR\r\n") != NULL ||
       strstr(rx, "+CME ERROR:") != NULL ||
       strstr(rx, "+CMS ERROR:") != NULL)
    {
        /* Une erreur AT ne demontre pas l'absence de la SIM. */
        Gsm_SIM_Etat = GSM_SIM_INCONNUE;
        Gsm_SIM_AgeEtat = 0;
        return TRUE;
    }
    return FALSE;
}

/* Reponse d'une verification periodique, distincte de l'initialisation PIN. */
static void Gsm_SIM_NotifEtat(void)
{
    if(Gsm_SIM_LireReponse())
        Gsm_AT_Notif = TRUE;
}

/*****************************************************************************
* 
*		Type		: intéruption externe 1
*
*		commentaire	: Signal que la carte Sim a été enlevé
*		
*   	Entrée		: AUCUN
*		Sortie		: AUCUN
*                             
*****************************************************************************/
#define __INT1_ISR    		__attribute__((interrupt, shadow, auto_psv))
void __INT1_ISR _INT1Interrupt(void) 
{	
    /* Plus de signal SIM_DETECT materiel: laisser INT1 inactive. */	
	IFS1bits.INT1IF = 0;	
}
/*****************************************************************************
* 
*		Type		: intéruption externe 2
*
*		commentaire	: Signal que la carte Sim a été enlevé
*		
*   	Entrée		: AUCUN
*		Sortie		: AUCUN
*                             
*****************************************************************************/
#define __INT2_ISR    		__attribute__((interrupt, shadow, auto_psv))
void __INT2_ISR _INT2Interrupt(void) 
{	
	LED_GSM_RES1 = 0;Nop();
	LED_GSM_RES2 = 0;Nop();
	LED_GSM_RES3 = 0;Nop();
	LED_GSM_RES4 = 0;Nop();
	LED_GSM_SIGNAL_SERV = 0;Nop();
		
	IFS1bits.INT2IF = 0;	
}

/*****************************************************************************
* 
*		Type		:	Initialisation des parametres du module Gsm
*		
*		commentaire	:
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Init()
{
    /* Apres un reboot GSM, l'ancien etat de la SIM n'est plus fiable. */
    Gsm_SIM_Etat = GSM_SIM_INCONNUE;
    Gsm_SIM_DelaiInterrogation = 0;
    Gsm_SIM_AgeEtat = 0;
    
    /* 25/11/2026 - P/R : un seul pilote de l'impulsion au boot.
     * Aucun rearmement lors d'un reset logique GSM / UART.
     * Initialiser LAT avant ODC/TRIS pour eviter un front parasite. */
    if(!A7670_PR_BootStarted && !A7670_PR_RecoveryPending)
    {
        GSM_POK_IN = 1;      /* front haut initial, sortie push-pull */
        ODC_GSM_POK_IN = 0; /* Sortie push-pull validee au scope */
        TRIS_GSM_POK_IN = OUTPUT;
        A7670_PR_BootStarted = TRUE;
        A7670_PR_BootTick = TickGet();
        A7670_PR_BootPending = TRUE;
    }
    else
    {
        /* Ne pas modifier LATB13 si une impulsion est en cours.
         * En service, RB13 est garde bas apres sa liberation PWRKEY. */
        ODC_GSM_POK_IN = 0; /* Sortie push-pull validee au scope */
        TRIS_GSM_POK_IN = OUTPUT;
    }

    // detection carte SIM
    TRIS_GSM_SIM_DETECT = INPUT;

    // status du GSM
    TRIS_GSM_STATUS = INPUT;

    // data carrier detect
    TRIS_GSM_DCD = INPUT;
    TRIS_GSM_RI = INPUT;

    /* RF0/NRESET non cable: ne jamais piloter cette sortie pour le modem. */
    TRIS_GSM_RESET = INPUT;
   	
   	// alim sim900
   	TRIS_ALIM_GSM_CONTROL 	= OUTPUT;
   	ALIM_GSM_CONTROL		= 1;
   	
   	//
   	Gsm_AT_Start = FALSE;
   	Gsm_AT_Notif = FALSE;
   	
	//lancement procédure des commandes AT de configuration
	Gsm_Config_Type = GSM_CONFIG_GEN;
	// pointeur de config au init
	Gsm_Config_Ptr = 0;
	
	Gsm_Reseaux_Count = 0;
	
	Gsm_Req_Indicator_control_Test = FALSE;
	Gsm_Req_Indicator_control_Timeout = 0;
	Gsm_Req_Indicator_Control_Ptr = 0;

	Gsm_Req_Temp_Test = FALSE;
	Gsm_Req_Temp_Timeout = 0;
	Gsm_Req_Temp_Ptr = 0;
		
	Gsm_SMS_Req_Liste = FALSE;
	Gsm_SMS_Req_Liste_TimeOut = 0;
	
	Gsm_Info_Reseaux_Service_Force = FALSE;
				
}

/*****************************************************************************
* 
*		Type		:	procédure de reset du module GSM
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Reset()
{
    /* NRESET absent : secours par PEN si autorise. */
#if A7670G_USE_PEN_RECOVERY
    Gsm_Reset_SIM900_Request = TRUE;
#else
    Gsm_Reset_Req = TRUE; /* ne garantit pas redemarrage modem */
#endif
}

/*****************************************************************************
* 
*		Type		:	procédure de démarage du GSM
*		
*		commentaire	:	Il faut que POK_IN reste à 0 pendant au moins 2 secondes pendant que RESET à 1
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
/* Le demarrage et la reprise P/R sont pilotes exclusivement par
 * Gsm_Init()/Gsm_Process() et Gsm_Reset_SIM900().
 * Conserver cette entree utilisee par la logique GSM historique, sans
 * ecriture sur RB13 ni commande PEN supplementaire. */
void Gsm_PowerON()
{
    /* Aucun nouvel appui sur P/R. */
}

/*****************************************************************************
* 
*		Type		:   Envois d'une commande AT	
*		
*		commentaire	:	
*
*		Entrée		:	AT_Command : string de la commande AT à envoyer
*						AT_CmdType : type de commande AT à envoyer
*		Sortie		:	TRUE : commande AT a correctement été démaré
*						FALSE: commande AT en cour 
*                                
*****************************************************************************/
BOOL Gsm_AT_Envois(char *AT_Command, GSM_AT_TYPE AT_CmdType)
{
    int i;

    // Copie de la commande AT pour l'affichage dans Watch
    for(i = 0; i < 39 && AT_Command[i] != '\0'; i++)
    {
        GSM_Debug_Commande[i] = AT_Command[i];
    }
    GSM_Debug_Commande[i] = '\0';

    // Si aucune commande n'est en cours
    // et aucune rÃ©ponse n'a Ã©tÃ© reÃ§ue
    if(!Gsm_AT_Start && !Gsm_AT_Notif)
    {
        Gsm_AT_TimeOutPtr = 0;
        Gsm_AT_TimeOut = 0;

        // Attente nouveau rapport d'erreur
        Gsm_Error_Raport_New = TRUE;

        // Buffer UART vidÃ©
        UART_Buffer_Flush();

        Uart_Notif_Rx = FALSE;
        Uart_Notif_RxTimeout = 0;

        Gsm_AT_Start = TRUE;

        // Envoi de la commande AT
        if(UART1_Send_String(AT_Command))
        {
            Gsm_AT_TimeOut = 0;
            Gsm_AT_Type = AT_CmdType;
            GSM_Debug_AT_Envoyes++;
            Gsm_Health_CommandSent = TRUE;
            return TRUE;
        }
        else
        {
            Gsm_AT_Start = FALSE;
            UART1_Init();
            return FALSE;
        }
    }
    else
    {
        return FALSE;
    }
}


/*****************************************************************************
* 
*		Type		:	Traitement des notifications AT
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	TRUE : notification recu et traité
*						FALSE: aucune notification recu
*                                
*****************************************************************************/
BOOL Gsm_AT_Notification()
{

	// test si une commande est deja démaré
	if(Gsm_AT_Start)
	{
		switch(Gsm_AT_Type & 0xFFF0)
		{
	
			case GSM_RESP_TYPE_GENERAL :
				Gsm_AT_Gen_Notification(Gsm_AT_Type);
			break;
				
			case GSM_RESP_TYPE_RTCC :
				Gsm_AT_RTCC_Notification(Gsm_AT_Type);
			break;
				
			case GSM_RESP_TYPE_SMS :
				Gsm_AT_SMS_Notification(Gsm_AT_Type);
			break;
					
			case GSM_RESP_TYPE_INFO :
				Gsm_AT_Info_Notification(Gsm_AT_Type);
			break;			
		}
		// traitement process d'erreur
		Gsm_Error_Process();
	}
	if(Gsm_AT_Notif)
	{
        if(strstr((char*)Uart_Buffer_Rx, "OK") ||
           strstr((char*)Uart_Buffer_Rx, "ERROR"))
            Gsm_Health_Reply();
		Gsm_AT_TimeOut = 0;
		
		// signal la reponse traitée
		Gsm_AT_Notif = FALSE;	
		// pres pour envoyer une nouvelle commande AT
		Gsm_AT_Start = FALSE;
	
			
		return TRUE;
	}
	    
	return FALSE;		
}

/*****************************************************************************
* 
*		Type		:	Traitement des notifications AT general
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	TRUE : notification recu et traité
*						FALSE: aucune notification recu
*                                
*****************************************************************************/
void Gsm_AT_Gen_Notification(int CmdType)
{
	switch(CmdType)
	{
		// test reseaux du GSM
		case GSM_RESP_TYPE_INDICATOR_CONTROL_SIGNAL :
		case GSM_RESP_TYPE_INDICATOR_CONTROL_SERVICE :
		case GSM_RESP_TYPE_FORCE_CONTROL_SERVICE :
		    Gsm_Notif_Indicator_control(CmdType);
		break;

		// test température du GSM
		case GSM_RESP_TYPE_TEMP_OP :
		    Gsm_Notif_Temp(CmdType);
		break;
				
		// commande de configuration
		case GSM_RESP_TYPE_CONFIG_GEN :
			Gsm_Notif_Config_Gen();
		break;
		
		case GSM_RESP_TYPE_CONFIG_PIN_REQUEST:
		case GSM_RESP_TYPE_CONFIG_PIN_ENTER:
		case GSM_RESP_TYPE_CONFIG_PIN_UNLOCK:		
		    Gsm_AT_pin_Notification(CmdType);
		break;
		
		case GSM_RESP_TYPE_ERROR_REPPORT:
		    Gsm_Error_Repport(CmdType);		
		break;

        case GSM_RESP_TYPE_SIM_STATUS:
            Gsm_SIM_NotifEtat();
        break;
		
	}

}


/*****************************************************************************
* 
*		Type		:	Traitement process d'erreur
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Error_Process()
{
	if(!Gsm_Error_Raport_New)
		return;
	Gsm_Error_Raport_New = FALSE;
	
	Gsm_Resp_Str = strstr((char*)Gsm_Error_Raport_String, "ERROR:");
	if(Gsm_Resp_Str)
	{
		// test si erreur CME 10
		// carte sim non inséré
		Gsm_Resp_Str = strstr((char*)Gsm_Error_Raport_String, "CME ERROR: 10");
		if(Gsm_Resp_Str)
		{	
			// en case de d'erreur carte sim non inserrée, reset de la carte par watchdog
            /* Erreur SIM : ne jamais bloquer le PIC ni couper l'I2C.
             * L'automate AT signale deja l'erreur; surveillance GSM separee. */
            GSM_Debug_AT_Echecs++;
		}
		// test si erreur CME 13
		// carte sim faillure
		Gsm_Resp_Str = strstr((char*)Gsm_Error_Raport_String, "CME ERROR: 13");
		if(Gsm_Resp_Str)
		{	
			// en case de d'erreur carte sim non inserrée, reset de la carte par watchdog
            /* Erreur SIM : ne jamais bloquer le PIC ni couper l'I2C.
             * L'automate AT signale deja l'erreur; surveillance GSM separee. */
            GSM_Debug_AT_Echecs++;
		}
	}
				
}

/*****************************************************************************
* 
*		Type		:	Test reseaux du Gsm
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Notif_Indicator_control(int cmdType)
{
	int		i, j, k;
	
	Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, "\r\nOK\r\n");
	if(Gsm_Resp_Str)
	{	
		if(cmdType == GSM_RESP_TYPE_INDICATOR_CONTROL_SIGNAL)
		{
			i = 0;
			while(Uart_Buffer_Rx[i] != ' ')
				i++;
			i++;
			j = 0;
			while(Uart_Buffer_Rx[i] != ',')
			{
				Uart_Buffer_Rx[j] = Uart_Buffer_Rx[i];
				Uart_Buffer_Rx[j+1] = 0x00; 
				i++;
				j++;
			}
			j = atoi(Uart_Buffer_Rx);
			
			Gsm_Info_Reseaux_Signal = 0;
			
			if( j >= 2 && j < 10)
				Gsm_Info_Reseaux_Signal = 1;
			if( j >= 10 && j < 15)
				Gsm_Info_Reseaux_Signal = 2;
			if( j >= 15 && j <20)
				Gsm_Info_Reseaux_Signal = 3;
			if( j >= 20 && j <= 31)
				Gsm_Info_Reseaux_Signal = 4;
				
			goto Gsm_Notif_Indicator_control_end;												
		}
		if(cmdType == GSM_RESP_TYPE_INDICATOR_CONTROL_SERVICE)
		{
			for(i=0 ; i<sizeof(Gsm_Info_Reseaux_Service_Nom) ; i++)
				Gsm_Info_Reseaux_Service_Nom[i] = 0x00;
			Gsm_Info_Reseaux_Service = FALSE;
			
			i = j = 0;
			while(Uart_Buffer_Rx[i] != 0x00)
			{
				if(Uart_Buffer_Rx[i] == ',')
					j++;
				if(j == 2)
					break;
				if(i > strlen(Uart_Buffer_Rx))
					goto Gsm_Notif_Indicator_control_end;
				i++;
			}
			i += 2;
			j = 0;
			while(Uart_Buffer_Rx[i] != '"')
			{
				Gsm_Info_Reseaux_Service_Nom[j] = Uart_Buffer_Rx[i];
				if(i > strlen(Uart_Buffer_Rx))
					goto Gsm_Notif_Indicator_control_end;
				i++;
				j++;
			}
			//if(strlen(Gsm_Info_Reseaux_Service_Nom) > 0)
				Gsm_Info_Reseaux_Service = TRUE;
				
			goto Gsm_Notif_Indicator_control_end;			
		}
		
		if(cmdType == GSM_RESP_TYPE_FORCE_CONTROL_SERVICE)
		{
			for(i=0 ; i<sizeof(Gsm_Info_Reseaux_Service_Nom) ; i++)
				Gsm_Info_Reseaux_Service_Nom[i] = 0x00;
			Gsm_Info_Reseaux_Service = FALSE;
			
			i = j = 0;
			while(Uart_Buffer_Rx[i] != 0x00)
			{
				if(Uart_Buffer_Rx[i] == ',')
					j++;
				if(j == 2)
					break;
				if(i > strlen(Uart_Buffer_Rx))
					goto Gsm_Notif_Indicator_control_end;
				i++;
			}
			i += 2;
			j = 0;
			while(Uart_Buffer_Rx[i] != '"')
			{
				Gsm_Info_Reseaux_Service_Nom[j] = Uart_Buffer_Rx[i];
				if(i > strlen(Uart_Buffer_Rx))
					goto Gsm_Notif_Indicator_control_end;
				i++;
				j++;
			}
			//if(strlen(Gsm_Info_Reseaux_Service_Nom) > 0)
				Gsm_Info_Reseaux_Service = TRUE;
				
			Gsm_Info_Reseaux_Service_Force = FALSE;	
			
			goto Gsm_Notif_Indicator_control_end2;
		}	
Gsm_Notif_Indicator_control_end:

		// si il n'y a pas de connexion au service, demandé le connexion forcée
		if(!Gsm_Info_Reseaux_Service && cmdType == GSM_RESP_TYPE_INDICATOR_CONTROL_SERVICE)
			Gsm_Info_Reseaux_Service_Force = TRUE;
			
		Gsm_Req_Indicator_Control_Ptr++;
		
Gsm_Notif_Indicator_control_end2:
		Gsm_AT_Notif = TRUE;
	}
	else
	{
		// si aucun reset en cour
		if(!Gsm_Reset_Req && cmdType != GSM_RESP_TYPE_FORCE_CONTROL_SERVICE)
		{
			Gsm_Info_Reseaux_Service = FALSE;
			Gsm_Info_Reseaux_Signal = 0;
			
			// demande de test du reseaux gsm
			Gsm_Req_Indicator_control_Test = FALSE;
			Gsm_Req_Indicator_control_Timeout = 0;
			Gsm_Req_Indicator_Control_Ptr = 0;
						
			Gsm_Reset_Req = TRUE;
		}	
		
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
*		Type		:	Test Température GSM et battery GSM
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/

void Gsm_Notif_Temp(int cmdType)
{
    char *p;

    if(cmdType != GSM_RESP_TYPE_TEMP_OP)
        return;

    // Reponse complete recue
    if(strstr((char*)Uart_Buffer_Rx, "\r\nOK\r\n") != NULL)
    {
        p = strstr((char*)Uart_Buffer_Rx, "+CPMUTEMP:");

        if(p != NULL)
        {
            p += 10;  // Longueur de "+CPMUTEMP:"

            while(*p == ' ' || *p == '\t')
                p++;

            if((*p >= '0' && *p <= '9') ||
               *p == '-' || *p == '+')
            {
                Gsm_Temp_Op = atof(p);
            }
        }

        Gsm_Req_Temp_Ptr++;
        Gsm_AT_Notif = TRUE;
        return;
    }

    // Reponse d'erreur du modem
    if(strstr((char*)Uart_Buffer_Rx, "ERROR") != NULL)
    {
        Gsm_Req_Temp_Ptr++;
        Gsm_AT_Notif = TRUE;
        return;
    }
}


/*****************************************************************************
* 
*		Type		:	Traitement Notification configuration
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Notif_Config_Gen()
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
*		Type		:	Traitement Notification code pin
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_AT_pin_Notification(int type)
{
	if(type == GSM_RESP_TYPE_CONFIG_PIN_REQUEST)
	{
        /* Le controle initial AT+CPIN? renseigne deja l'interface Web. */
        Gsm_SIM_LireReponse();
		Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, "\r\nOK\r\n");
		if(Gsm_Resp_Str)
		{
			// signal la bonne reception de la reponse AT
			Gsm_AT_Notif = TRUE;
			
			if(strstr((char*)Uart_Buffer_Rx, "SIM PIN"))
				Gsm_Config_Ptr++;
			else
				Gsm_Config_Ptr+=3;					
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
	
	if(type == GSM_RESP_TYPE_CONFIG_PIN_ENTER)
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
			
			//on signal le code pin incorrect
			Gsm_CodePinError = TRUE;
				
		}
	}
	if(type == GSM_RESP_TYPE_CONFIG_PIN_UNLOCK)
	{
		Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, "\r\nOK\r\n");
		if(Gsm_Resp_Str)
		{
			Gsm_CodePinError = FALSE;
			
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
	
	
					
}

/*****************************************************************************
* 
*		Type		:	Initialisation général du Gsm
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_General_Init()
{
	// CODE PIN
	// test si commande pin demandé ?
	if(Gsm_Config_Ptr == 0)
		// deactive les réponses complexe de commandes AT 
		Gsm_AT_Envois("AT+CPIN?", GSM_RESP_TYPE_CONFIG_PIN_REQUEST);	
	if(Gsm_Config_Ptr == 1)
	{
		sprintf(Gsm_Buffer1, "AT+CPIN=%s", Gsm_CodePin);
		Gsm_AT_Envois(Gsm_Buffer1, GSM_RESP_TYPE_CONFIG_PIN_ENTER);
	}
	if(Gsm_Config_Ptr == 2)
	{
		sprintf(Gsm_Buffer1, "AT+CLCK=\"SC\",0,\"%s\"", Gsm_CodePin);
		Gsm_AT_Envois(Gsm_Buffer1, GSM_RESP_TYPE_CONFIG_PIN_UNLOCK);
	}
		//
	if(Gsm_Config_Ptr == 3)
		// deactive les réponses complexe de commandes AT 
		Gsm_AT_Envois("AT+CMEE=1", GSM_RESP_TYPE_CONFIG_GEN);
	if(Gsm_Config_Ptr == 4)
		Gsm_AT_Envois("AT+CRC=0", GSM_RESP_TYPE_CONFIG_GEN);
	if(Gsm_Config_Ptr == 5)
		Gsm_AT_Envois("AT+CSCS=\"GSM\"", GSM_RESP_TYPE_CONFIG_GEN);
	if(Gsm_Config_Ptr == 6)
		Gsm_AT_Envois("AT+CCLK?", GSM_RESP_TYPE_RTCC_READ);	
	if(Gsm_Config_Ptr == 7)
		Gsm_AT_Envois("AT+CSCLK=0", GSM_RESP_TYPE_CONFIG_GEN);			
	
	if(Gsm_Config_Ptr == 8)
    	Gsm_AT_Envois("AT+IFC=0,0",
                  GSM_RESP_TYPE_CONFIG_GEN);

	if(Gsm_Config_Ptr == 9)
    	Gsm_AT_Envois("AT+COPS=3,0",
                  GSM_RESP_TYPE_CONFIG_GEN);

	if(Gsm_Config_Ptr > 9)
	{
    	Gsm_Req_Indicator_control_Test = TRUE;

    	Gsm_Config_Ptr = 0;
    	Gsm_Config_Type = GSM_CONFIG_SMS;
	}

}


/*****************************************************************************
* 
*		Type		:	Lecture température
*		
*		commentaire	:							
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/

void Gsm_Temp()
{
    if(Gsm_Req_Temp_Ptr == 0)
    {
        Gsm_AT_Envois("AT+CPMUTEMP",
                      GSM_RESP_TYPE_TEMP_OP);
    }

    if(Gsm_Req_Temp_Ptr > 0)
    {
        Gsm_Req_Temp_Ptr = 0;
        Gsm_Req_Temp_Test = FALSE;
    }
}

	
/*****************************************************************************
* 
*		Type		:	Lecture etat du reseaux (signal et service)
*		
*		commentaire	:	AT+CSQ						-> etat du signal	
*						>= 2 & < 10					-> 1/4
*						>= 10 & < -15				-> 2/4
*						>= 15 & < -20				-> 3/4
*						>= 20 & <= 31				-> 4/4
*						99							-> inconnu ou 0/4							
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Signal_Indicator_Control()
{
	//connexion au service	
	if(Gsm_Req_Indicator_Control_Ptr == 0)
		Gsm_AT_Envois("AT+CSQ", GSM_RESP_TYPE_INDICATOR_CONTROL_SIGNAL);		
	// qualité du signal
	if(Gsm_Req_Indicator_Control_Ptr == 1)
		Gsm_AT_Envois("AT+COPS?", GSM_RESP_TYPE_INDICATOR_CONTROL_SERVICE);
		
	if(Gsm_Req_Indicator_Control_Ptr > 1)
	{
		Gsm_Req_Indicator_Control_Ptr = 0;
		
		// demande la synchro des leds si le signal est différent du précédent
		if(AlimReseauxTest && Gsm_Info_Reseaux_Service && Gsm_Info_Reseaux_Signal_Save != Gsm_Info_Reseaux_Signal)
		{
			Gsm_Info_Reseaux_Signal_Save = Gsm_Info_Reseaux_Signal;
			Gsm_Info_Reseaux_Init = TRUE;
		}
			
		Gsm_Req_Indicator_control_Test = FALSE;
				
	}	
}

/*****************************************************************************
* 
*		Type		:	Status repport d'erreur
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Error_Repport()
{

	Gsm_Resp_Str = strstr((char*)Uart_Buffer_Rx, "\r\nOK\r\n");
	if(Gsm_Resp_Str)
	{
	
		strcpy(Gsm_Error_Raport_String, (char*)Uart_Buffer_Rx);
		// signal la bonne reception de la reponse AT
		Gsm_AT_Notif = TRUE;
				
		Gsm_Error_Repport_Req = FALSE;	
				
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
*		Type		:	Timer Gsm
*		
*		commentaire	: 	Fonction appelée dans le main (timer) toutes les secondes	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Timer()
{
    A7670_Seconds++; /* Called once per second from Main.c */
    Gsm_Health_OneSecond();
    /* Verification SIM toutes les 5 minutes, sans solliciter l'UART en ISR.
     * Apres 15 minutes sans nouvel etat fiable, afficher INCONNUE. */
    if(Gsm_SIM_DelaiInterrogation < 300)
        Gsm_SIM_DelaiInterrogation++;
    if(Gsm_SIM_AgeEtat < 901)
        Gsm_SIM_AgeEtat++;
    if(Gsm_SIM_AgeEtat >= 900)
        Gsm_SIM_Etat = GSM_SIM_INCONNUE;
    if(!ALIM_GSM_CONTROL || !GSM_STATUS)
        Gsm_SIM_Etat = GSM_SIM_INCONNUE;

    /* Laisser le serveur HTTP terminer sa reponse avant de couper PEN. */
    if(Gsm_Manual_Reboot_Request && Gsm_Manual_ReplyDelay < 2)
        Gsm_Manual_ReplyDelay++;	
    // Disponibilite SIM telle que configuree pour la porteuse A7670G
	if(!A7670G_SIM_ABSENT)
	{
	        // Perte de reseau : compteur informatif, pas de reset du modem.
		if(!Gsm_Info_Reseaux_Service)
		{
			Gsm_Timer_ReInit++;
			// si plus de 2 min
			if(Gsm_Timer_ReInit > 180)
			{
				// demande de reset 
				/* Resaeau abscent : aucune reinitialisation automatique
				if(!Gsm_Reset_Req)
					Gsm_Reset_Req = TRUE; */
				
				Gsm_Timer_ReInit = 0;
			}
		}
		else
			Gsm_Timer_ReInit = 0;
			
	}
	else
		Gsm_Timer_ReInit = 0;
	
	
    // Redemarrage quotidien laisse desactive pour préserver le fonctionnement valide.
#if A7670G_DAILY_POWER_CYCLE
	if(!Gsm_Reset_SIM900_Request)
	{
		Gsm_Reset_SIM900_TimeOut++;
		// 60 * 60 * 24 = 86400 secondes (1.0166 = 1)
		if(Gsm_Reset_SIM900_TimeOut > 87782)
		{
			Gsm_Reset_SIM900_TimeOut = 0;
			Gsm_Reset_SIM900_Request = TRUE;
		}
	}
#endif
    /* Indispensable meme si l'auto-redemarrage quotidien est desactive. */
    if(Gsm_Reset_SIM900_Request && !ALIM_GSM_CONTROL)
        Gsm_Reset_SIM900_Shutdown_Timer++;

	// Timeout error repport
	/*Gsm_Error_Repport_Count++;
	if(Gsm_Error_Repport_Count > 10 && !Gsm_Error_Repport_Req)
	{
		Gsm_Error_Repport_Req = TRUE;
		Gsm_Error_Repport_Count = FALSE;
	}*/	
}
	

/*****************************************************************************
* 
*		Type		:	Processus Gsm
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Process()
{
    /* 25/11/2026 - Une seule impulsion au boot complet.
     * Fin pilotee depuis la boucle principale, sans attente bloquante.
     * Apres le front descendant RB13, ne plus re-armer ce pulse. */
    if(A7670_PR_BootPending)
    {
        if((DWORD)(TickGet() - A7670_PR_BootTick) <
           (DWORD)(((DWORD)(TICK_SECOND / 1000UL)) *
                   (DWORD)A7670G_PWRKEY_HOLD_LOW_MS))
            return;

        GSM_POK_IN = 0;
        A7670_PR_BootPending = FALSE;
        A7670_PR_KeepLow = TRUE;
    }

    /* 25/11/2026 - Pendant la coupure et les 130 ms, seul
     * Gsm_Reset_SIM900() peut piloter P/R. I2C reste gere par Main.c. */
    if(Gsm_Reset_SIM900_Request)
    {
        Gsm_Reset_SIM900();
        return;
    }

	if(ALIM_GSM_CONTROL)
	{
		// si le module GSM Fonctionne correctement
		if(GSM_STATUS)
		{
			// si il y a une carte sim présente
			if(!A7670G_SIM_ABSENT)
			{
				// test si toute les inits sont terminées
				// si l'init n'as pas encore été fais
				if(Gsm_Config_Type != GSM_CONFIG_NULL)
				{
					// procédure de configuration général terminée ?
					if(Gsm_Config_Type == GSM_CONFIG_GEN)
						Gsm_General_Init();
		
					// procédure de configuration sms terminée ?
					if(Gsm_Config_Type == GSM_CONFIG_SMS)
						Gsm_SMS_Init();
					// information récupéré ?
					if(Gsm_Config_Type == GSM_CONFIG_INFO)
						Gsm_Info_Init();
				}
				else
				{
					// traitement des requetes gsm
					Gsm_Process_Request();
					// processus sms
					Gsm_SMS_Process();
				}
			}
		}
		else
		{
			// TEMP TEST COMMANDE AT TIMEOUT > 10 //////////////////////////////////////////////////
			/// inc canal 2
		/*	I2C_Master_Send_Repeteur("SF0E000000464010000P", 0, 0); */
			///////////////////////////////////////////////////////////////////////////	
			
			// reset du module GSM
			//Gsm_Reset();
			// procédure de démarage du GSM
			Gsm_PowerON();
		}
		
		if(!Gsm_CodePinError)
		{
			
			// 
			if(Uart_Notif_RxTimeout > 90 && Gsm_AT_Start && !Uart_Notif_Rx)
			{
				Gsm_ErreurBuffer();
				
				if(!Gsm_AT_Notification())
				{
					// reset du module GSM (gros reset)
					Gsm_AT_Notif_Err_Ptr++;
					if(Gsm_AT_Notif_Err_Ptr > 10)
					{
						Gsm_AT_Notif_Err_Ptr = 0;
						if(!Gsm_Reset_Req)
							Gsm_Reset_Req = TRUE;
					}
				}
				else
					Gsm_AT_Notif_Err_Ptr = 0;
					
				Uart_Notif_Rx = TRUE;
				Uart_Notif_RxTimeout = 0;	
			}
		}
		
		if(Gsm_AT_TimeOutPtr > 10)
		{	
			Gsm_AT_TimeOutPtr = 0;
			Gsm_Reset_AT = TRUE;
			
			// bloc d'activation de pile
			AlimPileBloc = TRUE;			
		}
		// demande de reset
		if(Gsm_Reset_Req || Gsm_Reset_AT)
		{
	
			LED_GSM_RES1 = 0;Nop();
			LED_GSM_RES2 = 0;Nop();
			LED_GSM_RES3 = 0;Nop();
			LED_GSM_RES4 = 0;Nop();
			LED_GSM_SIGNAL_SERV = 0;Nop();
						
			// reset du module GSM
			Gsm_Info_Reseaux_Signal = 0;
			Gsm_Info_Reseaux_Service = FALSE;
			
			Gsm_Req_Indicator_control_Test = TRUE;
			
			// signal la reponse traitée
			Gsm_AT_Notif = FALSE;	
			// pres pour envoyer une nouvelle commande AT
			Gsm_AT_Start = FALSE;
			//
			Gsm_AT_SMS_Send = FALSE;
							
	
            /* Les anciens resets logiques ne doivent plus demander PEN. */
            /* Recuperation logique historique uniquement. Une demande PEN
             * automatique doit venir EXCLUSIVEMENT de Gsm_Health_OneSecond(). */
            Gsm_PowerON();
            UART1_Init();
            Gsm_Init();
					
			// demande de reset effectuée
			Gsm_Reset_Req = FALSE;
			
			Gsm_Reset_AT = FALSE;
		}
				
	}
	
    /* Le manuel prime. La recuperation auto ne touche jamais au PIC. */
    if(Gsm_Manual_Reboot_Request && Gsm_Manual_ReplyDelay >= 2)
    {
        Gsm_Recovery_IsManual = TRUE;
        Gsm_Reset_SIM900_Request = TRUE;
        Gsm_Recovery_Auto_Request = FALSE;
    }
    else if(Gsm_Recovery_Auto_Request && !Gsm_Reset_SIM900_Request)
    {
#if A7670G_AUTO_RECOVERY
        GSM_Debug_Simulation_Panne = 0;  /* pour debug panne*/
        Gsm_Recovery_IsManual = FALSE;
        Gsm_Reset_SIM900_Request = TRUE;
        Gsm_Recovery_Auto_Request = FALSE;
        Gsm_Health_LastRecovery = A7670_Seconds;
        Gsm_Health_AlreadyRecovered = TRUE;
        GSM_Debug_Recovery_Auto++;
#else
        Gsm_Recovery_Auto_Request = FALSE;
#endif
    }

    if(Gsm_Reset_SIM900_Request)
        Gsm_Reset_SIM900();
		
	
	

}


/*****************************************************************************
* 
*       Type        :   Traitement Reset alim du A7670G
*       
*       commentaire :   Sequence corrigee pour la porteuse Freestrong :
*                       - coupure PEN
*                       - maintien P/R (PWRKEY) a 0 pendant la coupure
*                       - remise PEN a 1
*                       - maintien P/R a 0 encore 130 ms
*                       - relachement P/R a 1
*
*                       Cette sequence reproduit le demarrage constate
*                       lorsque le PIC redemarre aussi.
*
*       Entree      :   NULL
*       Sortie      :   NULL
*                                
*****************************************************************************/
/* 25/11/2026 - Reaffirmer le mode electrique de RB13 a CHAQUE
 * tentative de recuperation GSM. Un premier testPanne fonctionne,
 * mais un test suivant a montre une impulsion ~1 V / 132 us :
 * verifier la configuration a chaque cycle, pas seulement au boot.
 * LATB13 n'est pas modifie ici : aucun front P/R supplementaire.
 * La broche RB13 commande l'entree d'un inverseur Freestrong.
 * Aucun delai ni interruption supplementaire (I2C preserve).
 */
static void A7670_PR_ReassertOutput(void)
{
    ODC_GSM_POK_IN = 0;      /* 0 = push-pull (jamais open drain) */
    TRIS_GSM_POK_IN = OUTPUT;/* 0 = sortie numerique */
}

void Gsm_Reset_SIM900()
{
    DWORD elapsedTicks;

    /* Meme si Gsm_Init() a deja ete appele, verifier RB13 avant
     * chaque phase du nouveau cycle PEN. Ne pas modifier LATB13. */
    A7670_PR_ReassertOutput();

    /* 25/11/2026 - Etape finale, non bloquante (TickGet TCP/IP).
     * Seule cette fonction commande RB13 pendant la recuperation. */
    if(A7670_PR_RecoveryPending)
    {
        elapsedTicks = (DWORD)(TickGet() - A7670_PR_RecoveryTick);

        /* 25/11/2026 - Attendre que la porteuse soit alimentee.
         * Laisser RB13 a 0 jusque-la, puis produire un vrai front montant.
         * La duree 20 ms est experimentale: validation au scope. */
        if(A7670_PR_WaitRise)
        {
            if(elapsedTicks <
               ((DWORD)(TICK_SECOND / 1000UL) *
                (DWORD)A7670G_PWRKEY_START_DELAY_MS))
                return;

            /* Important sur le 2e testPanne : maintenir le pilotage fort. */
            A7670_PR_ReassertOutput();
            GSM_POK_IN = 1;   /* front montant RB13 => PWRKEY bas */
            A7670_PR_WaitRise = FALSE;
            A7670_PR_RecoveryTick = TickGet();
            return;
        }

        /* Maintenir RB13 haut pendant 130 ms, sans attente bloquante. */
        if(elapsedTicks <
           ((DWORD)(TICK_SECOND / 1000UL) *
            (DWORD)A7670G_PWRKEY_HOLD_LOW_MS))
            return;

        /* Front descendant RB13, liberation PWRKEY mesuree au scope. */
        GSM_POK_IN = 0;
        A7670_PR_RecoveryPending = FALSE;
        A7670_PR_KeepLow = TRUE;

        Gsm_Reset_SIM900_Shutdown_Timer = 0;
        Gsm_Reset_SIM900_Request = FALSE;
        Gsm_Health_Grace = 0;
        GSM_Debug_Silence_Secondes = 0;
        GSM_Debug_Health_Alarme = 0;
        Gsm_Health_CommandSent = FALSE;
        Gsm_AT_TimeOutPtr = 0;
        Gsm_AT_Notif_Err_Ptr = 0;
        Gsm_AT_SMS_Send_Timeout = 0;
        Gsm_Info_Reseaux_Service = FALSE;
        Gsm_Info_Reseaux_Signal = 0;

        UART1_Init();
        Gsm_Init(); /* Ne modifie plus RB13 quand KeepLow est actif. */
        Gsm_Recovery_IsManual = FALSE;
        return;
    }

    /* Etape 1 : coupure PEN de 60 s, sans bloquer le programme. */
    if(ALIM_GSM_CONTROL)
    {
        /* Pendant la coupure RB13=0, puis front montant juste APRES PEN. */
        GSM_POK_IN = 0;
        U1STAbits.UTXEN = 0;
        U1MODEbits.UARTEN = 0;
        UART_TX_TRIS = INPUT;
        TRIS_UART_DTR = INPUT;
        UART_TRIS_RTS = INPUT;
        UART_TRIS_CTS = INPUT;
        Gsm_AT_Start = FALSE;
        Gsm_AT_Notif = FALSE;
        Gsm_AT_SMS_Send = FALSE;
        Gsm_AT_SMS_Send_Valider = FALSE;
        ALIM_GSM_CONTROL = 0;
        Gsm_Reset_SIM900_Shutdown_Timer = 0;
        Gsm_Info_Reseaux_Service = FALSE;
        Gsm_Info_Reseaux_Signal = 0;
        return;
    }

    /* Etape 2 : fin de la coupure PEN. */
    if(Gsm_Reset_SIM900_Shutdown_Timer >= A7670G_PEN_OFF_SECONDS)
    {
        if(Gsm_Recovery_IsManual)
        {
            /* INCHANGE : reboot HTTP par watchdog, PEN reste bas. */
            Gsm_Manual_Reboot_Request = FALSE;
            Gsm_Manual_ReplyDelay = 0;
            Gsm_Reset_SIM900_Request = FALSE;
            GSM_Debug_Recovery_Manuel++;
            mainRebootTimer = 0;
            mainReboot = TRUE;
            return;
        }

        /* Mesure Freestrong : PEN monte, puis RB13 monte juste apres.
         * RB13=1 abaisse PWRKEY ; RB13=0 le libere apres 130 ms. */
        GSM_POK_IN = 0;
        ALIM_GSM_CONTROL = 1;
        /* Le front montant RB13 sera produit dans l'etape suivante,
         * apres stabilisation de VBAT, pas immediatement apres PEN. */
        A7670_PR_RecoveryTick = TickGet();
        A7670_PR_WaitRise = TRUE;
        A7670_PR_RecoveryPending = TRUE;
    }
}
/*****************************************************************************
* 
*		Type		:	Traitement des requetes Gsm
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Process_Request()
{
    /* Cette verification n'interrompt jamais SMS ou commande AT.
     * Si une commande est bloquee, son timeout existant reste responsable
     * de liberer l'automate. Aucun appel AT depuis HTTP ni ISR. */
    /* Reseau absent : controle SIM toutes les 30 s au lieu de 300 s.
     * Cette interrogation reste non bloquante et n'interrompt pas les SMS. */
    if((Gsm_SIM_DelaiInterrogation >= 300 ||
       (!Gsm_Info_Reseaux_Service && Gsm_SIM_DelaiInterrogation >= 30)) &&
       !Gsm_Manual_Reboot_Request &&
       !Gsm_Reset_SIM900_Request &&
       !Gsm_AT_Start && !Gsm_AT_Notif &&
       !Gsm_AT_SMS_Send && !Gsm_AT_SMS_Send_Valider)
    {
        if(Gsm_AT_Envois("AT+CPIN?", GSM_RESP_TYPE_SIM_STATUS))
        {
            Gsm_SIM_DelaiInterrogation = 0;
            return;
        }
    }

	
	    // Test temporaire du centre SMS A7670G
    if(GSM_Debug_AT_Test_Envoye == 0 &&
       !Gsm_AT_Start &&
       !Gsm_AT_Notif &&
       !Gsm_AT_SMS_Send &&
       !Gsm_AT_SMS_Send_Valider &&
       Gsm_Info_Reseaux_Service)
    {
      /*  if(Gsm_AT_Envois("AT+SIMCOMATI",
                         GSM_RESP_TYPE_ERROR_REPPORT))
        {
            GSM_Debug_AT_Test_Envoye = 1;
        } */
    }
	
	
		
	// test si le hilo dois effectué un Indicator control
	if(Gsm_Req_Indicator_control_Test && !Gsm_AT_SMS_Send)
	{
		Gsm_Signal_Indicator_Control();
	}
	// test si le hilo dois effectué un Indicator control
	if(Gsm_Req_Temp_Test && !Gsm_AT_SMS_Send)
	{
		Gsm_Temp();
	}
	
	// demande de connexion service forcé
	/* Laisser le modem gerer automatiquement la recherche réseau 
	if(Gsm_Info_Reseaux_Service_Force)
		Gsm_AT_Envois("AT+COPS=0,0", GSM_RESP_TYPE_FORCE_CONTROL_SERVICE); */
		Gsm_Info_Reseaux_Service_Force = FALSE;

}

/*****************************************************************************
* 
*		Type		:	Traitement du buffer gsm
*		
*		commentaire	:	en cas de désynchro des informations on essaye de réorganiser le buffer
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
/* 02/12/2026 - Rotation EN PLACE du buffer (inversions successives).
 * L'ancienne version copiait dans Buffer[256] sans zero final puis
 * utilisait strlen(Buffer) : ecriture hors tableau (Uart_Buffer_Rx fait
 * 5000 octets) et sprintf avec les donnees du modem comme format.
 * Meme resultat attendu : la partie qui commence par "AT+" est placee
 * en tete, la partie precedente est remise a la suite. */
static void Gsm_Buffer_Inverser(char *buf, int debut, int fin)
{
	char	c;

	while(debut < fin)
	{
		c = buf[debut];
		buf[debut] = buf[fin];
		buf[fin] = c;
		debut++;
		fin--;
	}
}

BOOL Gsm_ErreurBuffer()
{
	int		i, len;
	char	*rx;
	char	*p;

	rx = (char*)Uart_Buffer_Rx;
	p = strstr(rx, "AT+");

	/* pas de "AT+" ou deja en tete : rien a reorganiser */
	if(p == NULL || p == rx)
		return FALSE;

	len = (int)strlen(rx);
	i = (int)(p - rx);

	/* rotation a gauche de i caracteres, sans buffer intermediaire */
	Gsm_Buffer_Inverser(rx, 0, i - 1);
	Gsm_Buffer_Inverser(rx, i, len - 1);
	Gsm_Buffer_Inverser(rx, 0, len - 1);
	return TRUE;
}

/*****************************************************************************
* 
*		Type		:	Buffer flush
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Buffer_Flush()
{
	int	i;
	for(i=0 ; i<sizeof(Gsm_Buffer1) ; i++)
	{
		Gsm_Buffer1[i] = 0x00;
		Gsm_Buffer2[i] = 0x00;
	}
}

