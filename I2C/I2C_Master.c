/*****************************************************************************
* 	Nom du projet:       	CIRED GSM
* 	Nom du fichier:			I2C_Master.c
*	Fichier dépendant:		I2C.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		13 avril 2011
* 	Derniere modification:
*
*	===================================
*	Gere les fonctions I2C du programme
*	===================================
*
*
*****************************************************************************/

#include 		"main.h"

#define			I2C_MASTER_TIMEOUT							512

/****************************************************
*	prototype I2C
*****************************************************/
int		I2C_Master_Start ();
int		I2C_Master_Restart();
int 	I2C_Master_Stop ();

//int IdleI2C();
int 	I2C_Master_NotAckI2C();
int		I2C_Master_AckI2C();
//int ACKStatus();

int  	I2C_Master_Write (BYTE Value);
char 	I2C_Master_Read ();

int 	I2C_Master_Ack_Test(BOOL Ack_Perso);



/****************************************************
*	preparation d'une trame I2C
*****************************************************/
char 	I2C_Master_Prepare_Data(char Data);

/****************************************************
*	envois d'une trame I2C
*****************************************************/
int 	I2C_Master_Prepare_Exe(int NumRead);

int		Count_Temp = 0;

/****************************************************
*	variables
*****************************************************/
typedef enum
{
    VIDE = 0,
    START,
    STOP,
    RESTART,
    LECTURE,
    ECRITURE,
}I2CTYPE;

typedef struct
{
	I2CTYPE    	I2C_Type;
	BYTE	   	Data;
}I2C_PREPARE;

// Buffer trame d'emmission I²C
I2C_PREPARE	   	I2C_Prepare[30];
int				TramePtr = 0;
// compteur d'erreur I²C
int	 			ERR;

unsigned char 	I2C_Read[32];
	
/*****************************************************
*	start I2C
*	prototype interne
*
*	sortie:
*	1 = ok 
*	0 = erreur
*
*****************************************************/
int I2C_Master_Start ()
{   
	int		i;
	

	i = 0;

	while(!I2CSTATbits.P)
	{	
		if(i > 3500)
		{
			if(I2C_Master_Stop() != I2C_OK)
			{
				IOSDA_CONTROL = 1;
				IOSCL_CONTROL = 1;
				return I2C_COL;
			}
			i = 0;
		}
		I2C_Delayus(10);
		i++;
		
	}
			
	i = 0;
	if(!SDA || !SCL)
	{
		IOSDA_CONTROL = 1;
		IOSCL_CONTROL = 1;
		return I2C_COL;
	}

	I2C_Delayus(1);	
	IOSDA_CONTROL = 0;SDA_CONTROL = 0;
	while(SDA);
	
	I2C_Delayus(10);	
	IOSCL_CONTROL = 0;SCL_CONTROL = 0;
	while(SCL);	
	if(!I2CSTATbits.S)
	{
		IOSDA_CONTROL = 1;
		IOSCL_CONTROL = 1;
		return I2C_COL;
	}
	
	// on test si on dois bloquer l'ack perso
	I2C_Block_Ack_Perso = FALSE;
	if(I2C_Prepare[1].Data == I2C_AdrH && I2C_Prepare[2].Data == I2C_ADRL)
	{
		// block ack perso pour cette trame
		I2C_Block_Ack_Perso = TRUE;
	}

	return I2C_OK;

}

/*****************************************************
*	Prototype de Restart I2C
*	prototype interne
*
*	sortie:
*	1 = ok 
*	0 = erreur
*
*****************************************************/

