/*****************************************************************************
 *
 * Basic access to SPI EEPROM 25LC1024-E/SN (1 Mbit).
 *
 *****************************************************************************
 * FileName:        25LC256.c
 * Dependencies:    MainDemo.h
 * Processor:       PIC24
 * Compiler:       	MPLAB C30 V3.00
 * Linker:          MPLAB LINK30
 * Company:         Microchip Technology Incorporated
 *
 * Software License Agreement
 *
 * Copyright © 2007 Microchip Technology Inc.  All rights reserved.
 * Microchip licenses to you the right to use, modify, copy and distribute
 * Software only when embedded on a Microchip microcontroller or digital
 * signal controller, which is integrated into your product or third party
 * product (pursuant to the sublicense terms in the accompanying license
 * agreement).  
 *
 * You should refer to the license agreement accompanying this Software
 * for additional information regarding your rights and obligations.
 *
 * SOFTWARE AND DOCUMENTATION ARE PROVIDED “AS IS” WITHOUT WARRANTY OF ANY
 * KIND, EITHER EXPRESS OR IMPLIED, INCLUDING WITHOUT LIMITATION, ANY WARRANTY
 * OF MERCHANTABILITY, TITLE, NON-INFRINGEMENT AND FITNESS FOR A PARTICULAR
 * PURPOSE. IN NO EVENT SHALL MICROCHIP OR ITS LICENSORS BE LIABLE OR
 * OBLIGATED UNDER CONTRACT, NEGLIGENCE, STRICT LIABILITY, CONTRIBUTION,
 * BREACH OF WARRANTY, OR OTHER LEGAL EQUITABLE THEORY ANY DIRECT OR INDIRECT
 * DAMAGES OR EXPENSES INCLUDING BUT NOT LIMITED TO ANY INCIDENTAL, SPECIAL,
 * INDIRECT, PUNITIVE OR CONSEQUENTIAL DAMAGES, LOST PROFITS OR LOST DATA,
 * COST OF PROCUREMENT OF SUBSTITUTE GOODS, TECHNOLOGY, SERVICES, OR ANY
 * CLAIMS BY THIRD PARTIES (INCLUDING BUT NOT LIMITED TO ANY DEFENSE THEREOF),
 * OR OTHER SIMILAR COSTS.
 *
 * Author               Date        Comment
 *~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 * Anton Alkhimenok		07/10/07	...
 *****************************************************************************/

#include "Main.h"

/* 25/11/2026 - 25LC1024-E/SN : constantes locales de securite.
 * La routine EEPROMWriteArray utilise ces valeurs meme si le projet
 * pointe par erreur vers une ancienne version de EEPROM.h.
 * Verifier egalement que le bon EEPROM.h a ete remplace. */
#define EEPROM_25LC1024_TOTAL_BYTES (131072UL)
#define EEPROM_25LC1024_PAGE_SIZE   (256U)
#define EEPROM_25LC1024_PAGE_MASK   (0x00FFU)


/************************************************************************
* Function: EEPROMInit                                                  
*                                                                       
* Overview: this function setup SPI and IOs connected to EEPROM
*                                                                       
* Input: none                                                          
*                                                                       
* Output: none
*                                                                       
************************************************************************/
void EEPROMInit()
{

	EEPROM_HOLD_TRIS = 0;
	EEPROM_HOLD = 1;
	
	EEPROM_WP_TRIS = 0;
	EEPROM_WP = 1;
    // Set IOs directions for EEPROM SPI
    EEPROM_SS_PORT = 1;
    EEPROM_SS_TRIS = 0;
    		
    // Initialize SPI
    SPI2STAT = 0;
    SPI2CON1 = 0b0000000000000000; 
    SPI2CON1bits.MSTEN = 1; 
    SPI2CON2 = 0;
    SPI2CON1bits.MODE16 = 0;
    SPI2CON1bits.CKE = 0;
    SPI2CON1bits.CKP = 1;
    SPI2CON1bits.SMP = 1;
    SPI2STATbits.SPIEN = 1;
      
}

