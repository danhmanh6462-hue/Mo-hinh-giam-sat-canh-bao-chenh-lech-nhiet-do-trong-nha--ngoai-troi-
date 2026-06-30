#include "main.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_usart1_rx;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C1_Init(void);

char mobileNumber[] = "0869756529";  
char ATcommand[80];
char HT[80];
char Scroll[17];
char buffer[30] = {0};
char RX[100];
uint8_t ATisOK = 0;
uint16_t RX_len = 0;
uint8_t flag_sms_sent = 0,buzzer_on = 0, door_open_prev= 0;
uint32_t buzzer_start = 0;

uint8_t int_temp =0, int_temp2 =0;
uint8_t int_hum =0, int_hum2 =0;
uint8_t float_temp =0, float_temp2 =0;
uint8_t float_hum =0, float_hum2 =0;
uint8_t checkSum =0, checkSum2 =0;

#define Dia_chi_LCD 0x4E // �ia chi mac dinh cua modul PCF8574
	void Lcd_Ghi_Lenh (char lenh)
{
	char data_u, data_l;
	uint8_t data_t[4];
	data_u = (lenh&0xf0);
	data_l = ((lenh<<4)&0xf0);
	data_t[0] = data_u|0x0C; //en=1, rs=0
	data_t[1] = data_u|0x08; //en=0, rs=0
	data_t[2] = data_l|0x0C; //en=1, rs=0
	data_t[3] = data_l|0x08; //en=0, rs=0
	HAL_I2C_Master_Transmit (&hi2c1, Dia_chi_LCD,
                          (uint8_t *) data_t, 4, 100);
}

void Lcd_Ghi_Dulieu (char data)
{
	char data_u, data_l;
	uint8_t data_t[4];
	data_u = (data&0xf0);
	data_l = ((data<<4)&0xf0);
	data_t[0] = data_u|0x0D; //en=1, rs=1
	data_t[1] = data_u|0x09; //en=0, rs=1
	data_t[2] = data_l|0x0D; //en=1, rs=1
	data_t[3] = data_l|0x09; //en=0, rs=1
	HAL_I2C_Master_Transmit (&hi2c1, Dia_chi_LCD,
	                        (uint8_t *) data_t, 4, 100);
}

void Lcd_Ghi_Chuoi(char *s)
{
	while(*s)
	{
		Lcd_Ghi_Dulieu(*s);
		s++;
	}
}
void LCD_cau_hinh(void)
{
	Lcd_Ghi_Lenh(0x03);
	HAL_Delay(100);
	Lcd_Ghi_Lenh(0x02);
	Lcd_Ghi_Lenh(0x06);
	Lcd_Ghi_Lenh(0x0C);
	Lcd_Ghi_Lenh(0x28);
	Lcd_Ghi_Lenh(0x01);
	HAL_Delay(200);
}

void delay_us (uint16_t time_us)
{
	HAL_TIM_Base_Start(&htim2);
	htim2.Instance->CNT=0;
	while(htim2.Instance->CNT < time_us)
	{}
		HAL_TIM_Base_Stop(&htim2);
}

//PA11:OUTPUT
void setToOutput()
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

//PA11:INPUT
void setToInput()
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}
//PA12:OUTPUT
void setToOutput2()
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