int I2C_Master_Restart()
{
	int		i;
	
	IOSDA_CONTROL = 0;SDA_CONTROL = 0;
	IOSCL_CONTROL = 0;SCL_CONTROL = 0;
	I2C_Delayus(10);
	
	IOSDA_CONTROL = 1;
	i = 0;
	while(!SDA)
	{
		if(i > 600)
		{
			IOSDA_CONTROL = 1;
			IOSCL_CONTROL = 1;
			return I2C_COL;
		}
		I2C_Delayus(1);
		i++;	
	}	
	I2C_Delayus(5);

	IOSCL_CONTROL = 1;
	i = 0;
	while(!SCL)
	{
		if(i > 600)
		{
			IOSDA_CONTROL = 1;
			IOSCL_CONTROL = 1;
			return I2C_COL;
		}
		I2C_Delayus(1);
		i++;	
	}
		
	I2C_Delayus(5);	
	IOSDA_CONTROL = 0;SDA_CONTROL = 0;
	while(SDA);
	
	I2C_Delayus(5);	
	IOSCL_CONTROL = 0;SCL_CONTROL = 0;
	while(SCL);	
	
	if(!I2CSTATbits.S)
	{
		IOSDA_CONTROL = 1;
		IOSCL_CONTROL = 1;
		return I2C_COL;
	}

	return I2C_OK;
}


/*****************************************************
*	stop I2C
*	prototype interne
*
*	sortie:
*	1 = ok 
*	0 = erreur
*
*****************************************************/

int I2C_Master_Stop()
{
	int		i;
	

	IOSCL_CONTROL = 0;SCL_CONTROL = 0;Nop();
	IOSDA_CONTROL = 0;SDA_CONTROL = 0;Nop();
	
	I2C_Delayus(50);
	
	IOSCL_CONTROL = 1;
	i = 0;
	while(!SCL)
	{
		if(i > 600)
		{
			I2C_Init ();
			return I2C_COL;
		}
		I2C_Delayus(1);
		i++;	
	}
	
	I2C_Delayus(10);
	IOSDA_CONTROL = 1;Nop();
	i = 0;
	while(!SDA)
	{
		if(i > 600)
		{
			I2C_Init ();
			return I2C_COL;
		}
		I2C_Delayus(1);
		i++;	
	}
	IOSDA_CONTROL = 1;Nop();
	IOSCL_CONTROL = 1;Nop();
	I2C_Delayus(10);
	
	// clear le flag de bloquage ack perso , par sécurité
	I2C_Block_Ack_Perso = FALSE;

	I2CADD = I2C_AdrH;
	// relacher SCL
	I2CCONbits.SCLREL = 1;	
	return I2C_OK;												
}

/*****************************************************
*	envoi d'un octet I2C
*	prototype interne
*
*	entrée:
*	Value = valeur à envoyer
*
*	sortie:
*	1 = ok
*	0 = erreur
*
*****************************************************/

int I2C_Master_Write (BYTE Value)
{
	int				i, j;
	unsigned char	Buffer;
	
	i = 0;
	for(i=0 ; i<8 ; i++)
	{
		IOSCL_CONTROL = 0;Nop();SCL_CONTROL = 0;Nop();
		
		Buffer = (Value >> (7-i)) & 0x01;
		if(Buffer == 0x00)
		{
			IOSDA_CONTROL = 0;Nop();SDA_CONTROL = 0;Nop();
			while(SDA);
		}	
		if(Buffer == 0x01)
		{
			IOSDA_CONTROL = 1;Nop();
			j = 0;
			while(!SDA)
			{
				IOSDA_CONTROL = 1;Nop();
				if(j > 600)
				{
					IOSDA_CONTROL = 1;
					IOSCL_CONTROL = 1;					
					return I2C_COL;
				}
				I2C_Delayus(1);
				j++;	
			}			
		}
		// transition
		I2C_Delayus(4);
		
		IOSCL_CONTROL = 1;Nop();
		j = 0;
		while(!SCL)
		{
			if(j > 600)
			{
				IOSDA_CONTROL = 1;
				IOSCL_CONTROL = 1;
				return I2C_COL;			
			}		
			I2C_Delayus(1);
			j++;	
		}
		I2C_Delayus(4);
	}
	// transition
	I2CCONbits.SCLREL = 1;
	
	IOSCL_CONTROL = 0;Nop();SCL_CONTROL = 0;Nop();
	while(SCL);
	IOSDA_CONTROL = 0;Nop();SDA_CONTROL = 0;Nop();	
	while(SDA);	
			
	I2C_Delayus(4);
	return I2C_OK;

}

