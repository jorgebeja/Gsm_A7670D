/*****************************************************************************
 * Projet             : Cired GSM - passerelle PIC24 / A7670G
 * Materiel           : PIC24EP256GP206, CC-MCore-A7670G-LABE
 * Compilation        : MPLAB IDE 8.92 / MPLAB C30 3.31 (syntaxe C89)
 * Mise a jour        : 15/11/2026
 * Historique         :
 *   2010-2018 : version historique SIM900 (commentaires conserves au besoin).
 *   2026      : migration A7670G, AT+CPMUTEMP, operateur en texte,
 *               temporisations SMS 50/52 s, suppression reboot quotidien.
 *   15/11/26  : commande Web reboot manuel distincte, surveillance des
 *               reponses AT et de l'automate, compteurs de diagnostic,
 *               recuperation PEN automatique optionnelle et temporisee.
 * Note : la configuration stable 65 h conserve AUTO_RECOVERY=0 par defaut.
 *****************************************************************************/

/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			main.c
*	Fichier dépendant:		main.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		14 mars 2011
* 	Derniere modification:	
*
*
*	INT1 utilisé pour la dectection enlever/inserrer une sd card
*
*	Timer 2 
*
*	A FAIRE : Definir une information qui permet à tout module I²C de savoir si la passerelle 
*	est définis comme principale -> remonter les informations vers un objet tier
*
*	permettre dans un futur le possibilité de remonté des infos vers un objet tier
*	-etat de relais
*	-type d'impulsions
*
*       Par défaut, les passerelle Cired - GSM se trouve à l'adresse 192.168.0.201
*
*
*	Format usine de la carte
*	connecter entre 6 et 2 durant l'alimentation
*	Connecteur
*	X		8
*	X		7
*	X		6	RESET	
*	X		5
*	X		4
*	X		3	GND
*	X		2
*	X		1
*
*
*****************************************************************************/

/* 19/11/2026 : correction affichage LED reception : zero barre si
 *              pas de service GSM ou SIM absente (sans reset modem). */
#include	"Main.h"
#include "A7670G_Config.h"



_FICD(ICS_PGD1 & JTAGEN_OFF)
_FOSCSEL(FNOSC_FRCPLL & IOL1WAY_OFF & IESO_OFF)
_FOSC(IOL1WAY_ON & OSCIOFNC_ON & FCKSM_CSECMD)
_FWDT(FWDTEN_ON & WINDIS_OFF & WDTPOST_PS16384 & WDTPRE_PR32 & PLLKEN_OFF)            
_FPOR (ALTI2C1_OFF & ALTI2C2_OFF & WDTWIN_WIN75)
_FGS(GWRP_OFF & GCP_OFF)

/*****************************************************************************
*    Variables	                             
*****************************************************************************/


volatile unsigned int GSM_Debug_Cause_Reset = 0;


// parametre reseau de la stack tcpip
APP_CONFIG 	AppConfig;

// parametre d'administration
ADMIN		adminConfig;

// nom de l'objet connecté
char		objetNom[EEPROM_OBJET_NOM_TAILLE];

// clé de validation ok/erreur
BOOL   		httpCiredKey = FALSE;

// etat d'init de la carte
BOOL		mainInit = FALSE;

BOOL		mainResetEEPROM = FALSE;
int			mainResetEEPROMTimeout = 0;

int			mainInitTimer = 0;
// reboot du module
BOOL		mainReboot = FALSE;
int			mainRebootTimer = 0;

// reseaux tcpip déconnecté
BOOL		tcpipDeconnect = TRUE;
int			tcpipPortRedirect;

// mise à jour des informations
#define		OBJET_TIMER_MAJ_TIMEOUT			3600
// la mise a jour tcpclient se fera 10 secondes apres les inits du pic
int			objetTimerMAJ = OBJET_TIMER_MAJ_TIMEOUT-10;

void __attribute__((__interrupt__)) _OscillatorFail(void);
void __attribute__((__interrupt__)) _AddressError(void);
void __attribute__((__interrupt__)) _MathError(void);
void __attribute__((__interrupt__)) _StackError(void);

void __attribute__((interrupt, no_auto_psv)) _OscillatorFail(void)
{

	INTCON1bits.OSCFAIL = 0;        //Clear the trap flag
	while(1);
}

void __attribute__((interrupt, no_auto_psv)) _AddressError(void)
{
	INTCON1bits.ADDRERR = 0;
	while(1);
}
void __attribute__((interrupt, no_auto_psv)) _StackError(void)
{
    INTCON1bits.STKERR = 0;
    while(1);
}

