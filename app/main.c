/* USER CODE BEGIN Header */
/* you can remove the copyright */
/*
 *  Copyright 2020-2024 Yuntu Microelectronics co.,ltd
 *  All rights reserved.
 * 
 *  YUNTU Confidential. This software is owned or controlled by YUNTU and may only be
 *  used strictly in accordance with the applicable license terms. By expressly
 *  accepting such terms or by downloading, installing, activating and/or otherwise
 *  using the software, you are agreeing that you have read, and that you agree to
 *  comply with and are bound by, such license terms. If you do not agree to be
 *  bound by the applicable license terms, then you may not retain, install,
 *  activate or otherwise use the software. The production use license in
 *  Section 2.3 is expressly granted for this software.
 * 
 * @file main.c
 * @brief 
 * 
 */

/* USER CODE END Header */
#include "sdk_project_config.h"
/* Includes ------------------------------------------------------------------*/

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "uds.h"
#include "lin_core.h"
#include "lin_tp.h"
#include "Uds_Service.h"
#include "boot_jump.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define INST_LIN   0
#define INST_LPTMR 0

#define TIMER_COMPARE_VAL         (uint16_t)(20000U)
#define TIMER_TICKS_1US (uint16_t)(40U)

#define TIMEOUT                   500
#define FRAME_SLAVE_RECEIVE_DATA  (0x3CU)
#define FRAME_MASTER_RECEIVE_DATA (2U)
#define FRAME_GO_TO_SLEEP         (3U)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
uint16_t timerOverflowInterruptCount = 0U;

volatile bool txCompFlag = false;
volatile bool rxCompFlag = false;
volatile bool wakeupSignalFlag = false;
volatile bool sleepSignalFlag = false;

/* Define for DATA buffer transmit */
uint8_t txBuff[8] = { 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18 };
/* Define for DATA buffer receiver */
uint8_t rxBuff[8] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
/* USER CODE END PV */

/* Private function declare --------------------------------------------------*/
/* USER CODE BEGIN PFDC */
/* USER CODE END PFDC */
static void Board_Init(void);

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// void lpTMR0_IRQHandler(void)
// {
//     /* Timer Interrupt Handler */
//     /* Provide timeout service for LIN,because LIN has frame header and response timeout mechanism */
//     LIN_DRV_TimeoutService(INST_LIN);
//     /* Increment overflow count */
//     timerOverflowInterruptCount++;
//     /* Clear compare flag */
//     lpTMR_DRV_ClearCompareFlag(INST_LPTMR);
// }

/*!
 * @brief Callback function to get time interval in nano seconds
 *
 *  counterValue : New counter value of lptmr
 *  timerOverflowInterruptCount : The number of times lptmr overflowed
 *  TIMER_COMPARE_VAL : The compare value of lptmr
 *  previousCountValue : The previous counter value of lptmr
 *  TIMER_TICKS_1US : The tick value of LPTMR counting 1 microsecond     
 *
 *  Time calculation formula : 
 *
 *      Time(ns) = (timerOverflowInterruptCount * TIMER_COMPARE_VAL + counterValue - previousCountValue) * 1000U / TIMER_TICKS_1US
 *      
 * @param[out] ns - number of nanoseconds passed since the last call of the function
 * @return dummy value
 */
uint32_t linTimerGetTimeIntervalCallback(uint32_t *ns)                         
{
    static uint32_t previousCountValue = 0UL;
    uint32_t counterValue;

    counterValue = lpTMR_DRV_GetCounterValueByCount(INST_LPTMR);
    *ns = ((uint32_t)(counterValue + timerOverflowInterruptCount * TIMER_COMPARE_VAL - previousCountValue)) * 1000U /
          TIMER_TICKS_1US;
    timerOverflowInterruptCount = 0UL;
    previousCountValue = counterValue;

    return 0UL;
}