/*****************************************************
*	
*	Test ack apres un envois d'octet
*	
*****************************************************/
int I2C_Master_Ack_Test(BOOL Ack_Perso)
{
	
	int		i, j;
	
	i = 0;
	
	I2C_Delayus(4);

	// test ack
	IOSCL_CONTROL = 1;Nop();
	IOSDA_CONTROL = 1;Nop();
	j = 0;
	while(!SCL)
	{
		if(j > 600)
		{
			IOSDA_CONTROL = 1;
			IOSCL_CONTROL = 1;
			return I2C_COL;
		}
		I2C_Delayus(1);
		j++;	
	}	
	j = 0;		
	while(SDA)
	{
		if(j > 1800)
		{
			// on met sda en sortie
			IOSDA_CONTROL = 0;SDA_CONTROL = 0;Nop();
			return I2C_ACK;
		}
		I2C_Delayus(1);
		j++;	
	}
	I2C_Delayus(4);
	
	// on met sda en sortie		
	IOSDA_CONTROL = 0;SDA_CONTROL = 0;
	IOSCL_CONTROL = 0;SCL_CONTROL = 0;
	
	if(!Ack_Perso)
	{
		return I2C_OK;
	}
	else
	{
		// si ack perso n'est pas bloqué
		if(!I2C_Block_Ack_Perso)
		{
			// ack de control perso	
			IOSDA_CONTROL = 1;Nop();
			j = 0;
			while(!SDA)	
			{
				IOSDA_CONTROL = 1;Nop();
				if(j > 50)
				{
					return I2C_ACK_COMP;
				}
				I2C_Delayus(1);
				j++;	
			}
			
			j = 0;
			while(SDA)
			{
				// ack de control perso	
				IOSDA_CONTROL = 1;Nop();
				if(j > 400)
				{
					return I2C_ACK_COMP;
				}
				
				I2C_Delayus(1);
				j++;	
			}
		}
		
				
	}
	IOSDA_CONTROL = 0;SDA_CONTROL = 0;
	return I2C_OK;
}


/*****************************************************
*	lecture d'un octet I2C avec renvois ACK
*	prototype interne
*
*	entrée:
*	Value = valeur à envoyer
*
*	sortie:
*	1 = ok
*	0 = erreur
*
*****************************************************/

char I2C_Master_Read()
{	
	int		i, j;
	BYTE	Buffer, Buffer2;
	
	Buffer = Buffer2 = 0;
	
	
	IOSCL_CONTROL = 0;Nop();SCL_CONTROL = 0;Nop();
	IOSDA_CONTROL = 0;Nop();SDA_CONTROL = 0;Nop();
			
	for(i=0 ; i<8 ; i++)
	{
		IOSDA_CONTROL = 1;Nop();
		IOSCL_CONTROL = 1;Nop();
		j = 0;
		while(!SCL)
		{
			if(j > 1200)
			{
				IOSDA_CONTROL = 1;Nop();
				IOSCL_CONTROL = 1;Nop();	
				return I2C_COL;
			}
			I2C_Delayus(1);
			j++;	
		}		
		
		
		I2C_Delayus(5);
		if(SDA)
		{
			Buffer2 = 0x01 << (7-i);
			Buffer = Buffer | Buffer2;	
		}
		else
		{
			Buffer2 = 0x00 << (7-i);
			Buffer = Buffer | Buffer2;
		}	
		 
		
		// transition
		I2C_Delayus(5);
			
		IOSCL_CONTROL = 0;Nop();SCL_CONTROL = 0;Nop();

		// transition
		I2C_Delayus(5);		
	}
	
	IOSCL_CONTROL = 0;Nop();SCL_CONTROL = 0;Nop();
	IOSDA_CONTROL = 0;Nop();SDA_CONTROL = 0;Nop();
		
	return(Buffer);	

}