void __attribute__((interrupt, no_auto_psv)) _MathError(void)
{
    INTCON1bits.MATHERR = 0;
	while(1);
}

/*********************************************************************
 * Function:        void InitAppConfig(void)
 *
 * PreCondition:    MPFSInit() is already called.
 *
 * Input:           None
 *
 * Output:          Write/Read non-volatile config variables.
 *
 * Side Effects:    None
 *
 * Overview:        None
 *
 * Note:            None
 ********************************************************************/
// MAC Address Serialization using a MPLAB PM3 Programmer and 
// Serialized Quick Turn Programming (SQTP). 
// The advantage of using SQTP for programming the MAC Address is it
// allows you to auto-increment the MAC address without recompiling 
// the code for each unit.  To use SQTP, the MAC address must be fixed
// at a specific location in program memory.  Uncomment these two pragmas
// that locate the MAC address at 0x1FFF0.  Syntax below is for MPLAB C 
// Compiler for PIC18 MCUs. Syntax will vary for other compilers.
//#pragma romdata MACROM=0x1FFF0
static ROM BYTE SerializedMACAddress[6] = {MY_DEFAULT_MAC_BYTE1, MY_DEFAULT_MAC_BYTE2, MY_DEFAULT_MAC_BYTE3, MY_DEFAULT_MAC_BYTE4, MY_DEFAULT_MAC_BYTE5, MY_DEFAULT_MAC_BYTE6};

static void InitAppConfig(void)
{
	
	
	AppConfig.Flags.bIsDHCPEnabled = TRUE;
	AppConfig.Flags.bInConfigMode = TRUE;
	memcpypgm2ram((void*)&AppConfig.MyMACAddr, (ROM void*)SerializedMACAddress, sizeof(AppConfig.MyMACAddr));

	AppConfig.MyIPAddr.Val = MY_DEFAULT_IP_ADDR_BYTE1 | MY_DEFAULT_IP_ADDR_BYTE2<<8ul | MY_DEFAULT_IP_ADDR_BYTE3<<16ul | MY_DEFAULT_IP_ADDR_BYTE4<<24ul;
	AppConfig.DefaultIPAddr.Val = AppConfig.MyIPAddr.Val;
	AppConfig.MyMask.Val = MY_DEFAULT_MASK_BYTE1 | MY_DEFAULT_MASK_BYTE2<<8ul | MY_DEFAULT_MASK_BYTE3<<16ul | MY_DEFAULT_MASK_BYTE4<<24ul;
	AppConfig.DefaultMask.Val = AppConfig.MyMask.Val;
	AppConfig.MyGateway.Val = MY_DEFAULT_GATE_BYTE1 | MY_DEFAULT_GATE_BYTE2<<8ul | MY_DEFAULT_GATE_BYTE3<<16ul | MY_DEFAULT_GATE_BYTE4<<24ul;
	AppConfig.PrimaryDNSServer.Val = MY_DEFAULT_PRIMARY_DNS_BYTE1 | MY_DEFAULT_PRIMARY_DNS_BYTE2<<8ul  | MY_DEFAULT_PRIMARY_DNS_BYTE3<<16ul  | MY_DEFAULT_PRIMARY_DNS_BYTE4<<24ul;
	AppConfig.SecondaryDNSServer.Val = MY_DEFAULT_SECONDARY_DNS_BYTE1 | MY_DEFAULT_SECONDARY_DNS_BYTE2<<8ul  | MY_DEFAULT_SECONDARY_DNS_BYTE3<<16ul  | MY_DEFAULT_SECONDARY_DNS_BYTE4<<24ul;


	// Load the default NetBIOS Host Name
	memcpypgm2ram(AppConfig.NetBIOSName, (ROM void*)MY_DEFAULT_HOST_NAME, 16);
	FormatNetBIOSName(AppConfig.NetBIOSName);

}

/*****************************************************************************
* 
*		Type		: intéruption Timer 2
*
*		commentaire	: toute les 20ms
*		
*   	Entrée		: AUCUN
*		Sortie		: AUCUN
*                             
*****************************************************************************/
#define __T2_ISR    __attribute__((interrupt, shadow, auto_psv))

// compteur de calibrage seconde
int	T2_SecCal = 0;
int	T2_AlimReseaux = 0;
int	T2_cmd_I2C_timeout = 0;