/************************************************************************
* Function SPIPut(BYTE data)                                                       
*                                                                       
* Overview:  this function sends a byte                     
*                                                                       
* Input: byte to be sent
*                                                                       
* Output: none
*                                                                       
************************************************************************/           
void SPIPut(BYTE data)
{
    // Wait for free buffer
    while(SPI2STATbits.SPITBF);
    SPI2BUF = data;
    // Wait for a data byte reception
    while(SPI2STATbits.SPIRBF == 0);
}

/************************************************************************
* Macros SPIGet()                                                       
*                                                                       
* Overview:  this macros gets a byte from SPI                      
*                                                                       
* Input: none
*                                                                       
* Output: none
*                                                                       
************************************************************************/           
#define SPIGet() SPI2BUF

/************************************************************************
* Function: void EEPROMWriteByte(BYTE data, WORD address)                                           
*                                                                       
* Overview: this function writes a byte to the address specified
*                                                                       
* Input: data to be written and address
*                                                                       
* Output: none                                 
*                                                                       
************************************************************************/
void EEPROMWriteByte(BYTE data, DWORD address)
{
    // par sécurité on clear le watchdog
 	ClrWdt();
 		
    EEPROMWriteEnable();
    EEPROMSSLow();

    SPIPut(EEPROM_CMD_WRITE);
    SPIGet();

    SPIPut(((DWORD_VAL)address).v[2]);
    SPIGet();
    
    SPIPut(((DWORD_VAL)address).v[1]);
    SPIGet();

    SPIPut(((DWORD_VAL)address).v[0]);
    SPIGet();

    SPIPut(data);
    SPIGet();

    EEPROMSSHigh();

    // Wait for write end
    while(EEPROMReadStatus().Bits.WIP);
}

/************************************************************************
* Function: BYTE EEPROMReadByte(WORD address)             
*                                                                       
* Overview: this function reads a byte from the address specified         
*                                                                       
* Input: address                                                     
*                                                                       
* Output: data read
*                                                                       
************************************************************************/

BYTE EEPROMReadByte(DWORD address){
BYTE temp;
    EEPROMSSLow();


    SPIPut(EEPROM_CMD_READ);
    SPIGet();

    SPIPut(((DWORD_VAL)address).v[2]);
    SPIGet();
    
    SPIPut(((DWORD_VAL)address).v[1]);
    SPIGet();

    SPIPut(((DWORD_VAL)address).v[0]);
    SPIGet();

    SPIPut(0);
    temp = SPIGet();

    EEPROMSSHigh();
    return temp;
}

/************************************************************************
* Function: void EEPROMWriteWord(WODR data, WORD address)                                           
*                                                                       
* Overview: this function writes a 16-bit word to the address specified
*                                                                       
* Input: data to be written and address
*                                                                       
* Output: none                                                         
*                                                                       
************************************************************************/
void EEPROMWriteWord(WORD data, DWORD address)
{
    EEPROMWriteByte(((WORD_VAL)data).v[0],address);
    EEPROMWriteByte(((WORD_VAL)data).v[1],address+1);
}

/************************************************************************
* Function: WORD EEPROMReadWord(WORD address)             
*                                                                       
* Overview: this function reads a 16-bit word from the address specified         
*                                                                       
* Input: address                                                     
*                                                                       
* Output: data read
*                                                                       
************************************************************************/
WORD EEPROMReadWord(DWORD address){
WORD_VAL temp;

    temp.v[0] = EEPROMReadByte(address);
    temp.v[1] = EEPROMReadByte(address+1);

    return temp.Val;
}

/************************************************************************
* Function: EEPROMWriteEnable()                                         
*                                                                       
* Overview: this function allows write/erase EEPROM. Must be called  
* before every write/erase command.                                         
*                                                                       
* Input: none                                                          
*                                                                       
* Output: none                                 
*                                                                       
************************************************************************/
void EEPROMWriteEnable(){
    EEPROMSSLow();
    SPIPut(EEPROM_CMD_WREN);
    SPIGet();
    EEPROMSSHigh();
}

