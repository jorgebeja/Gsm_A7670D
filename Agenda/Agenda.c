/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			Agenda.c
*	Fichier dépendant:		Agenda.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		2 décembre 2014
* 	Derniere modification:	
*
*****************************************************************************/

#include	"Main.h"

// variables

int		Agenda_http_Ptr = 1;
char	Agenda_http_Tel[AGENDA_TEL_SIZE];
int		Agenda_http_Groupe;
BOOL	Agenda_http_Activer = FALSE;

char	AgendaTel[AGENDA_TEL_SIZE];

DWORD	Agenda_Addr = 0;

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
void Agenda_Init()
{
}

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
void Agenda_Write(int agendaNum, char* telNum, char agendaGroupe)
{
	unsigned int	i;	
	
	Agenda_Addr = (agendaNum * AGENDA_SIZE) + EEPROM_AGENDA_DEBUT;
 	for(i=0 ; i<AGENDA_TEL_SIZE ; i++)
		EEPROMWriteByte(telNum[i], Agenda_Addr+i);

	Agenda_Addr = (agendaNum * AGENDA_SIZE) + EEPROM_AGENDA_DEBUT + AGENDA_TEL_SIZE;
	EEPROMWriteByte(agendaGroupe, Agenda_Addr);
	
}

/*****************************************************************************
* 
*		Type		:	Lecture d'un agenda
*		
*		commentaire	:	
*
*		Entrée		:	agendaNum -> numéro d'agenda
*						agenda -> info agenda
*		Sortie		:	NULL
*                                
*****************************************************************************/
void Agenda_Read_Num(int agendaNum, char *Num)
{
	unsigned int	i, j;
	
	char	Buffer[32], Buffer2[32];
	
	Agenda_Addr = (agendaNum * AGENDA_SIZE) + EEPROM_AGENDA_DEBUT;

 	EEPROMReadArray(Agenda_Addr, (char*)Buffer, AGENDA_TEL_SIZE);
 	for(i=0 ; i<AGENDA_TEL_SIZE ; i++)
		Buffer2[i] = 0x00; 	
 	
 	i = 0;
	for(j=0 ; j<strlen(Buffer) ; j++)
	{
		if((Buffer[j] >= '0' && Buffer[j] <= '9') || Buffer[j] == '+')
		{
			Buffer2[i] = Buffer[j];
			Buffer2[i+1] = 0x00;
			i++;
		}
	}
	sprintf(Num, Buffer2);

}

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
char Agenda_Read_Groupe(int agendaNum)
{
	Agenda_Addr = (agendaNum * AGENDA_SIZE) + EEPROM_AGENDA_DEBUT + AGENDA_TEL_SIZE;
	return EEPROMReadByte(Agenda_Addr);	
}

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
void Agenda_Write_Actif(int agendaNum, BOOL activer)
{
	Agenda_Addr = EEPROM_AGENDA_ACTIF_DEBUT + agendaNum;
	EEPROMWriteByte(activer, Agenda_Addr);

}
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
char Agenda_Read_Actif(int agendaNum)
{

	Agenda_Addr = EEPROM_AGENDA_ACTIF_DEBUT + agendaNum;
	return EEPROMReadByte(Agenda_Addr);	
}
