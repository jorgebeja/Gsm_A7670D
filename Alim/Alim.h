#ifndef ALIM_H

/*****************************************************************************
* 	Nom du projet:       	CIRED GSM
* 	Nom du fichier:			Alim.h
*	Fichier dépendant:		Main.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		26 février 2015
* 	Derniere modification:
*
*
*****************************************************************************/

/*****************************************************************************
*
*
*
*****************************************************************************/

#define	ALIM_RESEAUX_TEST_TIMER						300
#define	ALIM_12V_OFF_TIMEOUT						10

extern BOOL			AlimReseauxTest;

extern int			AlimTimer;

extern BOOL			AlimInit;

extern int			AlimADCVal;

extern	BOOL		Alim12VRequest;
extern	int			Alim12VRequestCount;

extern BOOL			Alim12VFaibleDetect;
extern BOOL			Alim12VFaibleAR;
extern int			Alim12VFaibleARCount;

extern BOOL			Alim12VOffDetect;
extern BOOL			Alim12VOffAR;
extern int			Alim12VOffARCount;

extern int			AlimBatRequestCount;
extern BOOL			AlimBatRequest;

extern double		Alim12V;
extern double		AlimBat;

// bloacage activation pile
extern BOOL			AlimPileBloc;

/*****************************************************************************
* 
*		Type		:	Timer Alim
*		
*		commentaire	: 	Fonction appelée dans le main (timer) toutes les secondes		
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Alim_Timer();

/*****************************************************************************
*
*
*
*****************************************************************************/
void Alim_Process();

/*****************************************************************************
*
*
*
*****************************************************************************/
void Alim_Init();

#endif