//PA12:INPUT
void setToInput2()
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void DHT11_Start()
{
	setToOutput();
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_11,1);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_11,0);
	HAL_Delay(20);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_11,1);
	setToInput();
	while(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_11)==1); 
	 //Doi PA11=0
	while(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_11)==0); 
	 //Doi PA11=1
	while(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_11)==1); 
	 //Doi PA11=0
	//Da=0 -> 40bit bd dc truyen
}
void DHT11_Start2()
{
	setToOutput2();
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_12,1);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_12,0);
	HAL_Delay(20);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_12,1);
	setToInput2();
	while(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_12)==1);
	 //Doi PA12=0
	while(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_12)==0);  
	 //Doi PA12=1
	while(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_12)==1);  
	 //Doi PA12=0
	//Da=0 -> 40bit bd dc truyen
}
uint8_t DHT11_Read_byte()
{
	uint8_t res=0, i=0;
	for(i=0; i<8; i++)
	{
	 while(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_11)==0); //Doi PA11=1
	 delay_us(50);
	 if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_11)==1)
	 {// bit1
		 res = (res<<1) | (1<<0);
	 }
	 else
	 {//bit0
		 res = (res<<1) & ~(1<<0);
	 }
	 while(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_11)==1);  //Doi PA11=0
	}
	//res:8bit (1byte)	
	return res;
}
uint8_t DHT11_Read_byte2()
{
	uint8_t res=0, i=0;
	for(i=0; i<8; i++)
	{
	 while(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_12)==0);  //Doi PA12=1
	 delay_us(50);
	 if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_12)==1)
	 {// bit1
		 res = (res<<1) | (1<<0);
	 }
	 else
	 {//bit0
		 res = (res<<1) & ~(1<<0);
	 }
	 while(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_12)==1);  //Doi PA12=0
	}
	//res:8bit (1byte)	
	return res;
}
void DHT11_Handle()
{
	DHT11_Start();
	int_hum = DHT11_Read_byte();
	float_hum = DHT11_Read_byte();
	int_temp = DHT11_Read_byte();
	float_temp = DHT11_Read_byte();
	checkSum = DHT11_Read_byte();
}
void DHT11_Handle2()
{
	DHT11_Start2();
	int_hum2 = DHT11_Read_byte2();
	float_hum2 = DHT11_Read_byte2();
	int_temp2 = DHT11_Read_byte2();
	float_temp2 = DHT11_Read_byte2();
	checkSum2 = DHT11_Read_byte2();
}
void Scrolllcd()
{
	Lcd_Ghi_Lenh(0xC0);
	sprintf(HT,"Indoor: %d Outdoor: %d",int_temp,int_temp2);
	for(int i=0; i < strlen(HT)-15; i++) 
	{     
		strncpy(Scroll, &HT[i], 16);
		Scroll[16] = '\0';                      
		Lcd_Ghi_Lenh(0xC0);                     
		Lcd_Ghi_Chuoi(Scroll);
		HAL_Delay(300);
	}
}
void UART_Start_DMA()
{
    HAL_UART_Receive_DMA(&huart1, RX, sizeof(RX));
    __HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE); // bat ngat IDLE
}
void SendSMS() 
{
    sprintf(ATcommand, "AT+CMGF=1\r\n");
    HAL_UART_Transmit(&huart1, ATcommand, strlen(ATcommand), 1000);
    HAL_Delay(500);

    sprintf(ATcommand, "AT+CMGS=\"%s\"\r\n", mobileNumber);
    HAL_UART_Transmit(&huart1, ATcommand, strlen(ATcommand), 1000);
    HAL_Delay(500);
	
		sprintf(ATcommand,"Nhiet do hien tai\r\nIndoor: %d\r\nOutdoor: %d",int_temp,int_temp2);
    HAL_UART_Transmit(&huart1, ATcommand, strlen(ATcommand), 1000);
    HAL_Delay(500);

    uint8_t endChar = 0x1A;
    HAL_UART_Transmit(&huart1, &endChar, 1, 1000);
}
void SendSMSDif() 
{
    sprintf(ATcommand, "AT+CMGF=1\r\n");
    HAL_UART_Transmit(&huart1, ATcommand, strlen(ATcommand), 1000);
    HAL_Delay(500);

    sprintf(ATcommand, "AT+CMGS=\"%s\"\r\n", mobileNumber);
    HAL_UART_Transmit(&huart1, ATcommand, strlen(ATcommand), 1000);
    HAL_Delay(500);

		sprintf(ATcommand,"Canh bao nhiet do chenh lech, chu y khi di chuyen ra vao cua\r\nIndoor: %d\r\nOutdoor: %d",int_temp,int_temp2);
    HAL_UART_Transmit(&huart1, ATcommand, strlen(ATcommand), 1000);
    HAL_Delay(500);

    uint8_t endChar = 0x1A;
    HAL_UART_Transmit(&huart1, &endChar, 1, 1000);
}
void ProcessSMS()
{
    // Dam bao chuoi ket thuc
    RX[RX_len] = '\0';

    // Kiem tra co chuoi +CMT: (tin nhan moi)
    char *cmt = strstr((char *)RX, "+CMT:");
    if (cmt != NULL)
    {
        // Tim xuong dong de lay noi dung SMS
        char *content = strchr(cmt, '\n');
        if (content != NULL)
        {
            content++; // bo qua ki tu xuong dong

            if (strstr(content, "Temp?") != NULL)
            {
                SendSMS();  
            }
						if (strstr(content, "ON FAN") != NULL)
            {
                HAL_GPIO_WritePin(GPIOA,GPIO_PIN_15,1);
            }
						if (strstr(content, "OFF FAN") != NULL)
            {
                HAL_GPIO_WritePin(GPIOA,GPIO_PIN_15,0);
            }
        }
    }
}
int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  MX_I2C1_Init();

	LCD_cau_hinh();
	Lcd_Ghi_Lenh(0x80);
	Lcd_Ghi_Chuoi("Nhom4_DACNDT-VT");
	HAL_Delay(100);
	Lcd_Ghi_Lenh(0xC0);
	Lcd_Ghi_Chuoi("Starting System");
	HAL_Delay(2000);
	
	Lcd_Ghi_Lenh(0x01);
	HAL_Delay(100);
	Lcd_Ghi_Lenh(0x80);
	Lcd_Ghi_Chuoi("Checking SIM");
