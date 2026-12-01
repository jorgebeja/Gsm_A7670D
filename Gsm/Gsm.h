/*****************************************************************************
 * Projet             : Cired GSM - passerelle PIC24 / A7670G
 * Materiel           : PIC24EP256GP206, CC-MCore-A7670G-LABE
 * Compilation        : MPLAB IDE 8.92 / MPLAB C30 3.31 (syntaxe C89)
 * Mise a jour        : 15/11/2026
 * Historique         :
 *   2010-2018 : version historique SIM900 (commentaires conserves au besoin).
 *   2026      : migration A7670G, AT+CPMUTEMP, operateur en texte,
 *               temporisations SMS 50/52 s, suppression reboot quotidien.
 *   19/11/26  : etat SIM logiciel via AT+CPIN? au demarrage puis
 *               interrogation toutes les 300 s, sans contact RB9.
 *               HTTPPrint_gsm_sim conserve le protocole existant.
 *   15/11/26  : commande Web reboot manuel distincte, surveillance des
 *               reponses AT et de l'automate, compteurs de diagnostic,
 *               recuperation PEN automatique optionnelle et temporisee.
 * Note : la configuration stable 65 h conserve AUTO_RECOVERY=0 par defaut.
 *****************************************************************************/



#ifndef GSM_H

/*****************************************************************************
*
* 	Nom du projet:       	Cired Gsm
* 	Nom du fichier:			Gsm.h
*	Fichier dépendant:		Main.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		28 septembre 2010
* 	Derniere modification:	
*
*****************************************************************************/

// Variables

// enumération du type de commande AT possible
typedef enum
{
	GSM_RESP_TYPE_NULL					= 0x0000,
	
	GSM_RESP_TYPE_GENERAL				= 0x0010,
	
	GSM_RESP_TYPE_INDICATOR_CONTROL_SIGNAL,
	GSM_RESP_TYPE_INDICATOR_CONTROL_SERVICE,
	GSM_RESP_TYPE_FORCE_CONTROL_SERVICE,
	GSM_RESP_TYPE_TEMP_OP,
						
	GSM_RESP_TYPE_CONFIG_GEN,
	GSM_RESP_TYPE_CONFIG_STATUS,
	GSM_RESP_TYPE_CONFIG_PIN_REQUEST,	
	GSM_RESP_TYPE_CONFIG_PIN_ENTER,
	GSM_RESP_TYPE_CONFIG_PIN_UNLOCK	,
	GSM_RESP_TYPE_ERROR_REPPORT,		
	GSM_RESP_TYPE_SIM_STATUS, /* Controle periodique AT+CPIN? */
		
	GSM_RESP_TYPE_CALL					= 0x0020,
	GSM_RESP_TYPE_CALL_TX_CONNECT,
	GSM_RESP_TYPE_CALL_RX_NOTIF,
	GSM_RESP_TYPE_CALL_RX_CONNECT,
	GSM_RESP_TYPE_CALL_TX_RX_CLOSE,
	GSM_RESP_TYPE_CALL_CONFIG,
	
	GSM_RESP_TYPE_RTCC					= 0x0030,
	GSM_RESP_TYPE_RTCC_READ,
	GSM_RESP_TYPE_RTCC_WRITE,
	
	GSM_RESP_TYPE_SMS					= 0x0040,
	GSM_RESP_TYPE_SMS_CONFIG,
	GSM_RESP_TYPE_SMS_READ_NOTIF,
	GSM_RESP_TYPE_SMS_READ,
	GSM_RESP_TYPE_SMS_LIST,
	GSM_RESP_TYPE_SMS_DELETE,
	GSM_RESP_TYPE_SMS_SEND_NOTIF,
	GSM_RESP_TYPE_SMS_SEND,
	
	GSM_RESP_TYPE_INFO					= 0x0060,
	GSM_RESP_TYPE_INFO_IMEI,
	GSM_RESP_TYPE_INFO_VERSION_ID,		
				
}GSM_AT_TYPE;

