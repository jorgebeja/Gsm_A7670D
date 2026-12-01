/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			cryptage.c
*	Fichier dépendant:		main.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		17 décembre 2014
* 	Derniere modification:	
*
*****************************************************************************/

#include	"main.h"

CIRED_CRYPTE_CTX ciredCtx;

char 	crypteDataTemp[256] = {};

/*****************************************************************************
*
*		Décryptage des données
*		Entrée : ctx 		 -> structure de cryptage cired
*				 dataCrypted -> données brut cryptées 		
*				 data		 -> données décryptées
*
*		fonctionnement
*		--------------
*		0 à 1 = Numéro de la clé
*		2 à 3 = MSB du pointeur de clé (AA)
*		n+4 à n+x = donnée cryptée
*		n+x = n+x+2 = LSB du pointeur de clé (BB)
*		
*		pointeur de clé = AA+BB, doit être inférieur à la taille de clé, sinon erreur
*		
*		décryptage:
*		-----------
*		CC = valeur ASCII de clé pointée
*		DD = donnée décryptée
*		EE = donné cryptée
*		DD = conversion ASCII de (EE) - swap(CC)
*
*		une fois l'octet décryptée, le pointeur de clé change. Il est de type allé-retour
*		0 -> n, n -> 0, 0 -> n, ...
*		n = taille de la clé
*
*		Exemple :
*		---------
*		Clé1 = 1234  <---
*		Clé2 = 5678
*		Clé3 = 9012
*		Clé4 = 3456
*		Donnée Brut cryptée = xx00a7bca38801
*						        ||        ||	
*						 	    pointeur de clé = 00 + 01 + 1(déplacement du pointeur) = 2, taille de la clé = 0 à 3.
*
*		xx = numéro de la clé de cryptage, ici -> 00
*
*		Données cryptée = a7bca388
*		1ere donnée crytée = a7, valeur de clé pointée = '3' = 0x33(valeur ASCII) -> swap de cette valeur = 0x33
*		donnée décrypté = 0xa7 - 0x33 = 0x74 = 't'
*
*		2eme donnée crytée = 0xbc, valeur de clé pointée = '4' = 0x34(valeur ASCII) -> swap de cette valeur = 0x43
*		donnée décrypté = 0xbc - 0x43 = 0x79 = 'y'
*
*		3eme donnée crytée = 0xa3, valeur de clé pointée = '3' = 0x33(valeur ASCII) -> swap de cette valeur = 0x33
*		donnée décrypté = 0xa3 - 0x33 = 0x70 = 'p'		
*
*		4eme donnée crytée = 0x88, valeur de clé pointée = '2' = 0x32(valeur ASCII) -> swap de cette valeur = 0x23
*		donnée décrypté = 0x88 - 0x23 = 0x65 = 'e'
*
*		donnée décrypté = "type"		
*
*****************************************************************************/
BOOL cired_decrypte(CIRED_CRYPTE_CTX* ctx, char *dataCrypted, char *data)
{
	int		i, j, k, l, m, n, keyNum, dataPtr = 0;
	
	
	///////////////////////////////////////////////////////////
	// si il y a un cryptage
	if(ctx->mode == 1)
	{
	
		// numéro de clé
		keyNum = 0;
		for(k=0 ; k<2 ; k++)
		{		
			if(dataCrypted[2+k] >= '0' && dataCrypted[2+k] <= '9') 
				keyNum += ((dataCrypted[2+k] - '0') << 4*(1-k));
			else if(dataCrypted[2+k] >= 'a' && dataCrypted[2+k] <= 'z') 
				keyNum += (((dataCrypted[2+k] - 'a') + 0x0a) << 4*(1-k));	
		
		}
	
		// pointeur de clé
		j = i = 0;
		l = 0;
		m = strlen(dataCrypted);
		for(k=0 ; k<2 ; k++)
		{		
			if(dataCrypted[i] >= '0' && dataCrypted[i] <= '9') 
				l += (((dataCrypted[i] - '0') << (4*(1-k))) * 10);
			else if(dataCrypted[i] >= 'a' && dataCrypted[i] <= 'z') 
				l += (((dataCrypted[i] - 'a' + 0x0a) << (4*(1-k))) * 10);	
			j = m-pow(2,1-i);
			if(dataCrypted[j] >= '0' && dataCrypted[j] <= '9') 
				l += ((dataCrypted[j] - '0') << 4*(1-k));
			else if(dataCrypted[j] >= 'a' && dataCrypted[j] <= 'z') 
				l += ((dataCrypted[j] - 'a' + 0x0a) << 4*(1-k));				
					
			i++;
		}
		n = strlen(ctx->key[keyNum]);	
		if(l > n)
			return FALSE;
		
		j = 0;	
		for(i=4 ; i<m-2 ; i++)
		{
			dataCrypted[j] = dataCrypted[i];
			j++;	
		}
		dataCrypted[j] = 0x00;	
			
		i = 0;
		ctx->keyS = FALSE;
		while(i < strlen(dataCrypted))
		{	
			ClrWdt();
			
			if(!ctx->keyS) l++;
			else l--;
			if(l < 0)
			{
				l = 0;
				ctx->keyS = FALSE;
			}		
			if(l > n-1)
			{
				l = strlen(ctx->key[keyNum])-2;
				ctx->keyS = TRUE;
			}
			
			j = 0;
			for(k=0 ; k<2 ; k++)
			{	
				if(dataCrypted[i] >= '0' && dataCrypted[i] <= '9') 
				j += ((dataCrypted[i] - '0') << 4*(1-k));
				else if(dataCrypted[i] >= 'a' && dataCrypted[i] <= 'z') 
				j += ((dataCrypted[i] - 'a' + 0x0a) << 4*(1-k));
	
				i++;
			}
			k = ((ctx->key[keyNum][l] & 0x0F) << 4) + ((ctx->key[keyNum][l] & 0xF0) >> 4);
			m = j-k;
			if(m < 0)
				m += 256;
			data[dataPtr++] = m;		
		}
		data[dataPtr++] = 0x00;	
	}	
	return TRUE;
}

