/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			Alim.c
*	Fichier dépendant:		Alim.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		26 février 2015
* 	Derniere modification:	
*
*
*****************************************************************************/

#include	"Main.h"

/*****************************************************************************
*
*
*
*****************************************************************************/

int				AlimADCTimeout = 0;

BOOL			AlimReseauxTest = FALSE;

int				AlimTimer = 0;

BOOL			AlimInit = FALSE;

int				AlimADCVal;

BOOL			Alim12VCompareDown = FALSE;

BOOL			Alim12VFaibleDetect = FALSE;
BOOL			Alim12VFaibleAR = FALSE;
int				Alim12VFaibleARCount = 0;

BOOL			Alim12VOffDetect = FALSE;
BOOL			Alim12VOffDetectOk = FALSE;

// timeout écoulé
BOOL            AlimTimeoutBatOk = FALSE;
BOOL			AlimTimeoutReseauxTestOk = FALSE;

// bloacage activation pile
BOOL			AlimPileBloc = FALSE;

BOOL			AlimBatHSDetect = FALSE;
BOOL			AlimBatDefectDetect = FALSE;
BOOL			AlimBatAbsDetect = FALSE;

double			Alim12V = 0;
double			AlimBat = -1;

/*****************************************************************************
*
*
*
*****************************************************************************/
#define __AD1_ISR  __attribute__((interrupt, shadow, auto_psv))

void __AD1_ISR _AD1Interrupt(void)
{
    int i;
    int *ptr;

    /* Conserver la mesure de l'alimentation generale 12 V. */
    AlimADCVal = 0;
    for(i = 0; i < 8; i++)
    {
        ptr = &ADC1BUF0 + (i * 2);
        AlimADCVal += *ptr;
    }
    AlimADCVal /= 8;
    Alim12V = AlimADCVal * 0.014139 + 0.7;

    /* A7670G : plus de secours ni de test sur batterie. */
    AlimBat = -1;
    AlimReseauxTest = FALSE;

    /* Alerte 12V FAIBLE conservee, sans alimentation de secours. */
    if(mainInit && mainInitTimer == 0)
    {
        if(Alim12V > 1.0 && Alim12V <= 10.0 &&
           !Alim12VFaibleAR)
            Alim12VFaibleDetect = TRUE;
        else if(Alim12V > 11.75)
        {
            Alim12VFaibleDetect = FALSE;
            Alim12VFaibleAR = FALSE;
            Alim12VFaibleARCount = 0;
        }
    }

    AD1CON1bits.ADON = 0;
    AD1CON1bits.SAMP = 0;
    IFS0bits.AD1IF = 0;
}


#define __CM1_ISR    __attribute__((interrupt, shadow, auto_psv))
void __CM1_ISR _CM1Interrupt(void)
{
    /* Ancien comparateur de basculement batterie neutralise. */
    CM2CONbits.CEVT = 0;
    IFS1bits.CMIF = 0;
}

	
	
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
void Alim_Timer(void)
{
    /* Conserver la cadence de mesure ADC ; aucune extinction batterie. */
    AlimADCTimeout++;
}


/*****************************************************************************
*
*		Type		:	processus Alim
*			
*
*		Entrée		:	NULL
*		Sortie		:	NULL
*
*****************************************************************************/

void Alim_Process(void)
{
    /* Aucun while(1), aucune commutation batterie et aucun SMS 12V OFF. */
    AlimReseauxTest = FALSE;
    AlimTimeoutBatOk = FALSE;
    AlimTimeoutReseauxTestOk = FALSE;
    Alim12VOffDetect = FALSE;
    Alim12VOffDetectOk = FALSE;

    /* Confirmation de tension faible sur deux echantillons. */
    if(Alim12VFaibleDetect && !Alim12VFaibleAR)
    {
        Alim12VFaibleDetect = FALSE;
        Alim12VFaibleARCount++;
        if(Alim12VFaibleARCount >= 2)
        {
            AlerteFlag[ALERTE_12V_FAIBLE].trigger = TRUE;
            AlerteMail[ALERTE_12V_FAIBLE].trigger = TRUE;
            Alim12VFaibleAR = TRUE;
        }
    }

    /* Continuer la mesure de la tension generale. */
    if(!AD1CON1bits.ADON && AlimADCTimeout > 2)
    {
        AlimADCTimeout = 0;
        AD1CON1bits.ADON = 1;
        AD1CON1bits.SAMP = 1;
    }

    if(!AD1CON1bits.SAMP && AD1CON1bits.ADON)
        AD1CON1bits.SAMP = 1;
}

	
/*****************************************************************************
*
*
*
*****************************************************************************/
void Alim_Init()
{
	//
	TRIS_ALIM_BAT_CONTROL = OUTPUT;
	ALIM_BAT_CONTROL = 0;

	// comparateur de sueil alim générale
	TRIS_ALIM_GEN_COMPARATEUR = INPUT;
	// an0 en analogique
	ANSEL_ALIM_GEN_COMPARATEUR = 1;
		
	// convertisseur alim générale
	TRIS_ALIM_GEN_PROBE = INPUT;
	// an1 en analogique
	ANSEL_ALIM_GEN_PROBE = 1;
	
	// convertisseur batterie
	TRIS_ALIM_BAT_PROBE = INPUT;
	// an3 en analogique
	ANSEL_ALIM_BAT_PROBE = 1;
			
	AD1CON1 = 0;
	AD1CON2 = 0;
	AD1CON3 = 0;
	AD1CON4 = 0;
	
	//				
	// canal de converssion AN1
	AD1CHS0 = 1;
	
	AD1CHS123 = 0;
	
	AD1CSSH = 0;
	AD1CSSL = 0;

	AD1CON1 = 0x00E0;			
	AD1CON2 = 0;
	


	AD1CON2bits.SMPI = 7;
	AD1CON2bits.CHPS = 1;
	
	AD1CON1bits.SIMSAM = 1;
	AD1CON1bits.AD12B = 0;
		
	AD1CHS123bits.CH123SA = 1;
	AD1CHS123bits.CH123NA = 0;
				
	AD1CON3bits.SAMC = 0x1F;
	AD1CON3bits.ADCS = 0x55;
		
	// priorité de l'intérruption adc
   	IPC3bits.AD1IP = 3;
  
	AD1CON1bits.SAMP = 1;	
	AD1CON1bits.ADON = 1;
		
	IEC0bits.AD1IE = 1;
	IFS0bits.AD1IF = 0;	
		
	// comparateur	
	CM2CON = 0;
	CM2MSKCON = 0;
	CM2MSKSRC = 0;
	CM2FLTR = 0;
	
	CVRCON = 0;

	CVRCONbits.CVR = 15;
	CVRCONbits.CVREN = 1;
		
	// trigger dés que l'alim général inférieur à 11.5V
	CM2CONbits.EVPOL = 1;
	
	CM2CONbits.CREF = 1;	
	CM2CONbits.CON = 1;
		
	IEC1bits.CMIE = 0; /* Plus de basculement batterie */
	IFS1bits.CMIF = 0;
}