/* Etat SIM renvoye par AT+CPIN? ; ne pas confondre absent et inconnu.
 * 0=inconnue, 1=READY, 2=PIN, 3=PUK, 4=absente.
 * HTTP conserve 1 (SIM detectee) / 0 (autre etat) pour compatibilite. */
#define GSM_SIM_INCONNUE 0
#define GSM_SIM_READY    1
#define GSM_SIM_PIN      2
#define GSM_SIM_PUK      3
#define GSM_SIM_ABSENTE  4
extern volatile unsigned char Gsm_SIM_Etat;

// information sur le type de commande AT envoyé
extern	GSM_AT_TYPE		Gsm_AT_Type;

// timeout T = 50 * T2period(20ms) = 1000ms
#define	GSM_AT_TIMEOUT	100
extern	int				Gsm_AT_TimeOut;
extern	int				Gsm_AT_TimeOutPtr;

extern	BOOL			Gsm_AT_Start;
extern	BOOL			Gsm_AT_Notif;
extern	BOOL			Gsm_AT_SMS_Send;
extern	BOOL			Gsm_AT_SMS_Send_Valider;
extern 	int				Gsm_AT_SMS_Send_Timeout;

// enumération des config gsm
typedef enum
{
	GSM_CONFIG_NULL					= 0x0000,
	GSM_CONFIG_GEN,		
	GSM_CONFIG_SMS,
	GSM_CONFIG_INFO	
	
}GSM_CONFIG_TYPE;

// Init Gsm
extern	GSM_CONFIG_TYPE	Gsm_Config_Type;
// pointeur de config au init
extern	int				Gsm_Config_Ptr;

// information Gsm
extern	char			Gsm_Info_Imei[32];
extern	char			Gsm_Info_Version[32];

extern	char			Gsm_Info_Battery;
extern	int				Gsm_Info_Reseaux_Signal ;
extern	int				Gsm_Info_Reseaux_Signal_Save;

extern	BOOL			Gsm_Info_Reseaux_Service;
extern	char			Gsm_Info_Reseaux_Service_Nom[32];
extern	BOOL			Gsm_Info_Reseaux_Init;

// code PIN
extern char				Gsm_CodePin[4];
extern BOOL				Gsm_CodePinError;

// timeout des leds toutes les T = 10 * T2period(20ms) = 200ms
#define	GSM_SIGNAL_TIMEOUT	10
extern	char			Gsm_Reseaux_Signal_Timeout;
extern	char			Gsm_Reseaux_Service_Timeout ;

// SMS
#define	GSM_SMS_SEND_TYPE_ALERTE	1
#define	GSM_SMS_SEND_TYPE_DIRECT	2

extern	BOOL			Gsm_SMS_Send_Type;
extern	BOOL			Gsm_SMS_Received;
extern	BOOL			Gsm_SMS_MemFull;

// timeout requete liste des sms recu
extern	int				Gsm_SMS_Req_Liste_TimeOut;
extern	BOOL			Gsm_SMS_Req_Liste;	

// demande suppression sms
extern	BOOL			Gsm_SMS_Req_Del;

// requete gsm
// requete gsm toutes les T = 1000 * T2period(20ms) = 20 000ms
#define	GSM_REQ_TIMEOUT		1000
// pointeur cmd signal et service
extern	int				Gsm_Req_Indicator_control_Timeout;
extern	BOOL			Gsm_Req_Indicator_control_Test;
extern	int				Gsm_Req_Indicator_Control_Ptr;

// pointeur cmd temperature module et barrery
extern	int				Gsm_Req_Temp_Timeout;
extern	BOOL			Gsm_Req_Temp_Test;
extern	int				Gsm_Req_Temp_Ptr;

// buffer sms d'envois
extern	char			Gsm_SMS_Tx[256];

