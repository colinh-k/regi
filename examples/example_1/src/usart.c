#include "usart.h"

// UART_HandleTypeDef huart2;

static void
USART_MSP_Error_Handler(void)
{
    /* User can add his own implementation to report the HAL error return state
     */
    __disable_irq();
    while (1)
    {
    }
}

// configure the uart that can connect with a host pc
HAL_StatusTypeDef
MX_USART2_UART_Init(UART_HandleTypeDef *huart2)
{
    // TODO: assert not null

    huart2->Instance = USART2;
    huart2->Init.BaudRate = 38400;
    huart2->Init.WordLength = UART_WORDLENGTH_8B;
    huart2->Init.StopBits = UART_STOPBITS_1;
    huart2->Init.Parity = UART_PARITY_NONE;
    huart2->Init.Mode = UART_MODE_TX_RX;
    huart2->Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2->Init.OverSampling = UART_OVERSAMPLING_16;
    huart2->Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    huart2->AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

    return HAL_UART_Init(huart2);
}

// recall that the st hal automatically calls the corresponding HAL_*_MpsInit()
// function inside the related HAL_*_Init(). thus, we must define the MspInit()
// function for uart here
//
// configure uart2 as usual for interrupt mode. configure the dma for tx in
// interrupt mode. then link the uart and dma handles
void
HAL_UART_MspInit(UART_HandleTypeDef *uartHandle)
{
    // since this fn can be called with any uart handle, we make sure to return
    // early if it is not the usart2, which is the only uart we intend to
    // initialize currently
    if (uartHandle->Instance != USART2)
    {
        return;
    }

    // configure uart peripheral clocks, uart gpio port, and dma
    static DMA_HandleTypeDef hdma_tx;
    GPIO_InitTypeDef GPIO_InitStruct = { 0 };

    __HAL_RCC_USART2_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();

    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // dma configuration to transfer data from memory (on device) to the uart
    // (peripheral). this enables us to send a message to the host pc, since
    // uart2 is connected to the st link interface
    hdma_tx.Instance = DMA1_Channel7;

    hdma_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    // uart only has 1 byte in its memory, so we dont want to increment as we
    // send
    hdma_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_tx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_tx.Init.Mode = DMA_NORMAL;
    // TODO: i changed this from high to low. maybe that was the problem ?
    hdma_tx.Init.Priority = DMA_PRIORITY_LOW;

    if (HAL_DMA_Init(&hdma_tx) != HAL_OK)
    {
        USART_MSP_Error_Handler();
    }

    __HAL_LINKDMA(uartHandle, hdmatx, hdma_tx);

    // configure interrupts, both dma and uart
    HAL_NVIC_SetPriority(DMA1_Channel7_IRQn, 0, 1);
    HAL_NVIC_EnableIRQ(DMA1_Channel7_IRQn);

    HAL_NVIC_SetPriority(USART2_IRQn, 0, 1);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
}

void
HAL_UART_MspDeInit(UART_HandleTypeDef *uartHandle)
{
    // TODO: we might be missing some denit code here for the dma
    if (uartHandle->Instance == USART2)
    {
        /* Peripheral clock disable */
        __HAL_RCC_USART2_CLK_DISABLE();

        /**USART2 GPIO Configuration
        PA2     ------> USART2_TX
        PA3     ------> USART2_RX
        */
        HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2 | GPIO_PIN_3);
    }
}