static void CallbackHandler(uint32_t instance, lin_state_t *lin_State)
{
    (void)instance;

    switch (lin_State->currentEventId)
    {
        case LIN_PID_OK:
            /* Set frame header timeout */
            LIN_DRV_SetTimeoutCounter(INST_LIN, TIMEOUT);
            /* If PID is FRAME_MASTER_RECEIVE_DATA, master node will receive data */
            if (FRAME_MASTER_RECEIVE_DATA == lin_State->currentId)
            {
                LIN_DRV_SendFrameData(INST_LIN, txBuff, sizeof(txBuff));
                /* Call to Send Frame DATA Function */
            }
            /* If PID is FRAME_SLAVE_RECEIVE_DATA, salve node will receive data from master node */
            else if (FRAME_SLAVE_RECEIVE_DATA == lin_State->currentId)
            {
                LIN_DRV_ReceiveFrameData(INST_LIN, rxBuff, sizeof(rxBuff));
            }
            /* If PID is FRAME_GO_TO_SLEEP, salve node will go to sleep mode */
            else if (FRAME_GO_TO_SLEEP == lin_State->currentId)
            {
                sleepSignalFlag = true;
                LIN_DRV_ReceiveFrameData(INST_LIN, rxBuff, sizeof(rxBuff));
            }
            else
            {
                /* Go to idle mode */
                LIN_DRV_GotoIdleState(INST_LIN);
            }
            break;
        case LIN_PID_ERROR:
            /* Go to idle mode */
            LIN_DRV_GotoIdleState(INST_LIN);
            break;
        case LIN_TX_COMPLETED:
            txCompFlag = true;
            /* Go to idle mode */
            LIN_DRV_GotoIdleState(INST_LIN);
            break;
        case LIN_RX_COMPLETED:
            rxCompFlag = true;
            /* Go to idle mode */
            LIN_DRV_GotoIdleState(INST_LIN);
            break;
        case LIN_CHECKSUM_ERROR:
        case LIN_READBACK_ERROR:
        case LIN_FRAME_ERROR:
        case LIN_RECV_BREAK_FIELD_OK:
            /* Set response timeout */
            LIN_DRV_SetTimeoutCounter(INST_LIN, TIMEOUT);
            break;
        case LIN_WAKEUP_SIGNAL:
            /* Set wakeup signal flag */
            wakeupSignalFlag = true;
            break;
        case LIN_SYNC_ERROR:
        case LIN_BAUDRATE_ADJUSTED:
        case LIN_NO_EVENT:
        case LIN_SYNC_OK:
        default:
            /* do nothing */
            break;
    }
}

l_u8 ld_read_by_id_callout (l_ifc_handle inst,l_u8 id,l_u8* data){
    return LD_NEGATIVE_RESPONSE;
}
/* USER CODE END 0 */


/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{
    /* USER CODE BEGIN 1 */
    RCU->RSSR = 0x1;
    /* USER CODE END 1 */ 
    Board_Init();
    /* USER CODE BEGIN 2 */
    l_sys_init();
    l_ifc_init(0);
    ld_init(0);
    Uds_Init();
    StayInBoot_Init();

    INT_SYS_EnableIRQ(lpTMR0_IRQn);
    lpTMR_DRV_StartCounter(INST_LPTMR);
    pTMR_DRV_InitChannel(0, 0, &ptmr_channel_0);
    pTMR_DRV_StartTimerChannels(0, 0);
    /* Install callback function */
    // LIN_DRV_InstallCallback(INST_LIN, (lin_callback_t)CallbackHandler);
    /* USER CODE END 2 */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1)
    {
        /* USER CODE END WHILE */
        /* USER CODE BEGIN 3 */
        Uds_MainFunction();
        StayInBoot_Task();
    }
    /* USER CODE END 3 */
}

static void Board_Init(void)
{
    CLOCK_SYS_Init(g_clockManConfigsArr,CLOCK_MANAGER_CONFIG_CNT,g_clockManCallbacksArr,CLOCK_MANAGER_CALLBACK_CNT);
    CLOCK_SYS_UpdateConfiguration(CLOCK_MANAGER_ACTIVE_INDEX,CLOCK_MANAGER_POLICY_AGREEMENT);
    PINS_DRV_Init(NUM_OF_CONFIGURED_PINS0,g_pin_mux_InitConfigArr0);
    lpTMR_DRV_Init(0,&LPTMR_Config,false);
    pTMR_DRV_Init(0,&PTMR_Config);
    LIN_DRV_Init(0,&lin_config0,&lin_config0_State);
    INT_SYS_ConfigInit();
}

/* USER CODE BEGIN 4 */
volatile uint32_t ECU_m_num_SysTick = 0;
volatile uint32_t DCM_m_t_PollingTimer = 0;
volatile uint32_t DCM_m_t_StayInTimer = 0;
void lpTMR0_IRQHandler(void)
{
    Uds_TimeService(1);
    lpTMR_DRV_ClearCompareFlag(0);
    // Boot_TimeService();
    ECU_m_num_SysTick++;
    if (ECU_m_num_SysTick % 1000 ==0)
    {
        PINS_DRV_TogglePins(GPIOD, 1 << 7);
    }
}

void pTMR0_Ch0_IRQHandler(void)
{
    pTMR_DRV_ClearInterruptFlagTimerChannels(0,0);
    lin_timeout_handle(0);
}
/* USER CODE END 4 */
