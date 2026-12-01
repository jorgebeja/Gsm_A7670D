#ifndef HILO_RTCC_H

/*****************************************************************************
*
* 	Nom du projet:       	Cired Gsm
* 	Nom du fichier:			GsmRtcc.h
*	Fichier dépendant:		main.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		5 novembre 2010
* 	Derniere modification:	
*
*****************************************************************************/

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
void Gsm_AT_RTCC_Notification(int CmdType);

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
void Gsm_Notif_RTCC_Read();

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
void Gsm_Notif_RTCC_Write();

#endif