/*****************************************************
*	Envoi d'un ack sans attente d'un nouvelle octet
*
*****************************************************/
int I2C_Master_Ack()
{
	int		i;
	
	IOSCL_CONTROL = 0;Nop();SCL_CONTROL = 0;Nop();
	IOSDA_CONTROL = 0;Nop();SDA_CONTROL = 0;Nop();
	
	I2C_Delayus(5);

	IOSDA_CONTROL = 1;Nop();
	i = 0;		
	while(!SDA)
	{
		if(i > 600)
			return I2C_ACK;
		I2C_Delayus(1);
		i++;	
	}
	I2C_Delayus(5);	
			
	IOSCL_CONTROL = 1;Nop();
	i = 0;
	while(!SCL)
	{
		if(i > 600)
		{
			IOSDA_CONTROL = 1;
			IOSCL_CONTROL = 1;
			return I2C_COL;
		}
		I2C_Delayus(1);
		i++;	
	}
	// transition
	I2C_Delayus(5);
	IOSCL_CONTROL = 0;Nop();SCL_CONTROL = 0;Nop();
	
	// transition
	I2C_Delayus(5);
	IOSDA_CONTROL = 0;Nop();SDA_CONTROL = 0;Nop();
								
	return I2C_OK;
}

/*****************************************************
*	Envoi d'un ack avec attente d'un nouvelle octet
*
*****************************************************/
int I2C_Master_NotAck()
{
	int		i;
		
	IOSCL_CONTROL = 0;Nop();SCL_CONTROL = 0;Nop();
	IOSDA_CONTROL = 0;Nop();SDA_CONTROL = 0;Nop();
	
	I2C_Delayus(5);
	
	IOSCL_CONTROL = 1;Nop();
	i = 0;
	while(!SCL)
	{
		if(i > 600)
		{
			IOSDA_CONTROL = 1;
			IOSCL_CONTROL = 1;
			return I2C_COL;
		}
		I2C_Delayus(1);
		i++;	
	}
	// transition
	I2C_Delayus(1);	
	IOSCL_CONTROL = 0;Nop();SCL_CONTROL = 0;Nop();
	
	// transition
//	I2C_Delayus(5);

								
	return I2C_OK;					
}

/**********************************************************
*	envois d'une trame I2C
*	protype externe
*
*	entrée:
*	I2CTrameWrite	Trame I2C à envoyer (trame en code ascii)
*	NumRead			Nombre de lecture à effectué dans le cas ou il y en a a faire
*					mettre le parametre null si aucune lecture
*
*	sortie:
*	I2CTrameRead	Reponse I2C ou Octet lu par I2C
*
*
*	Data_out : octet à envoyer
*	Data_in  : Preparation de l'octet à envoyer
*	Data_buf : Adresse haute implémenté
*	Data_Read : octet lu
*
*	i : pointeur sur la trame i2C
*	RS_send : indicateur de restart envoyé
*	Read_send : indicateur de demande de lecture
*	Num_Read : nombre d'octet à lire
*
**********************************************************/