while(!ATisOK)
{	
	memset(buffer, 0, sizeof(buffer));
	sprintf(ATcommand, "AT\r\n");
	HAL_UART_Transmit(&huart1, ATcommand, strlen(ATcommand), 1000);
	
	HAL_UART_Receive(&huart1, (uint8_t*)buffer, sizeof(buffer), 1000);
	HAL_Delay(2000);
	if (strstr((char*)buffer, "OK") != NULL)
	{
			ATisOK = 1;
	}
	
}
	Lcd_Ghi_Lenh(0xC0);
	Lcd_Ghi_Chuoi("OK");
	UART_Start_DMA();

  while (1)
  {
	DHT11_Handle();
	HAL_Delay(500);
	DHT11_Handle2();
	HAL_Delay(500);

	if(abs(int_temp-int_temp2)>=10)
	{
		Lcd_Ghi_Lenh(0x01);
		HAL_Delay(50);
		Lcd_Ghi_Lenh(0x80);
		sprintf(HT,"Warning");
		Lcd_Ghi_Chuoi(HT);
		HAL_Delay(50);
		Scrolllcd();

		uint8_t door_open = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_15);

		if(door_open==1 && door_open_prev==0) 
		{
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,1); 
				buzzer_start = HAL_GetTick();
				buzzer_on = 1;
		}

		if(buzzer_on==1)
		{
				if(HAL_GetTick() - buzzer_start >= 5000 || door_open==0) 
				{
						HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,0); 
						buzzer_on = 0;
				}
		}

		door_open_prev = door_open;

		if (flag_sms_sent == 0)
        {
            SendSMSDif(); 
            flag_sms_sent = 1; 
        }
		}
	else
	{
		Lcd_Ghi_Lenh(0x01);
		HAL_Delay(50);
		Lcd_Ghi_Lenh(0x80);
		sprintf(HT,"Indoor: %d",int_temp);
		Lcd_Ghi_Chuoi(HT);
		HAL_Delay(50);
		Lcd_Ghi_Lenh(0xC0);
		sprintf(HT,"Outdoor: %d",int_temp2);
		Lcd_Ghi_Chuoi(HT);
		flag_sms_sent = 0;
		HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8,0);
		door_open_prev = 0;
	}
	}
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}
static void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
}
static void MX_TIM2_Init(void)
{

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 7;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 65535;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
}
static void MX_USART1_UART_Init(void)
{
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
}
static void MX_DMA_Init(void)
{
  __HAL_RCC_DMA1_CLK_ENABLE();
  HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel5_IRQn);

}
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8|GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pin : PB15 */
  GPIO_InitStruct.Pin = GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PA8 PA15 */
  GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PA11 PA12 */
  GPIO_InitStruct.Pin = GPIO_PIN_11|GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}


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

#ifdef  USE_FULL_ASSERT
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
