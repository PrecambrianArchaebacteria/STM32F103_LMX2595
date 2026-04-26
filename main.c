/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
//--------------------------------------------------------------------------------------
#define LMX2595_OUT_MUX_ChannelDivider	0
#define LMX2595_OUT_MUX_VCO            	1
#define LMX2595_OUT_MUX_HiZ            	3
#define LMX2595_ND_MODE_Integer        	0
#define LMX2595_ND_MODE_Fractional1    	1
#define LMX2595_ND_MODE_Fractional2    	2
#define LMX2595_ND_MODE_Fractional3    	3
#define LMX2595_ND_MODE_Fractional4    	4

typedef struct
	{
	SPI_HandleTypeDef* hspi;
	GPIO_TypeDef* cs_port;
	uint16_t cs_n;
	} LMX2595_SPI_HandleTypeDef;
//--------------------------------------------------------------------------------------
typedef struct
	{
	LMX2595_SPI_HandleTypeDef* lmx2595_hspi;
    uint8_t  power; 																	// mean power disable = 0
	uint8_t  ndmode;																	// Режим (0 = целочисленный)
	uint8_t  ndcorrect;																	// Признак корректности nd
    double   Fosc;																		// Опорная частота
    uint32_t NDN;																		//
    uint32_t NDNUM;																		//
    uint32_t NDDEN;																		//
    double   Fvco;																		// Частота ГУН
    uint16_t CD;
    double   Fout;
    uint8_t  OUTA_MUX;
    uint8_t  outa_level;
	} LMX2595_HandleTypeDef;
//--------------------------------------------------------------------------------------
typedef union
	{
    struct
		{
        uint8_t regnumber : 7;
        uint8_t shift : 4;
        uint8_t width : 5;
		};
	} paraminregdata_t;
//--------------------------------------------------------------------------------------
typedef struct
	{
    paraminregdata_t data[3];
	} paramdata_t;
//--------------------------------------------------------------------------------------

