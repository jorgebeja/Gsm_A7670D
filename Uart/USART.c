/********************************************************************
*
*
* 	Nom du projet:          	Neuronne GSM
*       Nom: 				USART.c
*	Fichier dépendant:		USART.h
*       Auteur: 			Emmanuel SIMAO
*       Date de creation : 		21 mai 2010
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Derniere modification:	
*
********************************************************************/

#include "main.h"
#include "../A7670G_Config.h"


volatile unsigned char GSM_Debug_RX = 0;
volatile unsigned int GSM_Debug_RX_Count = 0;
volatile char GSM_Debug_Reponse[100];
volatile unsigned int GSM_Debug_Index = 0;
/* 24/11/2026 - Diagnostic reception UART1 A7670G */
volatile unsigned long GSM_Debug_UART_RX_Octets = 0;

// variables
char	Uart_Buffer_Rx[5000];
int		Uart_PtrIn_Rx = 0;

BOOL	Uart_Notif_Rx = FALSE;
int		Uart_Notif_RxTimeout = 0;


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
void __U1RX_ISR _U1RXInterrupt(void) 
{
	char uartTemp;
	
	uartTemp = U1RXREG;
	
	/* Compter chaque octet recu physiquement,
 * meme si aucune commande AT n'est en cours.
 */
GSM_Debug_UART_RX_Octets++;
	
	
	if(GSM_Debug_Index < 99)
{
    GSM_Debug_Reponse[GSM_Debug_Index] = uartTemp;
    GSM_Debug_Index++;
    GSM_Debug_Reponse[GSM_Debug_Index] = '\0';
}
	
	
	// Diagnostic rÃ©ception A7670G
    GSM_Debug_RX = (unsigned char)uartTemp;
    GSM_Debug_RX_Count++;
    
	
	if(Gsm_AT_Start)
	{
			
		// chaque nouvelle notification
		// reinit timeout comande AT
		Gsm_AT_TimeOut = 0;
		
	
		if(Uart_PtrIn_Rx < sizeof(Uart_Buffer_Rx) - 1)
		{
    	Uart_Buffer_Rx[Uart_PtrIn_Rx] = uartTemp;
    	Uart_PtrIn_Rx++;
    	Uart_Buffer_Rx[Uart_PtrIn_Rx] = '\0';
		}

		
		Uart_Notif_RxTimeout = 0;
	}
	else
	{
		Uart_PtrIn_Rx = 0;
		Uart_Notif_RxTimeout = 0;
	}
	// a chaque notification on raz le timeout
	// cmd pas abordé
	Gsm_AT_TimeOut = 0;			
			
	IFS0bits.U1RXIF = 0;
}

void __U1TX_ISR _U1TXInterrupt(void) 
{
	IFS0bits.U1TXIF = 0;	
}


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
void UART1_Init()
{
	int i , j;
	
	U1MODE 	= 0;
	U1STA 	= 0;
	
	for(i=0 ; i<4 ; i++)
	    j = U1RXREG;
	    
	// 1-stop bit
	U1MODEbits.STSEL = 0;
	// pas de Parité, 8-data bits			
	U1MODEbits.PDSEL = 0;
	// Autobaud Disabled			
	U1MODEbits.ABAUD = 0;				
	
	U1MODEbits.UEN0 = 0;
	U1MODEbits.UEN1 = 0; /* TX/RX only: no RTS/CTS */
	
	U1BRG = 16;
	
	// Interrupt after one Tx character is transmitted
	U1STAbits.UTXISEL0 = 0;			
	U1STAbits.UTXISEL1 = 0;
	// Interrupt after one RX character is received	
	U1STAbits.URXISEL0 = 0;		                            
	U1STAbits.URXISEL1 = 0;			

	// ACTIVER CETTE CONFIGUE POUR LA MAJ DU SOFT HILO
	//U1MODEbits.RXINV = 1;
	
	// configure les interuptions uart RX1 et uart TX1
//	IFS0bits.U1TXIF = 0;	
//	IEC0bits.U1TXIE = 1;	
	IFS0bits.U1RXIF = 0;	
	IEC0bits.U1RXIE = 1;	

   	// priorité int UART1
   	IPC2bits.U1RXIP = 3;
 
   		
    /* TX repasse en sortie lorsque PEN a ete retabli. */
    UART_TX_TRIS = OUTPUT;
	// active l'uart1
	U1MODEbits.UARTEN = 1;	
	U1STAbits.UTXEN = 1;	
	
	// init pointeur de chaine de sauvegarde
	
    /* RTS/CTS non cables : pas de controle de flux. */
    UART_TRIS_RTS = INPUT;
    UART_TRIS_CTS = INPUT;
#if A7670G_DTR_LOW
    /* DTR effectivement cable: niveau bas pour eviter la veille. */
    TRIS_UART_DTR = OUTPUT;
    UART_DTR = 0;
#else
    TRIS_UART_DTR = INPUT;
#endif
	
	UART_Buffer_Flush();
		
	
}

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
void UART1_Process()
{
	char	buffer;
		
	// buffer de reception en overflow
	if(U1STAbits.OERR)
	{
		buffer = U1RXREG;
		U1STAbits.OERR = 0;	
	}
	if(U1STAbits.FERR)
	{
	}
	if(U1STAbits.FERR)
	{
	}	
}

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

BOOL UART1_Send_String(char *UART_String)
{
	int i, j, k;
	char Temp, Temp2[300];
	
	for(i=0 ; i<sizeof(Temp2) ; i++)
		Temp2[i] = 0;
		
	strcpy(Temp2, UART_String);
	// on y ajoute le caractere de fin
	Temp = CARRIAGE_RETURN;
	sprintf(Temp2, "%s%c", Temp2, Temp);
	
	i = strlen(Temp2);
	for(j=0 ; j<i ; j++)
	{
	    U1TXREG = Temp2[j];
		k = 0;
		while(!U1STAbits.TRMT)
		{
			// si timeout, on sort en erreur
			if(k > UART1_TIMEOUT)
			{
			    IFS0bits.U1TXIF = 0;
			    return FALSE;
			}
			k++;
		}    
	}
	return TRUE;
}

/*****************************************************************************
* 
*		Type		:	Efface le buffer UART utilisé dans les receptions
*
*		commentaire	: 
*		
*                             
*****************************************************************************/
void UART_Buffer_Flush()
{
	int	i;
	
	// reinit du buffer UART
	// on efface tous le buffer
	for(i=0 ; i<sizeof(Uart_Buffer_Rx) ; i++)
		Uart_Buffer_Rx[i] = 0;
				
	Uart_PtrIn_Rx = 0;

}
