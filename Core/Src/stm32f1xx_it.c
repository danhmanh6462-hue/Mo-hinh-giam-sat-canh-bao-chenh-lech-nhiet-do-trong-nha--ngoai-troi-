#include "main.h"
#include "stm32f1xx_it.h"
#include "string.h"

extern DMA_HandleTypeDef hdma_usart1_rx;
extern UART_HandleTypeDef huart1;

void NMI_Handler(void)
{
   while (1)
  {
  }
}
void HardFault_Handler(void)
{
  while (1)
  {
  }
}
void MemManage_Handler(void)
{
  while (1)
  {
  }
}
void BusFault_Handler(void)
{
  while (1)
  {
  }
}
void UsageFault_Handler(void)
{
  while (1)
  {
  }
}
void SVC_Handler(void)
{
}
void DebugMon_Handler(void)
{
}
void PendSV_Handler(void)
{
}
void SysTick_Handler(void)
{
  HAL_IncTick();
}
void DMA1_Channel5_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_usart1_rx);
}
extern char RX[100];
extern uint8_t RX_len;
extern void ProcessSMS();
void USART1_IRQHandler(void)
{
	  HAL_UART_IRQHandler(&huart1);
	  if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_IDLE))
    {
        __HAL_UART_CLEAR_IDLEFLAG(&huart1);
        HAL_UART_DMAStop(&huart1);

        RX_len = sizeof(RX) - __HAL_DMA_GET_COUNTER(huart1.hdmarx);

        ProcessSMS(); 

        memset(RX, 0, sizeof(RX));
        RX_len = 0;
        HAL_UART_Receive_DMA(&huart1, RX, sizeof(RX));
    }
}