char I2C_Master_Send (char *I2CTrameWrite, char *I2CTrameRead, int NumRead)
{

	char Data_out = 0, Data_in = 0;
	char Trame[128];
	
	int	i = 0, j = 0, D_send = 0;


	// active les interruptions non i²c
	I2C_InterruptionControl(FALSE);
	
	//on copie la trame I2C
	strcpy(Trame, I2CTrameWrite);
	
	ERR = 0;

	// activer les controles de sda/scl		
	while (Trame[i] != 0x00)
	{
		// on prepare la trame à envoyer
		switch (Trame[i])
		{
			case 'S':
				// envois start à éffectuer
			    I2C_Prepare[j].I2C_Type = START;
				I2C_Prepare[j].Data = 0;
				j++;			
			break;
	
			case 'P':
				// envois stop à éffectuer
			    I2C_Prepare[j].I2C_Type = STOP;
				I2C_Prepare[j].Data = 0;
				j++;
			break;
								
			case 'T':
				// envois restart à éffectuer
			    I2C_Prepare[j].I2C_Type = RESTART;
				I2C_Prepare[j].Data = 0;
				j++;									
			break;
	
			case 'Q':
				// envois lecture à éffectuer
			    I2C_Prepare[j].I2C_Type = LECTURE;
				I2C_Prepare[j].Data = 0;
				j++;
			break;
	
			default :	
				Data_in = I2C_Master_Prepare_Data(Trame[i]);
				if (D_send == 0)
				{
					Data_out = Data_in << 4;
					D_send = 1 ;
				}
				else
				{
					Data_out = Data_out | Data_in ;
					D_send = 0 ;
	
					// envois écriture à éffectuer
			        I2C_Prepare[j].I2C_Type = ECRITURE;
				    I2C_Prepare[j].Data = Data_out;
					j++;
					
				}
			break;		
		}
		i++;
	}
	
	// on envois la trame préparée
	i = I2C_Master_Prepare_Exe(NumRead);

	// réactive les interruptions non i²c
	I2C_InterruptionControl(TRUE);
		
		
	// activer les controles de sda/scl	;
	if(i == I2C_LECTURE)
	{
		for(i=0 ; i<NumRead ; i++)
	 		I2CTrameRead[i] = I2C_Read[i];
	 	        
	   	I2CTrameRead[i] = 0;
	   	i = I2C_OK;
	}
	
  
	return i;							
														
} 

/**********************************************************
*	
*	envois d'une trame I2C avec repeteur en cas d'erreur ACK
*
**********************************************************/
char I2C_Master_Send_Repeteur (char *I2CTrameWrite, char *I2CTrameRead, int NumRead)
{
	int		Erreur_Count = 0, i;
	
	Erreur_Count = 0;
	while(1)
	{
		ClrWdt();
	 	i = I2C_Master_Send(I2CTrameWrite, I2CTrameRead, NumRead);
		if(i != 0x00)
			Erreur_Count++;
		if(Erreur_Count > 20 || i == 0x00)
			break;
	
	}
	return i;	
}