void __T2_ISR _T2Interrupt(void) 
{
	int		i, j;
	
	
	// traitement faux appelle i²c
	// si on a recu un stop sur le bus, on l'adresse haute
	if(I2CSTATbits.P)
	{
		I2CADD = I2C_AdrH;
		// relacher SCL
		I2CCONbits.SCLREL = 1;	
	}
	
	// si commande i²c en cour
	if(I2C_Slave_Cmd_Start)
	{
		IFS0bits.T2IF = 0;
		return;
	}
	else
	{
		T2_cmd_I2C_timeout++;
		if(T2_cmd_I2C_timeout >= 10)
		{
			T2_cmd_I2C_timeout = 0;
			I2C_Slave_CmdI2C_End();
			
		}
		
	}
	
	if(Gsm_AT_Notif)
	{
		Gsm_AT_TimeOutPtr = 0;
		Gsm_AT_TimeOut = 0;
		
		// reponse at, debloc l'activation pile
		AlimPileBloc = FALSE;
		
	}
	// si commande at démarée, 
	if(Gsm_AT_Start)
	{
		Uart_Notif_RxTimeout++;	
		
		Gsm_AT_TimeOut++;
		if(Gsm_AT_TimeOut >
   			((Gsm_AT_Type == GSM_RESP_TYPE_SMS_SEND) ? 2500 : GSM_AT_TIMEOUT))
		{
			// timeout AT : memoriser l'echec sans interrompre I2C
			// on reinit le module gsm SIMCON
			Gsm_AT_TimeOutPtr++;
            GSM_Debug_AT_Echecs++;
            if(Gsm_AT_SMS_Send || Gsm_AT_Type == GSM_RESP_TYPE_SMS_SEND ||
               Gsm_AT_Type == GSM_RESP_TYPE_SMS_SEND_NOTIF)
                Gsm_SMS_Signaler_Timeout();
	
			//if(!Gsm_ErreurBuffer())
			//{
				Uart_Notif_Rx = FALSE;
				Uart_Notif_RxTimeout = 0;
				
				// signal la reponse traitée
				Gsm_AT_Notif = FALSE;	
				// pres pour envoyer une nouvelle commande AT
				Gsm_AT_Start = FALSE;
	
				//
				Gsm_AT_TimeOut = 0;
				
				// reset info demande de sms a envoyer
				Gsm_AT_SMS_Send = FALSE;
				Gsm_AT_SMS_Send_Valider = FALSE;
				
				UART_Buffer_Flush();
			//}	
		}
	}
	else
	{
		Uart_Notif_RxTimeout = 0;
		Gsm_AT_TimeOut = 0;
	}
			
	// si les inits du gsm sont terminées	
	if(Gsm_Config_Type == GSM_CONFIG_NULL)
	{
		if(!Gsm_AT_Start && !Gsm_AT_Notif && !Gsm_AT_SMS_Send)
		{
			// demande status reseaux gsm
			if(!Gsm_Req_Indicator_control_Test)
			{
				Gsm_Req_Indicator_control_Timeout++;
				if(Gsm_Req_Indicator_control_Timeout > GSM_REQ_TIMEOUT)
				{
					// demande de test du reseaux gsm
					Gsm_Req_Indicator_control_Test = TRUE;
					Gsm_Req_Indicator_control_Timeout = 0;
					// pointeur cmd at
					Gsm_Req_Indicator_Control_Ptr = 0;
				}
			}
			// demande status température
			if(!Gsm_Req_Temp_Test)
			{
				Gsm_Req_Temp_Timeout++;
				if(Gsm_Req_Temp_Timeout > GSM_REQ_TIMEOUT / 2)
				{
					// demande de test du reseaux gsm
					Gsm_Req_Temp_Test = TRUE;
					Gsm_Req_Temp_Timeout = 0;
					// pointeur cmd at
					Gsm_Req_Temp_Ptr = 0;
				}
			}
			// timeout liste des sms recu
			if(!Gsm_SMS_Req_Liste)
			{
				Gsm_SMS_Req_Liste_TimeOut++;
				if(Gsm_SMS_Req_Liste_TimeOut > GSM_REQ_TIMEOUT)
				{
					Gsm_SMS_Req_Liste_TimeOut = 0;
					Gsm_SMS_Req_Liste = TRUE;
				}
			}
	
		}
	
	}
	if(Gsm_AT_SMS_Send)
	{
		// si ce flag est à un on attend une reponse d'un sms bien envoyé
		Gsm_AT_SMS_Send_Timeout++;
		// 2600 * 20 ms = 52 secondes : delai SMS A7670G valide
	if(Gsm_AT_SMS_Send_Timeout >= 2600)
		{
    	Gsm_SMS_Signaler_Timeout();
    	Gsm_AT_SMS_Send = FALSE;
    	Gsm_AT_SMS_Send_Valider = FALSE;
		}
		Gsm_SMS_Req_Liste_TimeOut = 0;
		Gsm_Req_Indicator_control_Timeout = 0;
		Gsm_Req_Temp_Timeout = 0;
	}
	else
		Gsm_AT_SMS_Send_Timeout = 0;
	
	// reset eeprom
	// non
	if(RESET_IO)
	{
		// service Gsm
		if(!A7670G_SIM_ABSENT)
		{
			if(Gsm_CodePinError)
			{
				Gsm_Reseaux_Signal_Timeout++;
				if(Gsm_Reseaux_Signal_Timeout > GSM_SIGNAL_TIMEOUT*2)
				{
					LED_GSM_RES1 = !LED_GSM_RES1;Nop();
					LED_GSM_RES2 = !LED_GSM_RES2;Nop();
					LED_GSM_RES3 = !LED_GSM_RES3;Nop();
					LED_GSM_RES4 = !LED_GSM_RES4;Nop();
					LED_GSM_SIGNAL_SERV = !LED_GSM_SIGNAL_SERV;Nop();
								
					Gsm_Reseaux_Signal_Timeout = 0;
				}
			}
			else
			{				
				if(Gsm_Info_Reseaux_Service)
				{
					LED_GSM_SIGNAL_SERV = 1;
					Gsm_Reseaux_Service_Timeout = 0;
				}
				else
				{
					Gsm_Reseaux_Service_Timeout++;
					if(Gsm_Reseaux_Service_Timeout > GSM_SIGNAL_TIMEOUT)
					{
						LED_GSM_SIGNAL_SERV = !LED_GSM_SIGNAL_SERV;
						Gsm_Reseaux_Service_Timeout = 0;
					}	
				}
                /* La mesure CSQ peut rester memorisee apres perte du reseau.
                 * Eteindre physiquement les 4 LED tant que le service est
                 * absent ; l'actualisation normale reprendra au retour. */
                if(!Gsm_Info_Reseaux_Service || Gsm_SIM_Etat == GSM_SIM_ABSENTE)
                {
                    LED_GSM_RES1 = 0;
                    LED_GSM_RES2 = 0;
                    LED_GSM_RES3 = 0;
                    LED_GSM_RES4 = 0;
                    Gsm_Info_Reseaux_Init = TRUE;
                }
				if(Gsm_Info_Reseaux_Service && Gsm_SIM_Etat != GSM_SIM_ABSENTE)
				{
					// si on est en mode test reseaux, on fait clignoter les leds du niveau du réseau
					if(AlimReseauxTest)
					{
						// signal Gsm
						if(Gsm_Info_Reseaux_Init)
						{
							Gsm_Info_Reseaux_Init = FALSE;
							LED_GSM_RES1 = LED_GSM_RES2 = LED_GSM_RES3 = LED_GSM_RES4 = 0;
							if(Gsm_Info_Reseaux_Signal >= 1) 
							LED_GSM_RES1 = 1;
						
							if(Gsm_Info_Reseaux_Signal >= 2) 
							LED_GSM_RES2 = 1;
				
							if(Gsm_Info_Reseaux_Signal >= 3) 
							LED_GSM_RES3 = 1;
				
							if(Gsm_Info_Reseaux_Signal >= 4) 
							LED_GSM_RES4 = 1;
						}
				
						T2_AlimReseaux++;
						if(T2_AlimReseaux > 20)
						{
							T2_AlimReseaux = 0;
							
							if(Gsm_Info_Reseaux_Signal >= 1) 
								LED_GSM_RES1 = !LED_GSM_RES1;
							else
								LED_GSM_RES1 = 0;
							if(Gsm_Info_Reseaux_Signal >= 2) 
								LED_GSM_RES2 = !LED_GSM_RES2;
							else
								LED_GSM_RES2 = 0;
							if(Gsm_Info_Reseaux_Signal >= 3) 
								LED_GSM_RES3 = !LED_GSM_RES3;
							else
								LED_GSM_RES3 = 0;
							if(Gsm_Info_Reseaux_Signal >= 4) 
								LED_GSM_RES4 = !LED_GSM_RES4;
							else
								LED_GSM_RES4 = 0;
						}													
					}
					else
					{
						LED_GSM_RES1 = LED_GSM_RES2 = LED_GSM_RES3 = LED_GSM_RES4 = 0;
						if(Gsm_Info_Reseaux_Signal >= 1) 
						LED_GSM_RES1 = 1;
					
						if(Gsm_Info_Reseaux_Signal >= 2) 
						LED_GSM_RES2 = 1;
			
						if(Gsm_Info_Reseaux_Signal >= 3) 
						LED_GSM_RES3 = 1;
			
						if(Gsm_Info_Reseaux_Signal >= 4) 
						LED_GSM_RES4 = 1;
					}
							
					Gsm_Reseaux_Service_Timeout = 0;
				}
			}
		}
		else
		{
			
			Gsm_Reseaux_Signal_Timeout++;
			if(Gsm_Reseaux_Signal_Timeout > GSM_SIGNAL_TIMEOUT)
			{
				LED_GSM_RES1 = !LED_GSM_RES1;Nop();
				LED_GSM_RES2 = !LED_GSM_RES2;Nop();
				LED_GSM_RES3 = !LED_GSM_RES3;Nop();
				LED_GSM_RES4 = !LED_GSM_RES4;Nop();
				LED_GSM_SIGNAL_SERV = !LED_GSM_SIGNAL_SERV;Nop();
							
				Gsm_Reseaux_Signal_Timeout = 0;
			}	
		}	
	}
	// oui
	if((!RESET_IO && A7670G_SIM_ABSENT) || mainResetEEPROM)
	{
		
		if(mainResetEEPROMTimeout >= 100)
			i = GSM_SIGNAL_TIMEOUT/4;
		else
			i = GSM_SIGNAL_TIMEOUT/2;
		// on le signal
		Gsm_Reseaux_Signal_Timeout++;
		if(Gsm_Reseaux_Signal_Timeout > i)
		{
			LED_GSM_RES1 = !LED_GSM_RES1;Nop();
			LED_GSM_RES2 = !LED_GSM_RES2;Nop();
			LED_GSM_RES3 = !LED_GSM_RES3;Nop();
			LED_GSM_RES4 = !LED_GSM_RES4;Nop();
			LED_GSM_SIGNAL_SERV = !LED_GSM_SIGNAL_SERV;Nop();
							
			Gsm_Reseaux_Signal_Timeout = 0;
		}
	}
	/***************************************************************
	* procédure de reset
	***************************************************************/
	if(A7670G_SIM_ABSENT && !mainResetEEPROM)
	{
		if(RESET_IO)
		{
			// reinit timer
			mainResetEEPROMTimeout = 0;
		}
		else
		{
			// inc le timer
			mainResetEEPROMTimeout++;
			if(mainResetEEPROMTimeout >= 100)
				mainResetEEPROMTimeout = 100;
		}
	}			
	
	// calibrage seconde
	if(T2_SecCal >= 50)
	{
		// traite les fonctions timer alerte
		Alerte_Timer();
		// traite les fonctions timer gsm
		Gsm_Timer();
        Gsm_SMS_Timer();
		// traite les fonctions timer alim
		Alim_Timer();
						
		// decrément compteur de main init
		mainInitTimer--;
		if(mainInitTimer <= 0)
			mainInitTimer = 0;
			
		// test si les droits d'admin sont en timeout
		if(adminConfig.droitsEcriture == ADMIN_DROITS_TIMEOUT)
		{
			adminConfig.droitsEcritureTimeout--;
			if(adminConfig.droitsEcritureTimeout <= 0)
			{
				// timeout écoulé, on retire les droits d'admin
				adminConfig.droitsEcriture = ADMIN_DROITS_OFF;
				adminConfig.droitsEcritureTimeout = 0;			
			}
		}
		
		// toutes les 5 minutes (5 sec pour le test), on remonte l'information
		// au portail cired (si il y en a un) les informations de l'objet connecté
		if(objetTimerMAJ <= OBJET_TIMER_MAJ_TIMEOUT)
			objetTimerMAJ++;
		if(objetTimerMAJ >= OBJET_TIMER_MAJ_TIMEOUT)
		{
					
			// remonte l'information
			for(j=0 ; j<TCPIP_CLIENT_NUM ; j++)
			{
				// si objet connecté de type serveur linux, objet libre ?
				if(tcpipClient[j].type == OBJET_CIRED_SERVEUR)
				{
					for(i=0 ; i<sizeof(tcpipClient[j].cmd) ; i++)
					{
						if(tcpipClient[j].cmd[i] == TCPIP_CLIENT_CMD_AUCUNE)
						{
							// commande de mise à jour ip sur serveur linux
							tcpipClient[j].cmd[i] = TCPIP_CLIENT_CMD_SERVEUR_LINUX_MAJ_IP;
							break;
						}
					}
				}
			}

			
			objetTimerMAJ = 0;			
		}
		
		if(mainReboot)
			mainRebootTimer++;
		
		
					
		T2_SecCal = 0;
	}
	else
		T2_SecCal++;
		

	IFS0bits.T2IF = 0;	
}


