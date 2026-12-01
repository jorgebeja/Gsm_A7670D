#ifndef CRYPTAGE_H

/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			cryptage.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		17 décembre 2014
* 	Derniere modification:	
*
*****************************************************************************/

#define	CIRED_CRYPTE_KEY_SIZE		128
#define	CIRED_CRYPTE_KEY_NUM		4
#define	CIRED_CRYPTE_DATA_SIZE		2048

typedef struct
{
	char	key[CIRED_CRYPTE_KEY_NUM][CIRED_CRYPTE_KEY_SIZE];	
	char	dataCrypte[CIRED_CRYPTE_DATA_SIZE];
	BOOL	keyS;
	char	mode;	
}CIRED_CRYPTE_CTX;

extern	CIRED_CRYPTE_CTX ciredCtx;

/*****************************************************************************
*
*		Décryptage des données 
*
*****************************************************************************/
BOOL cired_decrypte(CIRED_CRYPTE_CTX* ctx, char *dataCrypted, char *data);

/*****************************************************************************
*
*		Encryptage des données (voir le décryptage pour le fonctionnement
*
*****************************************************************************/
void cired_encrypte(CIRED_CRYPTE_CTX* ctx, char *dataEnCrypted, char *data);

#endif