/*****************************************************
*	Envois I²C
*
*	entrée:
*	NumRead 
*
*	sortie:
*	Rapport envois I²C
*
*****************************************************/
int I2C_Master_Prepare_Exe(int NumRead)
{
	int i = 0, j = 0, k = 0, I2C_Resp = 0, I2C_Err_Ack = 0, adrh = 0;
	
	BOOL	AdrH_Envois = FALSE, AdrL_Envois = FALSE, Adr_Comp = FALSE, Lecture_Ok = FALSE, Ack_Perso_Ok = FALSE;
	
	// init
	TramePtr = 0;
	
	BOOL ReadComp;
	
	BYTE Data, Data_Comp;
	
	while(I2C_Prepare[TramePtr].I2C_Type != VIDE)
	{
		ClrWdt();
				
		switch(I2C_Prepare[TramePtr].I2C_Type)
		{
			// on valide l'envois du start I2C
			case START :
			{
				// init des flags
				AdrH_Envois = FALSE;
				AdrL_Envois = FALSE;
				Adr_Comp = FALSE;
				Lecture_Ok = FALSE;
				
				// lance le start
				I2C_Resp = I2C_Master_Start();
			}
			break;
			
			
			// on valide l'envois du restart I2C
			case RESTART :
			{
				// init des flags
				AdrH_Envois = FALSE;
				AdrL_Envois = FALSE;
				Adr_Comp = FALSE;
				Lecture_Ok = FALSE;
				
				// lance le restart
				I2C_Resp = I2C_Master_Restart();				
			}
			break;
			
			// on valide l'envois du stop I2C
			case STOP :
			{
				I2C_Resp = I2C_Master_Stop();
				if(I2C_Resp == I2C_OK)
				{
					// on efface la trame précédente
					for(i=0 ; i<=29 ; i++)
					{
						I2C_Prepare[i].I2C_Type = VIDE;
						I2C_Prepare[i].Data = 0;
					}
					// lecture effectué dans la trame
					if (Lecture_Ok)
						return I2C_LECTURE;
					else
						return I2C_OK;		
				}
			}
			break;
	
			// on valide l'envois d'un octet I2C
			case ECRITURE :
			{	
				if(I2C_Prepare[TramePtr-1].I2C_Type == START || I2C_Prepare[TramePtr-2].I2C_Type == START || I2C_Prepare[TramePtr-1].I2C_Type == RESTART)
					Ack_Perso_Ok = FALSE;
				else
					Ack_Perso_Ok = TRUE;
						
				Data = I2C_Prepare[TramePtr].Data;
				
				// si adresse haute pas encore envoyé
				if(!AdrH_Envois)
				    adrh = Data & 0x0F;
	
				// envois de l'octet
				I2C_Resp = I2C_Master_Write(Data);
				if(I2C_Resp == I2C_OK)
				{
					I2C_Resp = I2C_Master_Ack_Test(Ack_Perso_Ok);
					if(I2C_Resp == I2C_ACK || I2C_Resp == I2C_ACK_COMP)
					{
						I2C_Master_Stop();
						
						if(I2C_Resp == I2C_ACK)
							// on incremente le compteur d'erreur ack
							I2C_Err_Ack++;
						if(I2C_Resp == I2C_ACK_COMP)
						{
							I2C_Err_Ack++;
						}
						// si il arrive a 6 on quitte en erreur acl
						if(I2C_Err_Ack >= 6)
						{
							// on efface la trame précédente
							for(i=0 ; i<=29 ; i++)
							{
								I2C_Prepare[i].I2C_Type = VIDE;
								I2C_Prepare[i].Data = 0;
							}
							if(!AdrH_Envois)
								return I2C_ACK_ADRH;
							else
							   	return I2C_ACK;
						}
						
					}
				}
				if(I2C_Resp == I2C_OK)
				{
					// test si adresse haute envoyé
					// si aucune erreur et si adresse haute deja envoyé (AdrH_Envois = 1)	
					if(AdrH_Envois && I2C_Resp == I2C_OK)
					{
					    Data_Comp = ~Data;
			            // test si complément adresse basse + adresse haute partie basse envoyé 
			            if(!Adr_Comp)
			            {
				            Adr_Comp = TRUE;
				            Data_Comp += adrh;
				            Ack_Perso_Ok = TRUE;
				        }	      
	
			            I2C_Resp = I2C_Master_Write(Data_Comp);
						if(I2C_Resp == I2C_OK)
						{
							I2C_Resp = I2C_Master_Ack_Test(Ack_Perso_Ok);
							if(I2C_Resp == I2C_ACK || I2C_Resp == I2C_ACK_COMP)
							{
								I2C_Master_Stop();
								
								if(I2C_Resp == I2C_ACK)
									// on incremente le compteur d'erreur ack
									I2C_Err_Ack++;
								if(I2C_Resp == I2C_ACK_COMP)
								{
									I2C_Err_Ack++;
								}
								// si il arrive a 6 on quitte en erreur acl
								if(I2C_Err_Ack >= 6)
								{
									// on efface la trame précédente
									for(i=0 ; i<=29 ; i++)
									{
										I2C_Prepare[i].I2C_Type = VIDE;
										I2C_Prepare[i].Data = 0;
									}
									if(!AdrH_Envois)
										return I2C_ACK_ADRH;
									else
									   	return I2C_ACK;
								}
								
							}
						}							
					}
					AdrH_Envois = TRUE;
				}					
			}
			break;
			
			// lecture
			case LECTURE :
			{
					
				// reinit du buffer de lecture
				i = strlen((char*)I2C_Read);		
				for(j=0 ; j<=i ; j++)
				    I2C_Read[j] = NULL;
				 
				i = 0; 
				ReadComp = FALSE;
				for	(j=0 ; j<(NumRead*2)-1 ; j++)
				{
					I2C_Resp = 0;
					if(ReadComp == FALSE)
					{
					    I2C_Read[i] = I2C_Master_Read();
					    i++;
					   
					    // demande de lecture du complément
					    ReadComp = TRUE;
					}
					else
					{
					  	k = I2C_Master_Read();
					    k = ~k & 0x00FF;
					    
					    // test octet egal au complément du complément
					    if(k != I2C_Read[i-1])
					    	I2C_Resp = I2C_ACK_COMP;
						else
						    // complément lu
							ReadComp = FALSE;
					}
					if(I2C_Resp == 0)
						I2C_Resp = I2C_Master_NotAck();
						
					if(I2C_Resp == I2C_COL || I2C_Resp == I2C_ACK_COMP)
						break;
				}
				
				if(I2C_Resp != I2C_COL && I2C_Resp != I2C_ACK_COMP)
				{
				  	k = I2C_Master_Read();
				  	k = ~k & 0x00FF;
					if(k == I2C_Read[i-1])
					{
						    			  		
						I2C_Resp = I2C_Master_Ack();
						// on valide la lecture
						Lecture_Ok = TRUE;	
					}
					else
						I2C_Resp = I2C_ACK_COMP;
				}					
									
			}
			break;
			
			default:
			break;
		}
		
		if(I2C_Resp == I2C_COL)
		{
			IOSDA_CONTROL = 1;
			IOSCL_CONTROL = 1;
		}	
		// si erreur colision, on recommence la trame en cour
		if(I2C_Resp == I2C_COL || I2C_Resp == I2C_ACK || I2C_Resp == I2C_ACK_ADRH || I2C_Resp == I2C_ACK_COMP)
			TramePtr = 0;
		else
			// on incremente le pointeur de trame
			TramePtr++;
	}
	return 0;
	
}

