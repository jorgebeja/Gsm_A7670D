/*****************************************************************************
* 	Nom du projet:       	Neurone LCD
* 	Nom du fichier:			I2CDefs.h
*	Fichier dépendant:	
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		13 février 2009
* 	Derniere modification:
*
*	===================================
*	Gere les fonctions I2C du programme
*	===================================
*
*****************************************************************************/

#ifndef _I2CDEFS_H
#define _I2CDEFS_H

#include "string.h"
#include "stdio.h"

#define	I2C_OK				0
#define	I2C_ACK				1
#define	I2C_ACK_ADRH		2
#define	I2C_ACK_COMP		3
#define	I2C_COL 			4
#define	I2C_LECTURE			5

/*****************************************************************************
*		Type de commande I2C
*****************************************************************************/

#define		I2C_CMD_READ				1
#define		I2C_CMD_WRITE				2

/*****************************************************************************
*		Adresse
*****************************************************************************/

#define	I2C_ADRH					0xF0
#define	I2C_ADRL					0xE1

/*****************************************************************************
*		Variables
*****************************************************************************/
// etat du reseaux I2C
#define	I2C_STATE_OFF				0
#define	I2C_STATE_READ_WRITE		1
#define	I2C_STATE_READ				2
#define	I2C_STATE_WRITE				3

extern	int				I2C_Etat;
extern	BOOL			I2C_Block_Ack_Perso;

extern	int				I2C_AdrH;

/*****************************************************************************
* 
*		Type		:	Processus I²C
*		
*		commentaire	:	
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*                                
*****************************************************************************/
void I2C_Process();

/*****************************************************
*	init I2C
*****************************************************/
void I2C_Init ();

/*****************************************************
*
*	Delay par pas de 1µs
*
*****************************************************/
void I2C_Delayus(int us);

/*****************************************************
*
*	Retourne si l'etat dans lequel se trouve le réseau I2C
*	permet l'éxécution de la commande
*
*	entrée : cmdState -> type de commande (I2C_STATE_WRITE ou I2C_STATE_READ)
*			 getState -> buffer dans lequel la réponse est stockée
*
*	sortie : true -> la commande peut être éxécutée
*			 false -> la commande ne peut pas être éxécuté
*
*****************************************************/
BOOL I2C_GetCmdState(int cmdState);
	
/*****************************************************
*
*	Retourne l'etat dans lequel se trouve le réseau I2C
*
*	entrée : getState -> buffer dans lequel la réponse est stockée
*
*	sortie : aucune
*
*****************************************************/
void I2C_GetI2CState(char *getState);

/*****************************************************************************
* 
*		Type		: controle des interruptions
*
*		commentaire	: 
*		
*   	Entrée		: bool active -> activer/désactiver les intérruptions
*                             
*****************************************************************************/
void I2C_InterruptionControl(BOOL active);

#endif