/*****************************************************************************
*
*		Encryptage des données (voir le décryptage pour le fonctionnement
*
*****************************************************************************/
void cired_encrypte(CIRED_CRYPTE_CTX* ctx, char *dataEnCrypted, char *data)
{
	
	int 	keyTaille, keyPtr, keyNum, i, j, k, l, m, o;
	BOOL 	keySens = FALSE;
	///////////////////////////////////////////////////////////
	// si il y a un cryptage
	if(ctx->mode >= 1)
	{	
		for(i=0 ; i<256 ; i++)
			crypteDataTemp[i] = 0x00;
			
		// numéro de la clé
		keyNum = GenerateRandomDWORD() % 4;
		// taille de la clé
		keyTaille = strlen(ctx->key[keyNum]);
		// pointeur de la clé
		keyPtr = j = GenerateRandomDWORD() % (keyTaille-1);
	
		// numéro de clé et MSB du pointeur de clé
		o = (keyPtr&0xF0) >> 4;
		sprintf(crypteDataTemp, "%02x%02x", o, keyNum);
		
		o = strlen(data);
		for(i=0 ; i<o ; i++)
		{  
			ClrWdt();
			
			if(!keySens)
				j++;
			else
				j--;
			if(j > keyTaille-2)
			{
				j = keyTaille-1;
				keySens = TRUE;
			}
			if(j < 0)
			{
				j = 0;
				keySens = FALSE;
			}
			
			k = (ctx->key[keyNum][j] & 0x0F) << 4;
			l = (ctx->key[keyNum][j] & 0xF0) >> 4;
			m = data[i] + l + k;
			if(m > 255)
				m -= 256;
			sprintf(crypteDataTemp, "%s%02x", crypteDataTemp, m);		
		}
		sprintf(dataEnCrypted, "%s%02x", crypteDataTemp, keyPtr&0x0F);
	}
	else
	{
		sprintf(dataEnCrypted, "%s", data);
	}
	return;
}