/************************************************************************
* Function: EEPROMReadStatus()                                          
*                                                                       
* Overview: this function reads status register
*                                                                       
* Input: none                                                          
*                                                                       
* Output: status register value
*                                                                       
************************************************************************/
union _EEPROMStatus_ EEPROMReadStatus(){
BYTE temp;

    EEPROMSSLow();
    SPIPut(EEPROM_CMD_RDSR);
    SPIGet();

    SPIPut(0);
    temp = SPIGet();
    EEPROMSSHigh();

    return (union _EEPROMStatus_)temp;
}

/************************************************************************
* Function: BYTE EEPROMWriteArray(DWORD address, BYTE* pData, nCount)
*                                                                       
* Overview: this function writes a data array at the address specified
*                                                                       
* Input: flash memory address, pointer to the data array, data number
*                                                                       
* Output: return 1 if the operation was successfull
*                                                                     
************************************************************************/
/* 25/11/2026 : ecriture multi-octets correcte pour la 25LC1024.
 * - adresse SPI sur TROIS octets (comme EEPROMWriteByte)
 * - aucune commande WRITE ne traverse une page physique de 256 octets
 * - verifications apres ecriture ; interface historique 1/0 conservee
 * - boucle synchrone conservee pour ne pas modifier la pile SPI existante.
 * IMPORTANT : appeler uniquement pour une sauvegarde planifiee, car
 * cette fonction reste bloquante pendant les cycles internes EEPROM. */
BYTE EEPROMWriteArray(DWORD address, BYTE* pData, WORD nCount)
{
    DWORD addr;
    WORD restant;
    WORD bloc;
    WORD i;
    BYTE* p;

    if(nCount == 0)
        return 1;
    if(pData == NULL || address >= EEPROM_25LC1024_TOTAL_BYTES ||
       (DWORD)nCount > (EEPROM_25LC1024_TOTAL_BYTES - address))
        return 0;

    addr = address;
    restant = nCount;
    p = pData;

    while(restant != 0)
    {
        /* Place restante dans la page de 256 octets courante. */
        bloc = (WORD)(EEPROM_25LC1024_PAGE_SIZE - (WORD)(addr & EEPROM_25LC1024_PAGE_MASK));
        if(bloc > restant)
            bloc = restant;

        EEPROMWriteEnable();
        EEPROMSSLow();
        SPIPut(EEPROM_CMD_WRITE);
        SPIGet();
        SPIPut(((DWORD_VAL)addr).v[2]);
        SPIGet();
        SPIPut(((DWORD_VAL)addr).v[1]);
        SPIGet();
        SPIPut(((DWORD_VAL)addr).v[0]);
        SPIGet();

        for(i = 0; i < bloc; i++)
        {
            ClrWdt();
            SPIPut(p[i]);
            SPIGet();
        }
        EEPROMSSHigh();
        while(EEPROMReadStatus().Bits.WIP)
            ClrWdt();

        /* Verification immediate de chaque page ecrite. */
        for(i = 0; i < bloc; i++)
        {
            ClrWdt();
            if(EEPROMReadByte(addr + i) != p[i])
                return 0;
        }
        addr += bloc;
        p += bloc;
        restant -= bloc;
    }
    return 1;
}

/************************************************************************
* Function: void EEPROMReadArray(WORD address, BYTE* pData, nCount)
*                                                                       
* Overview: this function reads data into buffer specified
*                                                                       
* Input: flash memory address, pointer to the data buffer, data number
*                                                                       
************************************************************************/
void EEPROMReadArray(DWORD address, BYTE* pData, WORD nCount)
{
    EEPROMSSLow();

    SPIPut(EEPROM_CMD_READ);
    SPIGet();

    SPIPut(((DWORD_VAL)address).v[2]);
    SPIGet();

    SPIPut(((DWORD_VAL)address).v[1]);
    SPIGet();

    SPIPut(((DWORD_VAL)address).v[0]);
    SPIGet();

    while(nCount--){
	    ClrWdt();
	    
        SPIPut(0);
        *pData++ = SPIGet();
    }

    EEPROMSSHigh();
}