/*****************************************************************************
*    
*		Fonction principales du programmes
*	                             
*****************************************************************************/
int main()
{
	
	
    GSM_Debug_Cause_Reset = RCON;
    // Capture avant Pic_Init(), qui remet RCON a zero.
	
	
	// init générale
	General_Init();	 

	// au demarage on fixe le timer de reboot alim gsm en fin pour focer ce reboot
	// a chaque reboot du programme
	//Gsm_Reset_SIM900_TimeOut = 86400; 
	while(1)
	{
		ClrWdt();
		 
		// stop les int
		InterruptionControl(FALSE);
		
		// demande de reboot, après 5 secondes
		if(mainReboot && mainRebootTimer >= 5)
		{
			mainReboot = FALSE;
			mainRebootTimer = 0;
			while(1) Led_Reset_Watchdog();
		}
		

		// RESET EEPROM
		if(!RESET_IO && mainResetEEPROMTimeout >= 100 && A7670G_SIM_ABSENT)
		{
			
			InterruptionControl(TRUE);
			mainResetEEPROM = TRUE;
 			reset_EEPROM();	
			mainResetEEPROM = FALSE;
			InterruptionControl(FALSE);
			
		}
		// si la prise TCPIP est branchée
		if(!tcpipDeconnect)
		{
			
	        // processus server/TCPIP
	        StackTask();
	        StackApplications();
			// processus Client TCPIP
	  		TCPClient_Process();
  		}
 		// reactive les int
		InterruptionControl(TRUE);
		 		         
		// information serveur TCPIP et reception packet TCPIP
		LED_TCPIP = ENC100_LEDB;	
		// si prise tcpip débranchée
		if(!ENC100_LEDA && !tcpipDeconnect)
		{
			tcpipDeconnect = TRUE;	
			AlerteFlag[ALERTE_TCPIP_CABLE].trigger = TRUE;
		}
		if(ENC100_LEDA)
			tcpipDeconnect = FALSE;
		
        /* La surveillance GSM s'execute dans Gsm_Timer() (1 Hz),
         * y compris lorsqu'un SMS ou l'automate AT reste occupe. */
 	  	// processus I²C
	  	I2C_Process();
	  		 		
 	  	// process alim 
	  	Alim_Process();
	  		 
		// Antirafale SMS : traiter les abandons meme sans reseau/STA.
		Gsm_SMS_Controle();

	  	// process des alertes
	  	Alerte_Process();
	  		 	  	
		// process Gsm
		Gsm_Process();
		  	
  		// processus UART
  		UART1_Process();


		  		 		
	}
	
	return 0;
}

