#ifndef USART_H

/********************************************************************
*
*
* 	Nom du projet:       	Neuronne GSM
*   Nom: 					USART.h
*	Fichier dépendant:		main.h
*   Auteur: 				Emmanuel SIMAO    
*   Date de creation : 		21 mai 2010
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Derniere modification:	
*
********************************************************************/

#define		 	UART1_TIMEOUT 800


	
// variables
extern char		Uart_Buffer_Rx[5000];

extern BOOL		Uart_Notif_Rx;
extern int		Uart_Notif_RxTimeout;

/*****************************************************************************
* 
*		Type		:	intéruption réception USART
*
*		commentaire	:	tant que le caractère fin de ligne n'a pas été recu
*					 	on continu à stocker les octets recu dans RX_Buffer
*		
*   	Entrée		:	AUCUN
*		Sortie		:	AUCUN
*                             
*****************************************************************************/
#define __U1RX_ISR    __attribute__((interrupt, shadow, auto_psv))

#define __U1TX_ISR    __attribute__((interrupt, shadow, auto_psv))

/*****************************************************************************
* 
*		Type		:	Init de l'UART
*
*		commentaire	: 
*		
*   	Entrée		:	AUCUN
*		Sortie		:	AUCUN
*                             
*****************************************************************************/
void UART1_Init();

/*****************************************************************************
* 
*		Type		:	process de l'UART
*
*		commentaire	: 
*		
*   	Entrée		:	AUCUN
*		Sortie		:	AUCUN
*                             
*****************************************************************************/
void UART1_Process();

/*****************************************************************************
* 
*		Type		:	Emmission d'un chaine de caractere avec l'uart
*
*		commentaire	: 
*		
*   	Entrée		: 	UART_String	: chaine à envoyer
*		Sortie		: 	TRUE		: chaine correctemenr envoyé
*                             
*****************************************************************************/
BOOL UART1_Send_String(char *UART_String);

/*****************************************************************************
* 
*		Type		:	Efface le buffer UART utilisé dans les receptions
*
*		commentaire	: 
*		
*                             
*****************************************************************************/
void UART_Buffer_Flush();

#endif

