#ifndef GSMINFO_H

/*****************************************************************************
*
* 	Nom du projet:       	Cirex Gsm
* 	Nom du fichier:			GsmInfo.h
*	Fichier dépendant:		Mmain.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		16 novembre 2010
* 	Derniere modification:	
*
*****************************************************************************/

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
void Gsm_AT_Info_Notification(int CmdType);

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
void Gsm_AT_Imei_Notification();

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
void Gsm_AT_Version_Id_Notification();

/*****************************************************************************
* 
*		Type		:	Initialisation information du Gsm
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Gsm_Info_Init();

#endif

