#ifndef ALERTE_H

/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			Alerte.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		2 décembre 2014
* 	Derniere modification:	
*
*****************************************************************************/

// 255 alarme normal et 4 techniques
// 0 - 255 -> normal (256 alertes)
// 256 -> Bus I²C
// 257 -> TCPIP
// 258 -> 12V FAIBLE
// 259 -> 12V OFF
// 260 -> Batteries HS urgent
// 261 -> LIBRE !!!!!
// 262 -> Batterie absente	
// 263 -> retourne les informations de la carte
// 264 -> Erreur TCPIP client
// Total = 256 alertes Normales + 9 techniques
#define	ALERTE_NUM			(int)ALERTE_TCPIP_CLIENT+1
#define	ALERTE_I2C			(int)256
#define	ALERTE_TCPIP_CABLE	(int)257
#define	ALERTE_12V_FAIBLE	(int)258		 
#define	ALERTE_12V_OFF		(int)259		 
#define	ALERTE_BAT_HS		(int)260
#define	ALERTE_ALIM_GSM		(int)261
#define	ALERTE_BAT_ABSENTE	(int)262
#define	ALERTE_REBOOT		(int)263
#define	ALERTE_SYSTEME_INFO (int)264
#define	ALERTE_TCPIP_CLIENT (int)265


#define	ALERTE_SMS_SIZE		(int)160
#define	ALERTE_GROUPE_SIZE	(int)10
#define	ALERTE_SIZE			(ALERTE_SMS_SIZE+ALERTE_GROUPE_SIZE)

// flag d'alerte
typedef struct
{
	BOOL	trigger;
	int		timer;
	BOOL	timerUse;
	BOOL	save;
}ALERTE_FLAG;
extern ALERTE_FLAG			AlerteFlag[ALERTE_NUM];

typedef struct
{
	BOOL	trigger;
	int		timer;
	BOOL	timerUse;
	BOOL	save;
}ALERTE_MAIL;
extern	ALERTE_MAIL			AlerteMail[ALERTE_NUM];	


// file d'attente des alertes
#define	ALERTE_FILE_TAILLE	32

typedef struct
{
	unsigned int	agendaNum;
	BOOL			send;
	BOOL			utilise;
}ALERTE_FILE;

extern int			AlertePtr;

extern BOOL			AlerteFileUse;
extern ALERTE_FILE	AlerteFile[ALERTE_FILE_TAILLE];
extern int			AlerteFilePtr;

extern int			Alerte_http_Ptr;
extern char			Alerte_http_Sms[ALERTE_SMS_SIZE];
extern int			Alerte_http_Groupe[ALERTE_GROUPE_SIZE];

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
void Alerte_Timer();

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
void Alerte_Process();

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
void Alerte_Format_SMS();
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
void Alerte_Format_GroupeAgenda();

/*****************************************************************************
* 
*		Type		:	Ecriture SMS d'une alerte et d'un groupe
*		
*		commentaire	:	
*
*		Entrée		:	alerteNum -> numéro d'alerte
*						sms	-> message
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Alerte_SMS_Write(int alerteNum, char *sms);
/*****************************************************************************
* 
*		Type		:	Lecture SMS d'une alerte et d'un groupe
*		
*		commentaire	:	
*
*		Entrée		:	alerteNum -> numéro d'alerte
*						sms	-> message
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Alerte_SMS_Read(int alerteNum, char *sms);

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
void Alerte_GroupeAgenda_Write(int alerteNum, int groupeNum, int groupeAgenda);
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
char Alerte_GroupeAgenda_Read(int alerteNum, int groupeNum);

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
void Alerte_File_Create(int alerteNum);

#endif



