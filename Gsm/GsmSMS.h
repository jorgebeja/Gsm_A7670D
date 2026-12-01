#ifndef GSMSMS_H


/*****************************************************************************
*
* 	Nom du projet:       	Cired Gsm
* 	Nom du fichier:			Gsm_SMS.h
*	Fichier dépendant:		Main.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		4 novembre 2010
* 	Derniere modification:	
*
*****************************************************************************/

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
void Gsm_SMS_Process();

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
void Gsm_AT_SMS_Notification(int CmdType);

/*****************************************************************************
* 
*		Type		: Initialisation Hilo SMS
*
*		commentaire	: 
*		
*   	Entrée		: AUCUN
*		Sortie		: BOOL				
*                             
*****************************************************************************/
void Gsm_SMS_Init();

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
BOOL Gsm_SMS_Send_Req(char *telNum, int type);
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
void Gsm_Notif_SMS_Send_Notif();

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
void Gsm_SMS_Notif();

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
void Gsm_Notif_SMS_Config();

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
void Gsm_Notif_SMS_Read();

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
void Gsm_Notif_SMS_List();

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
void Gsm_Notif_SMS_Send();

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
void Gsm_Notif_SMS_Delete();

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
BOOL Gsm_SMS_Prepare_File(char* sms, char* telnum);

/* A7670G 17/11/2026 : suivi sans renvoi SMS automatique. */
void Gsm_SMS_Signaler_Timeout(void); /* ISR, signale uniquement */
void Gsm_SMS_Controle(void);         /* boucle main, non bloquant */
void Gsm_SMS_Timer(void);            /* une fois par seconde */
extern volatile unsigned int GSM_Debug_SMS_Confirmes;
extern volatile unsigned int GSM_Debug_SMS_Incertains;

/* 24/11/2026 - Diagnostic SMS pour interface HTTP */
void Gsm_SMS_LireDiagnostic(unsigned int *encours,
                            unsigned int *pause,
                            unsigned int *timeout);

extern volatile unsigned int GSM_Debug_SMS_Confirmes;
extern volatile unsigned int GSM_Debug_SMS_Incertains;
extern volatile unsigned int GSM_Debug_SMS_Etape;
extern volatile unsigned int GSM_Debug_SMS_Resultat;

#endif

