/* USER CODE BEGIN Header */
/**
  ****************************************************************************
  * @file           : main.c
  * @brief          : Hệ thống chống ngập (Servo hạ cửa ở cả 3 mức)
  ****************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim1;

/* USER CODE BEGIN PV */
// --- BIẾN TOÀN CỤC ---
uint32_t loop_counter = 0;

// Cấu hình vị trí Servo (Góc 90 độ)
// 1500 = Cửa Mở (Vị trí cao/Ban đầu) - Góc 90 độ
// 500  = Cửa Đóng (Vị trí thấp/Chặn nước) - Góc 0 độ
#define SERVO_POS_MO       1100 
#define SERVO_POS_DONG     500
#define SERVO_STEP         20   // Tốc độ servo (càng nhỏ càng mượt)

uint16_t servo_curr = SERVO_POS_MO; // Vị trí hiện tại
uint16_t servo_dest = SERVO_POS_MO; // Vị trí đích đến

// Timer đếm trễ 1.5s
uint32_t flood_timer = 0;
#define DELAY_1_5_SEC  30  // 30 * 50ms = 1500ms

// Timer cho còi (GPIO_PIN_1) - 1 phút = 60 giây = 1200 * 50ms
uint32_t buzzer_timer = 0;
#define BUZZER_1_MIN  1200  // 1200 * 50ms = 60000ms = 1 phút

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
GPIO_PinState Read_Sensor_Safe(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);

/* USER CODE BEGIN 0 */
// --- CẤU HÌNH PHẦN CỨNG (ĐÃ SỬA LỖI XUỐNG DÒNG) ---
// QUAN TRỌNG: Kiểm tra lại logic phao của bạn
// Ở đây giả định: Phao nổi (Có nước) = Mạch hở = PULLUP lên 1
//                 Phao chìm (Hết nước) = Nối mass = Về 0
#define PHAO_CO_NUOC    GPIO_PIN_SET   
#define PHAO_HET_NUOC   GPIO_PIN_RESET 

// Input (Phao) - MỖI DEFINE MỘT DÒNG
#define P1_PORT GPIOA
#define P1_PIN  GPIO_PIN_0 // Mức 1

#define P2_PORT GPIOA
#define P2_PIN  GPIO_PIN_1 // Mức 2

#define P3_PORT GPIOA
#define P3_PIN  GPIO_PIN_2 // Mức 3 (Khẩn cấp)

#define P4_PORT GPIOA
#define P4_PIN  GPIO_PIN_3 // Phao ngoài (Chống tràn)

// Output
#define PUMP_PORT   GPIOB
#define PUMP_PIN    GPIO_PIN_0

#define BUZZ_PORT   GPIOB
#define BUZZ_PIN    GPIO_PIN_1

#define LED1_PORT   GPIOB
#define LED1_PIN    GPIO_PIN_3

#define BUZZER2_PORT   GPIOB
#define BUZZER2_PIN    GPIO_PIN_5

#define SERVO_TIM   &htim1
#define SERVO_CHAN  TIM_CHANNEL_1

/* USER CODE END 0 */

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_TIM1_Init();
  
  /* USER CODE BEGIN 2 */
  HAL_TIM_PWM_Start(SERVO_TIM, SERVO_CHAN);
  
  // Reset trạng thái ban đầu
  servo_curr = SERVO_POS_MO;
  servo_dest = SERVO_POS_MO;
  __HAL_TIM_SET_COMPARE(SERVO_TIM, SERVO_CHAN, SERVO_POS_MO);

  HAL_GPIO_WritePin(PUMP_PORT, PUMP_PIN, GPIO_PIN_RESET);
HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LED1_PORT, LED1_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(BUZZER2_PORT, BUZZER2_PIN, GPIO_PIN_RESET);
  
  HAL_Delay(500); 
  /* USER CODE END 2 */

  while (1)
  {
    /* USER CODE BEGIN 3 */
    
    // 1. ĐỌC CẢM BIẾN
    GPIO_PinState st1 = Read_Sensor_Safe(P1_PORT, P1_PIN);
    GPIO_PinState st2 = Read_Sensor_Safe(P2_PORT, P2_PIN);
    GPIO_PinState st3 = Read_Sensor_Safe(P3_PORT, P3_PIN);
    GPIO_PinState st4 = Read_Sensor_Safe(P4_PORT, P4_PIN);

    // 2. LOGIC ĐIỀU KHIỂN BƠM - ĐÈN - CÒI
    if (st3 == PHAO_CO_NUOC) // --- MỨC 3 (KHẨN CẤP) ---
    {
        HAL_GPIO_WritePin(PUMP_PORT, PUMP_PIN, GPIO_PIN_SET);
        
        // Đếm timer còi
        if (buzzer_timer < BUZZER_1_MIN) {
            buzzer_timer++;
        }
        
        // Còi GPIO_PIN_1: Kêu 1 phút rồi tắt hoàn toàn
        if (buzzer_timer < BUZZER_1_MIN) {
            // Còn trong thời gian 1 phút -> nháy còi
            if (loop_counter % 2 == 0) {
                HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_SET);
            } else {
                HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_RESET);
            }
        } else {
            // Đã quá 1 phút -> tắt hẳn còi
            HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_RESET);
        }
        
        // Nháy LED1 và BUZZER2 rất nhanh (vẫn kêu suốt)
        if (loop_counter % 2 == 0) {
            HAL_GPIO_WritePin(LED1_PORT, LED1_PIN, GPIO_PIN_SET);
            HAL_GPIO_WritePin(BUZZER2_PORT, BUZZER2_PIN, GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(LED1_PORT, LED1_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER2_PORT, BUZZER2_PIN, GPIO_PIN_RESET);
        }
        
        // Tiếp tục đếm timer nếu chưa đủ
        if (flood_timer < DELAY_1_5_SEC) flood_timer++;
    }
    else if (st2 == PHAO_CO_NUOC) // --- MỨC 2 (CẢNH BÁO) ---
    {
        HAL_GPIO_WritePin(PUMP_PORT, PUMP_PIN, GPIO_PIN_SET);
        HAL_GPIO_WritePin(BUZZER2_PORT, BUZZER2_PIN, GPIO_PIN_RESET); // Tắt BUZZER2

        // Đếm timer còi
        if (buzzer_timer < BUZZER_1_MIN) {
            buzzer_timer++;
        }
        
        // Còi GPIO_PIN_1: Kêu 1 phút rồi tắt hoàn toàn
        if (buzzer_timer < BUZZER_1_MIN) {
            // Còn trong thời gian 1 phút -> nháy còi
            if (loop_counter % 4 < 2) {
                HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_SET);
            } else {
                HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_RESET);
            }
        } else {
            // Đã quá 1 phút -> tắt hẳn còi
            HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_RESET);
        }
        
        // Nháy LED1
        if (loop_counter % 4 < 2) {
            HAL_GPIO_WritePin(LED1_PORT, LED1_PIN, GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(LED1_PORT, LED1_PIN, GPIO_PIN_RESET);
}
        
        if (flood_timer < DELAY_1_5_SEC) flood_timer++;
    }
    else if (st1 == PHAO_CO_NUOC) // --- MỨC 1 (CÓ NƯỚC) ---
    {
        HAL_GPIO_WritePin(PUMP_PORT, PUMP_PIN, GPIO_PIN_SET);
        HAL_GPIO_WritePin(LED1_PORT, LED1_PIN, GPIO_PIN_SET); // Sáng cố định
        
        HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(BUZZER2_PORT, BUZZER2_PIN, GPIO_PIN_RESET);

        // Bắt đầu đếm thời gian trễ hạ cửa
        if (flood_timer < DELAY_1_5_SEC) flood_timer++;
        
        // Reset timer còi ở mức 1
        buzzer_timer = 0;
    }
    else // --- MỨC 0 (AN TOÀN) ---
    {
        HAL_GPIO_WritePin(PUMP_PORT, PUMP_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED1_PORT, LED1_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(BUZZER2_PORT, BUZZER2_PIN, GPIO_PIN_RESET);
        
        // Reset timer khi khô ráo
        flood_timer = 0;
        buzzer_timer = 0;
    }

    // 3. LOGIC ĐIỀU KHIỂN CỬA (SERVO) - HẠ CỬA Ở CẢ 3 MỨC
    
    // Điều kiện HẠ CỬA: CÓ NƯỚC Ở BẤT KỲ MỨC NÀO (P1, P2, hoặc P3) VÀ đã chờ đủ 1.5s
    if ((st1 == PHAO_CO_NUOC || st2 == PHAO_CO_NUOC || st3 == PHAO_CO_NUOC) && flood_timer >= DELAY_1_5_SEC)
    {
        servo_dest = SERVO_POS_DONG; // 500 (Góc 0 độ)
    }
    // Điều kiện MỞ CỬA: TẤT CẢ phao trong (P1, P2, P3) đều HẾT NƯỚC VÀ Phao 4 cũng hết
    else if (st1 == PHAO_HET_NUOC && st2 == PHAO_HET_NUOC && st3 == PHAO_HET_NUOC && st4 == PHAO_HET_NUOC)
    {
        servo_dest = SERVO_POS_MO;   
    }
    // Nếu vẫn còn nước ở bất kỳ đâu -> Giữ nguyên trạng thái

    // Thực hiện di chuyển mượt
    if (servo_curr < servo_dest) {
        servo_curr += SERVO_STEP;
        if (servo_curr > servo_dest) servo_curr = servo_dest;
    } 
    else if (servo_curr > servo_dest) {
        servo_curr -= SERVO_STEP;
        if (servo_curr < servo_dest) servo_curr = servo_dest;
    }
    
    __HAL_TIM_SET_COMPARE(SERVO_TIM, SERVO_CHAN, servo_curr);

    // 4. LOOP CONTROL
    loop_counter++;
    HAL_Delay(50); // 50ms per loop
    /* USER CODE END 3 */
  }
}

/* USER CODE BEGIN 4 */
GPIO_PinState Read_Sensor_Safe(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    // Đọc 2 lần để chống nhiễu
    if (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == PHAO_CO_NUOC)
    {
        HAL_Delay(5);
        if (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == PHAO_CO_NUOC) return PHAO_CO_NUOC;
    }
    return PHAO_HET_NUOC; 
}
/* USER CODE END 4 */

/**
  * @brief System Clock Configuration
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) Error_Handler();

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) Error_Handler();
}

static void MX_TIM1_Init(void)
{
  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 71;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 19999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK) Error_Handler();
  
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK) Error_Handler();
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK) Error_Handler();
  
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK) Error_Handler();
  
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
  
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK) Error_Handler();
  
  HAL_TIM_MspPostInit(&htim1);
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_3|GPIO_PIN_5, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_3|GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

void Error_Handler(void)
{
  __disable_irq();
  while (1) {}
}