#ifndef AGENDA_H

/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			Agenda.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		2 décembre 2014
* 	Derniere modification:	
*
*****************************************************************************/

#define AGENDA_NUM			100

#define	AGENDA_TEL_SIZE		24
#define	AGENDA_GROUPE_SIZE	1
#define	AGENDA_SIZE			(AGENDA_TEL_SIZE+AGENDA_GROUPE_SIZE)


// variables
extern int					Agenda_http_Ptr;
extern char					Agenda_http_Tel[AGENDA_TEL_SIZE];
extern int					Agenda_http_Groupe;
extern BOOL					Agenda_http_Activer;

extern char					AgendaTel[AGENDA_TEL_SIZE];

/*****************************************************************************
* 
*		Type		:	Lecture de tous l'agenda
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Agenda_Init();
	
/*****************************************************************************
* 
*		Type		:	Ecriture d'un agenda
*		
*		commentaire	:	
*
*		Entrée		:	agendaNum -> numéro d'agenda
*						telNum -> numéro de téléphone, max 24
*						agendaGroup	-> groupe d'ageda
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Agenda_Write(int agendaNum, char* telNum, char agendaGroupe);

/*****************************************************************************
* 
*		Type		:	Lecture numéro de téléphone d'un agenda
*		
*		commentaire	:	
*
*		Entrée		:	agendaNum -> numéro d'agenda
*						Num -> numéro de téléphone
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Agenda_Read_Num(int agendaNum, char *Num);
/*****************************************************************************
* 
*		Type		:	Lecture groupe d'un agenda
*		
*		commentaire	:	
*
*		Entrée		:	agendaNum -> numéro d'agenda
*						Num -> numéro de téléphone
*		Sortie		:	NULL
*                                
*****************************************************************************/
char Agenda_Read_Groupe(int agendaNum);

/*****************************************************************************
* 
*		Type		:	Activer/Desactiver un agenda
*		
*		commentaire	:	
*
*		Entrée		:	agendaNum -> numéro d'agenda
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Agenda_Write_Actif(int agendaNum, BOOL activer);
/*****************************************************************************
* 
*		Type		:	Lecture groupe d'un agenda
*		
*		commentaire	:	
*
*		Entrée		:	agendaNum -> numéro d'agenda
*		Sortie		:	NULL
*                                
*****************************************************************************/
char Agenda_Read_Actif(int agendaNum);

#endif