/*****************************************************************************
* 
*		Type		: Mapping des PINs du µc
*
*		commentaire	: 
*		
*   	Entrée		: AUCUN
*		Sortie		: AUCUN
*                             
*****************************************************************************/
void Mapping_Init()
{
	// dévérouillage de la sécurité mapping
	__builtin_write_OSCCONL(OSCCON & 0x40);  
	   
	/********************************************************************
	*		ENCX24J600 I/O pins
	********************************************************************/
	// SCK OUT sur RP56
	ENC100_SCK_TRIS = 0;
	// SDI IN sur RP54
	ENC100_SDI_TRIS 	= 1;
	// SDO OUT sur RP55
	ENC100_SDO_TRIS 	= 0;
 	ENC100_INT_TRIS 	= 1;
 	
 	ENC100_CS_TRIS 		= 0;	
	ENC100_CS_IO 		= 1;

	
	ENC100_LEDA_TRIS 	= 1;
	ENC100_LEDB_TRIS	= 1;
	
	/*************** UART1 *******************/
	// U1TX OUT sur RP55
	UART_TX_TRIS		= OUTPUT;
	RPOR5bits.RP55R 	= 1;
	// U1RX IN sur RP56
	UART_RX_TRIS		= INPUT;
	RPINR18bits.U1RXR 	= 56;
		
	/***************** SPI2 pour l'eeprom *********************************/
    // SCK OUT sur RP400
    EEPROM_SCK_TRIS = 0;
    RPOR3bits.RP40R = 9;
    // SDI IN sur RP38
    EEPROM_SDI_TRIS = 1;
    RPINR22bits.SDI2R = 38;
    // SDO OUT sur RP39
    EEPROM_SDO_TRIS = 0;
    RPOR2bits.RP39R = 8;

	/*************** INT1 *******************/
	// interuption externe 1 sur RP41
	RPINR0bits.INT1R = 41;
	// interuption externe 2 sur RP41
	RPINR1bits.INT2R = 41;
			
    // vérouillage de la sécurité mapping
    __builtin_write_OSCCONL(OSCCON | 0x40);
}