// file d'attente d'envois de sms
#define	GSM_SMS_FILE_SIZE	8
typedef struct
{
	BOOL	utilise;
	char	telNum[AGENDA_TEL_SIZE];	
	char	sms[ALERTE_SMS_SIZE];
	
}GSM_SMS_FILE;
extern	GSM_SMS_FILE	Gsm_SMS_File[GSM_SMS_FILE_SIZE];
extern	int				Gsm_SMS_FilePtr;

// demande de reset gsm
extern	BOOL			Gsm_Reset_Req;
// demande de reset gsm + reset AT
extern	BOOL			Gsm_Reset_AT;

// timer de reinit gsm en cas d'un trop long temps sans reseaux
extern	int				Gsm_Timer_ReInit;

// buffer temp
extern	char			Gsm_Buffer1[256];
extern	char			Gsm_Buffer2[256];

// 
extern	char			*Gsm_Resp_Str;
extern	char			*Gsm_Resp2_Str;

// Error repport
extern BOOL				Gsm_Error_Repport_Req;
extern int				Gsm_Error_Repport_Count;
extern char				Gsm_Error_Raport_String[128];

/* Commandes de recuperation : manuel HTTP et automatique independants. */
extern volatile BOOL Gsm_Manual_Reboot_Request;
extern volatile BOOL Gsm_Recovery_Auto_Request;
extern volatile unsigned long GSM_Debug_AT_Envoyes;
extern volatile unsigned long GSM_Debug_AT_Reponses;
extern volatile unsigned long GSM_Debug_AT_Echecs;
extern volatile unsigned long GSM_Debug_Recovery_Auto;
extern volatile unsigned long GSM_Debug_Recovery_Manuel;
extern volatile unsigned long GSM_Debug_Silence_Secondes;
extern volatile unsigned int GSM_Debug_Health_Alarme;

// Nom historique : controle de la coupure par PEN
extern double		Gsm_Reset_SIM900_TimeOut;
extern BOOL			Gsm_Reset_SIM900_Request;
extern int			Gsm_Reset_SIM900_Shutdown_Timer;


// température
extern double			Gsm_Temp_Op;

/*****************************************************************************
* 
*		Type		: intéruption Timer 1
*
*		commentaire	: interruption toute les 1 ms
*					  Si le pointeur d'entrée RX_PtrIn est égale au pointeur de sortie RX_PtrOut
*					  Reception est terminée
*		
*   	Entrée		: AUCUN
*		Sortie		: AUCUN
*                             
*****************************************************************************/
#define __T5_ISR    __attribute__((interrupt, shadow, auto_psv))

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
void Gsm_Init();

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
void Gsm_Reset();

/*****************************************************************************
* 
*		Type		:	procédure de démarage du module Gsm
*		
*		commentaire	:	Il faut que POK_IN reste à 0 pendant au moins 2 secondes pendant que RESET à 1
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_PowerON();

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
BOOL Gsm_AT_Envois(char *AT_Command, GSM_AT_TYPE AT_CmdType);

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
BOOL Gsm_AT_Notification();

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
void Gsm_AT_Gen_Notification(int CmdType);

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
void Gsm_AT_pin_Notification(int type);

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
void Gsm_Notif_Config_Gen();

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
void Gsm_Error_Repport();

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
void Gsm_Timer();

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
void Gsm_Process();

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
BOOL Gsm_ErreurBuffer();

/*****************************************************************************
* 
*		Type		:	Initialisation général du module Gsm
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_General_Init();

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
void Gsm_Signal_Indicator_Control();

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
void Gsm_Temp();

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
void Gsm_Process_Request();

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
void Gsm_Buffer_Flush();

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
void Gsm_Notif_Indicator_control(int cmdType);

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
void Gsm_Notif_Temp(int cmdType);

extern volatile unsigned int GSM_Debug_Simulation_Panne;

#endif