// BluePill		LMX2595
// +3.3 		CE
// A7 			SDI
// A6			MUXout
// A5			SCK
// C14			SBC
// G			GND
// 5V			+5V
paramdata_t LMX2595_RAMP_EN           = { .data[2].regnumber = 0,   .data[2].shift = 15, .data[2].width = 1,  };
paramdata_t LMX2595_VCO_PHASE_SYNC    = { .data[2].regnumber = 0,   .data[2].shift = 14, .data[2].width = 1,  };
paramdata_t LMX2595_OUT_MUTE          = { .data[2].regnumber = 0,   .data[2].shift = 9,  .data[2].width = 1,  };
paramdata_t LMX2595_FCAL_HPFD_ADJ     = { .data[2].regnumber = 0,   .data[2].shift = 7,  .data[2].width = 2,  };
paramdata_t LMX2595_FCAL_LPFD_ADJ     = { .data[2].regnumber = 0,   .data[2].shift = 5,  .data[2].width = 2,  };
paramdata_t LMX2595_FCAL_EN           = { .data[2].regnumber = 0,   .data[2].shift = 3,  .data[2].width = 1,  };
paramdata_t LMX2595_MUXOUT_LD_SEL     = { .data[2].regnumber = 0,   .data[2].shift = 2,  .data[2].width = 1,  };
paramdata_t LMX2595_RESET             = { .data[2].regnumber = 0,   .data[2].shift = 1,  .data[2].width = 1,  };
paramdata_t LMX2595_POWERDOWN         = { .data[2].regnumber = 0,   .data[2].shift = 0,  .data[2].width = 1,  };
paramdata_t LMX2595_CAL_CLK_DIV       = { .data[2].regnumber = 1,   .data[2].shift = 0,  .data[2].width = 3,  };
paramdata_t LMX2595_OUT_FORCE         = { .data[2].regnumber = 7,   .data[2].shift = 14, .data[2].width = 1,  };
paramdata_t LMX2595_OSC_2X            = { .data[2].regnumber = 9,   .data[2].shift = 12, .data[2].width = 1,  };
paramdata_t LMX2595_MULT              = { .data[2].regnumber = 10,  .data[2].shift = 7,  .data[2].width = 5,  };
paramdata_t LMX2595_PLL_R             = { .data[2].regnumber = 11,  .data[2].shift = 4,  .data[2].width = 8,  };
paramdata_t LMX2595_PLL_R_PRE         = { .data[2].regnumber = 12,  .data[2].shift = 0,  .data[2].width = 12, };
paramdata_t LMX2595_CPG               = { .data[2].regnumber = 14,  .data[2].shift = 4,  .data[2].width = 3,  };// CPG = Charge Pump Current
paramdata_t LMX2595_ACAL_CMP_DELAY    = { .data[2].regnumber = 4,   .data[2].shift = 8,  .data[2].width = 8,  };
paramdata_t LMX2595_VCO_DACISET_FORCE = { .data[2].regnumber = 8,   .data[2].shift = 14, .data[2].width = 1,  };
paramdata_t LMX2595_VCO_CAPCTRL_FORCE = { .data[2].regnumber = 8,   .data[2].shift = 11, .data[2].width = 1,  };
paramdata_t LMX2595_VCO_DACISET       = { .data[2].regnumber = 16,  .data[2].shift = 0,  .data[2].width = 9,  };
paramdata_t LMX2595_VCO_DACISET_STRT  = { .data[2].regnumber = 17,  .data[2].shift = 0,  .data[2].width = 9,  };
paramdata_t LMX2595_VCO_CAPCTRL       = { .data[2].regnumber = 19,  .data[2].shift = 0,  .data[2].width = 8,  };
paramdata_t LMX2595_VCO_SEL           = { .data[2].regnumber = 20,  .data[2].shift = 11, .data[2].width = 3,  };
paramdata_t LMX2595_VCO_SEL_FORCE     = { .data[2].regnumber = 20,  .data[2].shift = 10, .data[2].width = 1,  };
paramdata_t LMX2595_PLL_N			  = { .data[1].regnumber = 34,  .data[1].shift = 0,  .data[1].width = 3,   .data[2].regnumber = 36,  .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_MASH_SEED_EN      = { .data[2].regnumber = 37,  .data[2].shift = 15, .data[2].width = 1,  };
paramdata_t LMX2595_PFD_DLY_SEL 	  = { .data[2].regnumber = 37,  .data[2].shift = 8,  .data[2].width = 6,  };
paramdata_t LMX2595_PLL_DEN 		  = { .data[1].regnumber = 38,  .data[1].shift = 0,  .data[1].width = 16,  .data[2].regnumber = 39,  .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_MASH_SEED         = { .data[1].regnumber = 40,  .data[1].shift = 0,  .data[1].width = 16,  .data[2].regnumber = 41,  .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_PLL_NUM			  = { .data[1].regnumber = 42,  .data[1].shift = 0,  .data[1].width = 16,  .data[2].regnumber = 43,  .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_OUTA_PWR 		  =	{ .data[2].regnumber = 44,  .data[2].shift = 8,  .data[2].width = 6,  };
paramdata_t LMX2595_OUTB_PD 		  = { .data[2].regnumber = 44,  .data[2].shift = 7,  .data[2].width = 1,  };
paramdata_t LMX2595_OUTA_PD 		  = { .data[2].regnumber = 44,  .data[2].shift = 6,  .data[2].width = 1,  };
paramdata_t LMX2595_MASH_RESET_N 	  = { .data[2].regnumber = 44,  .data[2].shift = 5,  .data[2].width = 1,  };
paramdata_t LMX2595_MASH_ORDER 		  = { .data[2].regnumber = 44,  .data[2].shift = 0,  .data[2].width = 3,  };
paramdata_t LMX2595_OUTA_MUX 		  = { .data[2].regnumber = 45,  .data[2].shift = 11, .data[2].width = 2,  };
paramdata_t LMX2595_OUT_ISET          = { .data[2].regnumber = 45,  .data[2].shift = 9,  .data[2].width = 2,  };
paramdata_t LMX2595_OUTB_PWR          = { .data[2].regnumber = 45,  .data[2].shift = 0,  .data[2].width = 6,  };
paramdata_t LMX2595_OUTB_MUX 		  = { .data[2].regnumber = 46,  .data[2].shift = 0,  .data[2].width = 2,  };
paramdata_t LMX2595_INPIN_IGNORE      = { .data[2].regnumber = 58,  .data[2].shift = 15, .data[2].width = 1,  };
paramdata_t LMX2595_INPIN_HYST        = { .data[2].regnumber = 58,  .data[2].shift = 14, .data[2].width = 1,  };
paramdata_t LMX2595_INPIN_LVL         = { .data[2].regnumber = 58,  .data[2].shift = 12, .data[2].width = 2,  };
paramdata_t LMX2595_INPIN_FMT         = { .data[2].regnumber = 58,  .data[2].shift = 9,  .data[2].width = 3,  };
paramdata_t LMX2595_LD_TYPE           = { .data[2].regnumber = 59,  .data[2].shift = 0,  .data[2].width = 1,  };
paramdata_t LMX2595_LD_DLY            = { .data[2].regnumber = 60,  .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_MASH_RST_COUNT    = { .data[1].regnumber = 69,  .data[1].shift = 0,  .data[1].width = 16,  .data[2].regnumber = 70,  .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_SYSREF_DIV_PRE    = { .data[2].regnumber = 71,  .data[2].shift = 5,  .data[2].width = 3,  };
paramdata_t LMX2595_SYSREF_PULSE      = { .data[2].regnumber = 71,  .data[2].shift = 4,  .data[2].width = 1,  };
paramdata_t LMX2595_SYSREF_EN         = { .data[2].regnumber = 71,  .data[2].shift = 3,  .data[2].width = 1,  };
paramdata_t LMX2595_SYSREF_REPEAT     = { .data[2].regnumber = 71,  .data[2].shift = 2,  .data[2].width = 1,  };
paramdata_t LMX2595_SYSREF_DIV        = { .data[2].regnumber = 72,  .data[2].shift = 0,  .data[2].width = 11, };
paramdata_t LMX2595_JESD_DAC1_CTRL    = { .data[2].regnumber = 73,  .data[2].shift = 0,  .data[2].width = 6,  };
paramdata_t LMX2595_JESD_DAC2_CTRL    = { .data[2].regnumber = 73,  .data[2].shift = 6,  .data[2].width = 6,  };
paramdata_t LMX2595_JESD_DAC3_CTRL    = { .data[2].regnumber = 74,  .data[2].shift = 0,  .data[2].width = 6,  };
paramdata_t LMX2595_JESD_DAC4_CTRL    = { .data[2].regnumber = 74,  .data[2].shift = 6,  .data[2].width = 6,  };
paramdata_t LMX2595_SYSREF_PULSE_CNT  = { .data[2].regnumber = 74,  .data[2].shift = 12, .data[2].width = 4,  };
paramdata_t LMX2595_SEG1_EN           = { .data[2].regnumber = 31,  .data[2].shift = 14, .data[2].width = 1,  };
paramdata_t LMX2595_CHDIV 			  = { .data[2].regnumber = 75,  .data[2].shift = 6,  .data[2].width = 5,  };
paramdata_t LMX2595_RAMP_THRESH       = { .data[0].regnumber = 78,  .data[0].shift = 11, .data[0].width = 1, .data[1].regnumber = 79,  .data[1].shift = 0,  .data[1].width = 16, .data[2].regnumber = 80,  .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_QUICK_RECAL_EN    = { .data[2].regnumber = 78,  .data[2].shift = 9,  .data[2].width = 1,  };
paramdata_t LMX2595_VCO_CAPCTRL_STRT  = { .data[2].regnumber = 78,  .data[2].shift = 1,  .data[2].width = 8,  };
paramdata_t LMX2595_RAMP_LIMIT_HIGH   = { .data[0].regnumber = 81,  .data[0].shift = 0,  .data[0].width = 1, .data[1].regnumber = 82,  .data[1].shift = 0,  .data[1].width = 16, .data[2].regnumber = 83,  .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_RAMP_LIMIT_LOW    = { .data[0].regnumber = 84,  .data[0].shift = 0,  .data[0].width = 1, .data[1].regnumber = 85,  .data[1].shift = 0,  .data[1].width = 16, .data[2].regnumber = 86,  .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_RAMP_BURST_EN     = { .data[2].regnumber = 96,  .data[2].shift = 15, .data[2].width = 1,  };
paramdata_t LMX2595_RAMP_BURST_COUNT  = { .data[2].regnumber = 96,  .data[2].shift = 2,  .data[2].width = 13, };
paramdata_t LMX2595_RAMP0_RST         = { .data[2].regnumber = 97,  .data[2].shift = 15, .data[2].width = 1,  };
paramdata_t LMX2595_RAMP_TRIGA        = { .data[2].regnumber = 97,  .data[2].shift = 3,  .data[2].width = 4,  };
paramdata_t LMX2595_RAMP_TRIGB        = { .data[2].regnumber = 97,  .data[2].shift = 7,  .data[2].width = 4,  };
paramdata_t LMX2595_RAMP_BURST_TRIG   = { .data[2].regnumber = 97,  .data[2].shift = 0,  .data[2].width = 2,  };
paramdata_t LMX2595_RAMP0_INC         = { .data[1].regnumber = 98,  .data[1].shift = 2,  .data[1].width = 14, .data[2].regnumber = 99,  .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_RAMP0_DLY         = { .data[2].regnumber = 98,  .data[2].shift = 0,  .data[2].width = 1,  };
paramdata_t LMX2595_RAMP0_LEN         = { .data[2].regnumber = 100, .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_RAMP1_DLY         = { .data[2].regnumber = 101, .data[2].shift = 6,  .data[2].width = 1,  };
paramdata_t LMX2595_RAMP1_RST         = { .data[2].regnumber = 101, .data[2].shift = 5,  .data[2].width = 1,  };
paramdata_t LMX2595_RAMP0_NEXT        = { .data[2].regnumber = 101, .data[2].shift = 4,  .data[2].width = 1,  };
paramdata_t LMX2595_RAMP0_NEXT_TRIG   = { .data[2].regnumber = 101, .data[2].shift = 0,  .data[2].width = 2,  };
paramdata_t LMX2595_RAMP1_INC         = { .data[1].regnumber = 102, .data[1].shift = 0,  .data[1].width = 14, .data[2].regnumber = 103, .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_RAMP1_LEN         = { .data[2].regnumber = 104, .data[2].shift = 0,  .data[2].width = 16, };
paramdata_t LMX2595_RAMP_DLY_CNT      = { .data[2].regnumber = 105, .data[2].shift = 6,  .data[2].width = 10, };
paramdata_t LMX2595_RAMP_MANUAL       = { .data[2].regnumber = 105, .data[2].shift = 5,  .data[2].width = 1,  };
paramdata_t LMX2595_RAMP1_NEXT        = { .data[2].regnumber = 105, .data[2].shift = 4,  .data[2].width = 1,  };
paramdata_t LMX2595_RAMP1_NEXT_TRIG   = { .data[2].regnumber = 105, .data[2].shift = 0,  .data[2].width = 2,  };
paramdata_t LMX2595_RAMP_TRIG_CAL     = { .data[2].regnumber = 106, .data[2].shift = 4,  .data[2].width = 1,  };
paramdata_t LMX2595_RAMP_SCALE_COUNT  = { .data[2].regnumber = 106, .data[2].shift = 0,  .data[2].width = 3,  };
paramdata_t LMX2595_rb_LD_VTUNE       = { .data[2].regnumber = 110, .data[2].shift = 9,  .data[2].width = 2,  };
paramdata_t LMX2595_rb_VCO_SEL        = { .data[2].regnumber = 110, .data[2].shift = 5,  .data[2].width = 3,  };
paramdata_t LMX2595_rb_VCO_CAPCTRL    = { .data[2].regnumber = 111, .data[2].shift = 0,  .data[2].width = 8,  };
paramdata_t LMX2595_rb_VCO_DACISET    = { .data[2].regnumber = 112, .data[2].shift = 0,  .data[2].width = 9,  };

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN PV */
LMX2595_HandleTypeDef LMX2595_Handle;
LMX2595_SPI_HandleTypeDef LMX2595_SPI_Handle;
uint32_t i, j;
uint16_t foo16;
double F;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
//--------------------------------------------------------------------------------------
void LMX2595_CSB_low(void)
	{
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14, RESET);
	__NOP(); __NOP(); __NOP();
	}																					// PC14 = 0; Chip Enable.
void LMX2595_CSB_high(void)
	{
	__NOP(); __NOP(); __NOP();
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14, SET);
	}																					// PC14 = 1; Chip Disable.
//--------------------------------------------------------------------------------------
void LMX2595_WriteRegister(uint8_t registeraddress, uint16_t data)
	{
    uint8_t pTxData[3] = {registeraddress & 0x7F, data>>8, data};
    LMX2595_CSB_low();																	// CSB = 0
    HAL_SPI_Transmit(&hspi1, pTxData, 3, 2);											// 3 bytes
    LMX2595_CSB_high();																	// CSB = 1
	}

uint16_t LMX2595_ReadRegister(uint8_t registeraddress)
	{
    uint8_t pTxData[3] = {0x80 | (registeraddress & 0x7F), 0, 0};
    uint8_t pRxData[3];
    LMX2595_CSB_low();																	//
    HAL_SPI_TransmitReceive(&hspi1, pTxData, pRxData, 3, 2);							//
    LMX2595_CSB_high();																	//
    return ((uint16_t)pRxData[1] << 8) | pRxData[2];									//
	}
//--------------------------------------------------------------------------------------
void LMX2595_WriteParameter(paramdata_t* parameter, uint64_t value)
	{
    for(uint8_t i=0; i<=2; i++)
    	{
        if(parameter->data[i].width)
        	{
            uint16_t mask = 0;
            uint8_t valueshift = 0;
            for(uint8_t j=1; j<=parameter->data[i].width; j++) { mask = (mask << 1) | 1; }
            for(uint8_t j=i+1; j<=2; j++) { valueshift = valueshift + parameter->data[j].width; }
            LMX2595_WriteRegister(parameter->data[i].regnumber, (LMX2595_ReadRegister(parameter->data[i].regnumber) & ~(mask << parameter->data[i].shift)) | (((value >> valueshift) & mask) << parameter->data[i].shift));
            //LMX2595_WriteRegister(parameter->data[i].regnumber, (((value >> valueshift) & mask) << parameter->data[i].shift));
        	}
    	}
	}

uint64_t LMX2595_ReadParameter(paramdata_t* parameter)
	{
    uint16_t valuearray[3] = { 0, 0, 0 };
    for(uint8_t i = 0; i <= 2; i++)
    	{
        if(parameter->data[i].width)
        	{
            uint16_t mask = 0;
            for(uint8_t j = 1; j <= parameter->data[i].width; j++) { mask = (mask << 1) | 1; }
            valuearray[i] = (LMX2595_ReadRegister(parameter->data[i].regnumber) >> parameter->data[i].shift) & mask;
        	}
    	}
    return ((uint64_t)valuearray[0] << 32) | (valuearray[1] << 16) | valuearray[2];
	}
//--------------------------------------------------------------------------------------
void LMX2595_CONTROL_CHIP_RESET(LMX2595_HandleTypeDef* synthesizer)
	{
	LMX2595_WriteRegister(0, 0x2412);
	LMX2595_WriteRegister(0, 0x2410);
	synthesizer->ndmode    = 0;
	synthesizer->ndcorrect = 0;
	synthesizer->Fosc      = -1;
	synthesizer->NDN       = -1;
	synthesizer->NDNUM     = -1;
	synthesizer->NDDEN     = -1;
	synthesizer->Fvco      = -1;
	synthesizer->CD        = -1;
	synthesizer->Fout      = -1;
	}
void LMX2595_CONTROL_CHIP_POWER(LMX2595_HandleTypeDef* synthesizer, uint8_t power)
	{
    LMX2595_WriteParameter(&LMX2595_POWERDOWN, power);
    synthesizer->power = power;
    if(power == 0) LMX2595_CONTROL_DIVIDERS_AND_CALIBRATION(synthesizer, synthesizer->NDN, synthesizer->NDNUM, synthesizer->NDDEN, synthesizer->CD);
	}
void LMX2595_CONTROL_OUTA_POWER(LMX2595_HandleTypeDef* synthesizer, uint8_t power)		// Power ON by power = 0
	{																					//
    LMX2595_WriteParameter(&LMX2595_OUTA_PD, power);									//
	}																					//
void LMX2595_CONTROL_OUTB_POWER(LMX2595_HandleTypeDef* synthesizer, uint8_t power)
	{
	LMX2595_WriteParameter(&LMX2595_OUTB_PD, power);
	}
void LMX2595_CONTROL_OUTA_LEVEL(LMX2595_HandleTypeDef* synthesizer, uint8_t outa_level)
	{
    LMX2595_WriteParameter(&LMX2595_OUTA_PWR, outa_level);
    synthesizer->outa_level = outa_level;
	}
void LMX2595_CONTROL_OUTB_LEVEL(LMX2595_HandleTypeDef* synthesizer, uint8_t level)
	{
	LMX2595_WriteParameter(&LMX2595_OUTB_PWR, level);
	}
void LMX2595_CONTROL_OUTA_MUX(LMX2595_HandleTypeDef* synthesizer, uint8_t mux)
	{
	LMX2595_WriteParameter(&LMX2595_OUTA_MUX, mux);
	}
void LMX2595_CONTROL_OUTB_MUX(LMX2595_HandleTypeDef* synthesizer, uint8_t mux)
	{
	LMX2595_WriteParameter(&LMX2595_OUTB_MUX, mux);
	}
void LMX2595_CONTROL_ND_MODE(LMX2595_HandleTypeDef* synthesizer, uint8_t ndmode)
	{
	LMX2595_WriteParameter(&LMX2595_MASH_ORDER, ndmode);
	synthesizer->ndmode = ndmode;
	}
void LMX2595_CONTROL_CPG_VALUE(LMX2595_HandleTypeDef* synthesizer, uint8_t cpgvalue)
	{
	int8_t cpgvalues[8] = { 0, 6, -1, 12, 3, 9, -1, 15 };
	int8_t cpgnumber = -1;
	for(uint8_t i=0; i<8; i++) if(cpgvalue == cpgvalues[i]) cpgnumber = i;
	if(cpgnumber != -1) LMX2595_WriteParameter(&LMX2595_CPG, cpgnumber);// CPG = Charge Pump Current
	}
void LMX2595_CONTROL_ND_VALUE(LMX2595_HandleTypeDef* synthesizer, uint32_t ndnvalue, uint32_t ndnumvalue, uint32_t nddenvalue)
	{
	if((ndnumvalue < nddenvalue) & (ndnvalue + ndnumvalue * 1.0 / nddenvalue <= 524287))
		{
		double Fvco = synthesizer->Fosc * (ndnvalue + ndnumvalue * 1.0 / nddenvalue);
		uint8_t minndvalue;
		uint8_t pfddlysel;
		switch(synthesizer->ndmode)
			{
			case 0: if(Fvco <= 12500000000) { minndvalue = 28; pfddlysel = 1; }
				                       else { minndvalue = 32; pfddlysel = 2; } break;
			case 1: if(Fvco <= 10000000000) { minndvalue = 28; pfddlysel = 1; }
			   else if(Fvco  > 12500000000) { minndvalue = 36; pfddlysel = 3; }
				                       else { minndvalue = 32; pfddlysel = 2; } break;
			case 2: if(Fvco <= 10000000000) { minndvalue = 32; pfddlysel = 2; }
				                       else { minndvalue = 36; pfddlysel = 3; } break;
			case 3: if(Fvco <= 10000000000) { minndvalue = 36; pfddlysel = 3; }
				                       else { minndvalue = 40; pfddlysel = 4; } break;
			case 4: if(Fvco <= 10000000000) { minndvalue = 44; pfddlysel = 5; }
				                       else { minndvalue = 48; pfddlysel = 6; } break;
			}
		if(ndnvalue + ndnumvalue * 1.0 / nddenvalue >= minndvalue)
			{
			LMX2595_WriteParameter(&LMX2595_PFD_DLY_SEL, pfddlysel);
			LMX2595_WriteParameter(&LMX2595_PLL_N, ndnvalue);
			LMX2595_WriteParameter(&LMX2595_PLL_DEN, nddenvalue);
			LMX2595_WriteParameter(&LMX2595_PLL_NUM, ndnumvalue);
			synthesizer->NDN = ndnvalue;
			synthesizer->NDDEN = nddenvalue;
			synthesizer->NDNUM = ndnumvalue;
			synthesizer->Fvco = Fvco;
			synthesizer->ndcorrect = 1;
			}
		else
			{
			synthesizer->ndcorrect = 0;
			}
		}
	}
void LMX2595_CONTROL_VCO_RECAL(LMX2595_HandleTypeDef* synthesizer)
	{
	if((synthesizer->power == 0) & (synthesizer->ndcorrect))
		{
		uint16_t VCO_CORE;
		uint64_t fCoreMin;
		uint64_t fCoreMax;
		uint16_t CCoreMin;
		uint16_t CCoreMax;
		uint16_t ACoreMin;
		uint16_t ACoreMax;
		uint16_t VCO_CAPCTRL_STRT;
		uint16_t VCO_DACISET_STRT;
		if ((synthesizer->Fvco >= 11900000000) & (synthesizer->Fvco <= 12100000000))
			{
			VCO_CORE = 4;
			VCO_CAPCTRL_STRT = 1;
			VCO_DACISET_STRT = 300;
			}
		else
			{
			if (synthesizer->Fvco <= 8600000000) { VCO_CORE = 1; fCoreMin = 7500000000 ; fCoreMax = 8600000000 ; CCoreMin = 164; CCoreMax = 12; ACoreMin = 299; ACoreMax = 240; }
			else if(synthesizer->Fvco <= 9800000000) { VCO_CORE = 2; fCoreMin = 8600000000 ; fCoreMax = 9800000000 ; CCoreMin = 165; CCoreMax = 16; ACoreMin = 356; ACoreMax = 247;	 }
			else if(synthesizer->Fvco <= 10800000000) {	VCO_CORE = 3; fCoreMin = 9800000000 ; fCoreMax = 10800000000; CCoreMin = 158; CCoreMax = 19; ACoreMin = 324; ACoreMax = 224; }
			else if(synthesizer->Fvco <= 12000000000) {	VCO_CORE = 4; fCoreMin = 10800000000; fCoreMax = 12000000000; CCoreMin = 140; CCoreMax = 0 ; ACoreMin = 383; ACoreMax = 244; }
			else if(synthesizer->Fvco <= 12900000000) {	VCO_CORE = 5; fCoreMin = 12000000000; fCoreMax = 12900000000; CCoreMin = 183; CCoreMax = 36; ACoreMin = 205; ACoreMax = 146; }
			else if(synthesizer->Fvco <= 13900000000) {	VCO_CORE = 6; fCoreMin = 12900000000; fCoreMax = 13900000000; CCoreMin = 155; CCoreMax = 6 ; ACoreMin = 242; ACoreMax = 163; }
			else if (synthesizer->Fvco <= 15000000000){	VCO_CORE = 7; fCoreMin = 13900000000; fCoreMax = 15000000000; CCoreMin = 175; CCoreMax = 19; ACoreMin = 323; ACoreMax = 244; }
			VCO_CAPCTRL_STRT = round(CCoreMin - (CCoreMin - CCoreMax) * (synthesizer->Fvco - fCoreMin) / (fCoreMax - fCoreMin));
			VCO_DACISET_STRT = round(ACoreMin + (ACoreMax - ACoreMin) * (synthesizer->Fvco - fCoreMin) / (fCoreMax - fCoreMin));
			}
		LMX2595_WriteParameter(&LMX2595_VCO_SEL         , VCO_CORE        );
		LMX2595_WriteParameter(&LMX2595_VCO_CAPCTRL_STRT, VCO_CAPCTRL_STRT);
		LMX2595_WriteParameter(&LMX2595_VCO_DACISET_STRT, VCO_DACISET_STRT);
		LMX2595_WriteParameter(&LMX2595_FCAL_EN, 1);
//		while(LMX2595_ReadParameter(&LMX2595_rb_LD_VTUNE) != 2);
		}
	}
void LMX2595_CONTROL_CD_VALUE(LMX2595_HandleTypeDef* synthesizer, uint16_t cdvalue)
	{
	if(cdvalue == 1)
		{
		LMX2595_CONTROL_OUTA_MUX(synthesizer, LMX2595_OUT_MUX_VCO);
		LMX2595_CONTROL_OUTB_MUX(synthesizer, LMX2595_OUT_MUX_VCO);
		LMX2595_WriteParameter(&LMX2595_SEG1_EN, 0);
		synthesizer->CD = cdvalue;
		synthesizer->Fout = synthesizer->Fvco / synthesizer->CD;
		}
	else
		{
		uint16_t cdvalues[18] = { 2, 4, 6, 8, 12, 16, 24, 32, 48, 64, 72, 96, 128, 192, 256, 384, 512, 768 };
		int8_t cdnumber = -1;
		for(uint8_t i = 0; i < 18; i++) if (cdvalue == cdvalues[i]) cdnumber = i;
		if(cdnumber == 0)
			{
			LMX2595_CONTROL_OUTA_MUX(synthesizer, LMX2595_OUT_MUX_ChannelDivider);
			LMX2595_CONTROL_OUTB_MUX(synthesizer, LMX2595_OUT_MUX_ChannelDivider);
			LMX2595_WriteParameter(&LMX2595_SEG1_EN, 0);
			LMX2595_WriteParameter(&LMX2595_CHDIV, cdnumber);
			synthesizer->CD = cdvalue;
			synthesizer->Fout = synthesizer->Fvco / synthesizer->CD;
			}
		else if(cdnumber == 1 || cdnumber == 2 || (cdnumber >= 3) & (synthesizer->Fvco <= 11500000000))
			{
			LMX2595_CONTROL_OUTA_MUX(synthesizer, LMX2595_OUT_MUX_ChannelDivider);
			LMX2595_CONTROL_OUTB_MUX(synthesizer, LMX2595_OUT_MUX_ChannelDivider);
			LMX2595_WriteParameter(&LMX2595_SEG1_EN, 1);
			LMX2595_WriteParameter(&LMX2595_CHDIV, cdnumber);
			synthesizer->CD = cdvalue;
			synthesizer->Fout = synthesizer->Fvco / synthesizer->CD;
			}
		}
	}
//--------------------------------------------------------------------------------------
void LMX2595_CONTROL_DIVIDERS_AND_CALIBRATION(LMX2595_HandleTypeDef* synthesizer, uint32_t ndn, uint32_t ndnum, uint32_t ndden, uint16_t cd)
	{
//    uint32_t start = 0;
//    uint32_t end = 0;
//    uint32_t summary = 0;
//    CoreDebug->DEMCR &= ~CoreDebug_DEMCR_TRCENA_Msk;
//    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
//    DWT->CTRL &= ~DWT_CTRL_CYCCNTENA_Msk;
//    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
//    __ASM volatile ("NOP");
//    __ASM volatile ("NOP");
//    __ASM volatile ("NOP");
//    DWT->CYCCNT = 0;
    if((ndnum < ndden) && ((ndn + ndnum * 1.0 / ndden) <= 524287))
    	{
        double fvco = synthesizer->Fosc * (ndn + ndnum * 1.0 / ndden);
        uint8_t nd_min;
        uint8_t pfd_dly_sel;
        switch (synthesizer->ndmode)
        	{
        	case 0:
        		if(fvco <= 12500000000) { nd_min = 28; pfd_dly_sel = 1; }
        		else{ nd_min = 32; pfd_dly_sel = 2; } break;
        	case 1:
        		if(fvco <= 10000000000) { nd_min = 28; pfd_dly_sel = 1; }
        		else if (fvco > 12500000000) { nd_min = 36; pfd_dly_sel = 3; }
        		else { nd_min = 32; pfd_dly_sel = 2; } break;
        	case 2:
        		if(fvco <= 10000000000) { nd_min = 32; pfd_dly_sel = 2; }
        		else { nd_min = 36; pfd_dly_sel = 3; } break;
        	case 3:
        		if(fvco <= 10000000000) { nd_min = 36; pfd_dly_sel = 3; }
        		else{ nd_min = 40; pfd_dly_sel = 4; } break;
        	case 4:
        		if(fvco <= 10000000000) { nd_min = 44; pfd_dly_sel = 5; }
        		else{ nd_min = 48; pfd_dly_sel = 6; } break;
        	}
        if((ndn + ndnum * 1.0 / ndden) >= nd_min)
        	{
            uint16_t cds[19] = { 1, 2, 4, 6, 8, 12, 16, 24, 32, 48, 64, 72, 96, 128, 192, 256, 384, 512, 768 };
            int8_t cd_n = -2;
            for(uint8_t i = 0; i < 19; i++) if (cd == cds[i]) cd_n = i - 1;
            if((cd_n != -2) & ((cd_n < 3) | (fvco <= 11500000000))) {
//              start = DWT->CYCCNT;
              LMX2595_WriteParameter(&LMX2595_PFD_DLY_SEL, pfd_dly_sel);
              LMX2595_WriteParameter(&LMX2595_PLL_N, ndn);
              LMX2595_WriteParameter(&LMX2595_PLL_NUM, ndnum);
              LMX2595_WriteParameter(&LMX2595_PLL_DEN, ndden);
              LMX2595_WriteParameter(&LMX2595_SEG1_EN, cd > 2);
              LMX2595_WriteParameter(&LMX2595_CHDIV, cd_n);
              LMX2595_CONTROL_OUTA_MUX(synthesizer, cd == 1 ? LMX2595_OUT_MUX_VCO : LMX2595_OUT_MUX_ChannelDivider);
              LMX2595_CONTROL_OUTB_MUX(synthesizer, cd == 1 ? LMX2595_OUT_MUX_VCO : LMX2595_OUT_MUX_ChannelDivider);
//              end = DWT->CYCCNT;
//              summary = summary + end - start;
              synthesizer->NDN = ndn;
              synthesizer->NDNUM = ndnum;
              synthesizer->NDDEN = ndden;
              synthesizer->Fvco = fvco;
              synthesizer->CD = cd;
              synthesizer->Fout = fvco / cd;
              if(synthesizer->power == 0)
              	  {
//                  start = DWT->CYCCNT;
                  LMX2595_WriteParameter(&LMX2595_FCAL_EN, 0);
                  uint16_t VCO_CORE;
                  uint64_t fCoreMin;
                  uint64_t fCoreMax;
                  uint16_t CCoreMin;
                  uint16_t CCoreMax;
                  uint16_t ACoreMin;
                  uint16_t ACoreMax;
                  uint16_t VCO_CAPCTRL_STRT;
                  uint16_t VCO_DACISET_STRT;
                  if((fvco >= 11900000000) & (fvco <= 12100000000))
                  	  {
                      VCO_CORE = 4;
                      VCO_CAPCTRL_STRT = 1;
                      VCO_DACISET_STRT = 300;
                  	  }
                  else
                  	  {
                      if(fvco <= 8600000000)
                      	  {
                          VCO_CORE = 1; fCoreMin = 7500000000; fCoreMax = 8600000000; CCoreMin = 164; CCoreMax = 12; ACoreMin = 299; ACoreMax = 240;
                      	  }
                      else if(fvco <= 9800000000)
                      	  {
                          VCO_CORE = 2; fCoreMin = 8600000000; fCoreMax = 9800000000; CCoreMin = 165; CCoreMax = 16; ACoreMin = 356; ACoreMax = 247;
                      	  }
                      else if(fvco <= 10800000000)
                      	  {
                          VCO_CORE = 3; fCoreMin = 9800000000; fCoreMax = 10800000000; CCoreMin = 158; CCoreMax = 19; ACoreMin = 324; ACoreMax = 224;
                      	  }
                        else if (fvco <= 12000000000)
                        	{
                            VCO_CORE = 4; fCoreMin = 10800000000; fCoreMax = 12000000000; CCoreMin = 140; CCoreMax = 0; ACoreMin = 383; ACoreMax = 244;
                        	}
                        else if (fvco <= 12900000000) {
                            VCO_CORE = 5; fCoreMin = 12000000000; fCoreMax = 12900000000; CCoreMin = 183; CCoreMax = 36; ACoreMin = 205; ACoreMax = 146;
                        }
                        else if (fvco <= 13900000000) {
                            VCO_CORE = 6; fCoreMin = 12900000000; fCoreMax = 13900000000; CCoreMin = 155; CCoreMax = 6; ACoreMin = 242; ACoreMax = 163;
                        }
                        else if (fvco <= 15000000000) {
                            VCO_CORE = 7; fCoreMin = 13900000000; fCoreMax = 15000000000; CCoreMin = 175; CCoreMax = 19; ACoreMin = 323; ACoreMax = 244;
                        }
                        VCO_CAPCTRL_STRT = round(CCoreMin - (CCoreMin - CCoreMax) * (fvco - fCoreMin) / (fCoreMax - fCoreMin));
                        VCO_DACISET_STRT = round(ACoreMin + (ACoreMax - ACoreMin) * (fvco - fCoreMin) / (fCoreMax - fCoreMin));
                    }
                    LMX2595_WriteParameter(&LMX2595_VCO_SEL, VCO_CORE);
                    LMX2595_WriteParameter(&LMX2595_VCO_CAPCTRL_STRT, VCO_CAPCTRL_STRT);
                    LMX2595_WriteParameter(&LMX2595_VCO_DACISET_STRT, VCO_DACISET_STRT);
                    LMX2595_WriteParameter(&LMX2595_FCAL_EN, 1);
//                    while(LMX2595_ReadParameter(&LMX2595_rb_LD_VTUNE) != 2);
//                  end = DWT->CYCCNT;
//                  summary = summary + end - start;
                }
            }
        }
    }
//    synthesizer->time = summary * 1.0 / HAL_RCC_GetHCLKFreq();
}
//--------------------------------------------------------------------------------------
void LMX2595_Set_Freq(LMX2595_HandleTypeDef* synthesizer, double fout)
	{
    double fosc = 10000000;
    uint32_t ndnum = 0;
    uint32_t ndden = 1;
    uint16_t cd = 96;

    if (fout >= 7500000000) cd = 1;
    else if (fout >= 3750000000) cd = 2;
    else if (fout >= 1875000000) cd = 4;
    else if (fout >= 1250000000) cd = 6;
    else if (fout >= 937500000)  cd = 8;
    else if (fout >= 625000000)  cd = 12;
    else if (fout >= 468750000)  cd = 16;
    else if (fout >= 312500000)  cd = 24;
    else if (fout >= 234375000)  cd = 32;
    else if (fout >= 156250000)  cd = 48;
    else if (fout >= 117187500)  cd = 64;
    else if (fout >= 78125000)   cd = 96;
    else if (fout >= 58593750)   cd = 128;
    else if (fout >= 39062500)   cd = 192;
    else if (fout >= 29296875)   cd = 256;
    else if (fout >= 19531250)   cd = 384;
    else if (fout >= 9765625)    cd = 768;
    else                         cd = 0;

    double fvco = fout * cd;
    double nd = fvco / fosc;
    uint32_t ndn = floor(nd);
    ndnum = round((nd - ndn) * ndden);

    LMX2595_CONTROL_DIVIDERS_AND_CALIBRATION(synthesizer, ndn, ndnum, ndden, cd);
	LMX2595_CONTROL_OUTA_POWER(synthesizer, 0);
	}
//--------------------------------------------------------------------------------------
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */

  LMX2595_SPI_Handle.cs_port = GPIOC;													// Порт чип селекта
  LMX2595_SPI_Handle.cs_n = GPIO_PIN_14;												// Пин чип-селекта
  LMX2595_Handle.Fosc = 10000000;														// Генератор опоры
  LMX2595_Handle.power = 0;
  F = 0;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while(1)
  	  {
	  LMX2595_CONTROL_CHIP_RESET(&LMX2595_Handle);
	  LMX2595_CONTROL_ND_MODE(&LMX2595_Handle, LMX2595_ND_MODE_Integer); // ?
	  LMX2595_Set_Freq(&LMX2595_Handle, F);
	  F += 50000000;
	  if(F > 1100000000){F = 100000000;}
	  LMX2595_CONTROL_OUTA_MUX(&LMX2595_Handle, LMX2595_OUT_MUX_ChannelDivider);
	  LMX2595_CONTROL_OUTA_LEVEL(&LMX2595_Handle, 31); // максимальный уровень на выходе
	  LMX2595_CONTROL_OUTA_POWER(&LMX2595_Handle, 0);  // enable
	  LMX2595_CONTROL_VCO_RECAL(&LMX2595_Handle);
	  HAL_Delay(250);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_HIGH;
  hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pins : PC13 PC14 PC15 */
  GPIO_InitStruct.Pin = GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