/*****************************************************************************
* 
*		Type		: Init du µc
*
*		commentaire	: 
*		
*   	Entrée		: AUCUN
*		Sortie		: AUCUN
*                             
*****************************************************************************/
void Pic_Init()
{
	OSCCONbits.NOSC = 1;
	
	CLKDIVbits.DOZE = 0;
	
	CLKDIVbits.FRCDIV = 0;
	CLKDIVbits.PLLPRE = 0;
	CLKDIVbits.PLLPOST = 0b00;
		
	PLLFBDbits.PLLDIV = 0b00011111;//0b00111111;

	RCON = 0;
	
	while(OSCCONbits.LOCK!=1);
		

   	I2C1CON = 0;
   	I2C2CON = 0;
   	
	ANSELA = 0;
	ANSELB = 0;
	ANSELC = 0;
	ANSELE = 0;
	
	ODCA = 0;
	ODCB = 0;
	ODCC = 0;
	ODCD = 0;
	ODCE = 0;
	ODCF = 0;
	
	LATA = 0;
	LATB = 0;
	LATC = 0;
	LATD = 0;
	LATE = 0;

	CNENA = 0;
	CNENB = 0;
	CNENC = 0;
	CNEND = 0;
	CNENE = 0;
			
	CNPDA = 0;
	CNPDB = 0;
	CNPDC = 0;
	CNPDD = 0;
	CNPDE = 0;
	
	CNPUA = 0;
	CNPUB = 0;
	CNPUC = 0;
	CNPUD = 0;
	CNPUE = 0;
			
	AD1CON1 = 0;
	AD1CON2 = 0;
	AD1CON3 = 0;
	AD1CON4 = 0;
		
	AD1CHS0 = 0;
	AD1CSSH = 0;
	AD1CSSL = 0;
	
	U2MODE 	= 0;
	
	// Reset IO 
	RESET_IO_TRIS = INPUT;
	
	// LED	
	LED_GSM_SIGNAL_SERV_TRIS = OUTPUT;
	
	LED_GSM_RES1_TRIS = OUTPUT; 
	LED_GSM_RES2_TRIS = OUTPUT;
	LED_GSM_RES3_TRIS = OUTPUT;
	LED_GSM_RES4_TRIS = OUTPUT;

	LED_TCPIP_TRIS = OUTPUT;
	LED_I2C_TRIS = OUTPUT;
			
	/******** int externe 1 utilisé pour signalé la réinsertion de la Sd Carte *********/
	// interuption externe 1
	// active sur front montant
	INTCON2bits.INT1EP 	= 1;
	// active interuption externe 1
	IFS1bits.INT1IF 	= 0;
	IEC1bits.INT1IE 	= 0; /* A7670G: no hardware SIM detect */
	// priorité de l'intérruption int1	
   	IPC5bits.INT1IP 	= 3;
   
	/******** int externe 2 utilisé pour signalé la réinsertion de la Sd Carte *********/
	// interuption externe 1
	// active sur front descendant
	INTCON2bits.INT2EP 	= 0;
	// active interuption externe 1
	IFS1bits.INT2IF 	= 0;
	IEC1bits.INT2IE 	= 1;
	// priorité de l'intérruption int1	
   	IPC7bits.INT2IP 	= 3;
   	

   				
	/******** timer 2 *********/
	// Initialisation du Timer 2
	// déactive timer 2
	T2CONbits.TON   = 0; 
	// timer clock source. Fosc/4     
	T2CONbits.TCS   = 0; 
	// 16 bits
	T2CONbits.T32  = 0;
	// prescaler ratio TCKPS1:TCKPS0 bits     
	T2CONbits.TCKPS1 = 1; 
	T2CONbits.TCKPS0 = 1; 
	// Gated time accumulation mode disabled    
	T2CONbits.TGATE = 0;      

	// 
	PR2				= 2370;
	TMR2            = 0;      
	// reinit interruption timer 2
	IFS0bits.T2IF   = 0; 
	IEC0bits.T2IE 	= 1;
	// mise en route timer 2    
	T2CONbits.TON   = 1;
	
   	// priorité int TIMER2 
   	IPC1bits.T2IP 	= 3;
   	
   		
	INTCON2bits.GIE = 1;
}