/*****************************************************
*	preparation des données I2C à envoyé
*	prototype interne
*
*	entrée:
*	Donnée à préparer (code ascii)
*
*	sortie:
*	donnée préparer	(code hexa ou action I2C);
*
*****************************************************/
char I2C_Master_Prepare_Data (char Data)
{

	char Data_in = 0;

	switch (Data)
	{
								
		case '0' :
		Data_in = 0x00;
		break;
	
		case '1' :
		Data_in = 0x01;
		break;
	
		case '2' :
		Data_in = 0x02;
		break;
	
		case '3' :
		Data_in = 0x03;
		break;
	
		case '4' :
		Data_in = 0x04;
		break;
	
		case '5' :
		Data_in = 0x05;
		break;
	
		case '6' :
		Data_in = 0x06;
		break;
	
		case '7' :
		Data_in = 0x07;
		break;
	
		case '8' :
		Data_in = 0x08;
		break;
	
		case '9' :
		Data_in = 0x09;
		break;
	
		case 'A' :
		Data_in = 0x0A;
		break;
	
		case 'B' :
		Data_in = 0x0B;
		break;
	
		case 'C' :
		Data_in = 0x0C;
		break;
	
		case 'D' :
		Data_in = 0x0D;
		break;
	
		case 'E' :
		Data_in = 0x0E;
		break;
	
		case 'F' :
		Data_in = 0x0F;
		break;
	}

	return Data_in;				
}