/*****************************************************************************
* 
*		Type		: Init general du programme
*
*		commentaire	: 
*		
*   	Entrée		: AUCUN
*		Sortie		: AUCUN
*                             
*****************************************************************************/
void General_Init()
{	
	// debut des inits
	mainInit = FALSE;

	
	// watchdog OFF
	RCONbits.SWDTEN = 0;
	
	// mapping du pic		
	Mapping_Init();
	// init du pic
	Pic_Init();

	// init EEPROM
	EEPROMInit();
		
	// init alim
	Alim_Init();
	
	// Chargement de la configuration TCPIP par défaut
	InitAppConfig();
			
	// Initialize stack-related hardware components that may be 
	// required by the UART configuration routines
    TickInit();
	MPFSInit();
	 	
	// Initialize core stack layers (MAC, ARP, TCP, UDP) and
	// application modules (HTTP, SNMP, etc.)
    StackInit();
   	
	// init Gsm
	Gsm_Init();

	// uart
	UART1_Init();
	
	// i2c
	I2C_Init();
	
	// lecture des droits
	config_Read_Droits();
	
	// lecture des configs 
	config_Read_IP();
	config_Read_LoginPass();
	config_Read_reseauxCired();
	config_Read_tcpipClient();
	config_Read_ObjetNom();
	config_Read_pin();
	 
	// info cryptage
	config_Read_cKey();
	
	// alerte
	alerte_Read_Etat();
	
	ClrWdt();
	// watchdog ON
	RCONbits.SWDTEN = 1;
	ClrWdt();
	
	// une fois les init pic terminé, on lance un timer de 5
	// pendant la quelle un reset eeprom est possible
	// test gsm
	// reset eeprom
	mainInitTimer = 5;
		
	// A7670G : aucune alimentation par batterie
	ALIM_BAT_CONTROL = 0;

	// fin des inits
	mainInit = TRUE;

	// Signal avec un sms le reboot du systeme
	AlerteFlag[ALERTE_REBOOT].trigger = TRUE; 
	AlerteMail[ALERTE_REBOOT].trigger = TRUE; 
	
}


/*****************************************************************************
* 
*		Type		: controle des interruptions
*
*		commentaire	: 
*		
*   	Entrée		: bool active -> activer/désactiver les intérruptions
*                             
*****************************************************************************/
void InterruptionControl(BOOL active)
{
	
	if(active)
	{
		// timer 2
		IEC0bits.T2IE = 1;
		// i²c
	//	SI2CIE = 1;
		// uart 1 Rx
	//	IEC0bits.U1RXIE = 1;
		// interruption externe 1 et 2
		IEC1bits.INT1IE = 0; /* A7670G: no SIM detect */
		IEC1bits.INT2IE = 1;		
	}
	else
	{
		// timer 2
		IEC0bits.T2IE = 0;
		// i²c
	//	SI2CIE = 1;
		// uart 1 Rx
	//	IEC0bits.U1RXIE = 0;
		// interruption externe 1 et 2
		IEC1bits.INT1IE = 0;
		IEC1bits.INT2IE = 0;
			
	}
}


/*****************************************************************************
* 
*		Type		:	Signalement d'un attente reset par watchdog
*		
*		commentaire	:	
*
*		Entrée		:	
*		Sortie		:	
*						
*                                
*****************************************************************************/
void Led_Reset_Watchdog()
{
	int i, j;
	
	Nop();
	Nop();
	
	i = j = 0;
	while(i < 10000) 
	{
		j = 0;
		while(j < 60)j++; 
			i++;
	}
	
	Nop();
	Nop();
	Nop();
	
	LED_GSM_RES1 = !LED_GSM_RES1;Nop();
	LED_GSM_RES2 = !LED_GSM_RES2;Nop();
	LED_GSM_RES3 = !LED_GSM_RES3;Nop();
	LED_GSM_RES4 = !LED_GSM_RES4;Nop();
	LED_GSM_SIGNAL_SERV = !LED_GSM_SIGNAL_SERV;Nop();
	
	LED_TCPIP = !LED_TCPIP;Nop();
	LED_I2C = !LED_I2C;Nop();	
}


