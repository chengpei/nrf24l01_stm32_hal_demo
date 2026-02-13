这是一个基于STM32_HAL库使用NRF24L01+模块进行2.4G无线通信收发数据的示例代码

具体参考我的以下博文：

[基于STM32_HAL库使用NRF24L01+模块进行2.4G无线通信](https://www.chengpei.top/archives/stm32-hal-nrf24l01)

直接复制两个驱动文件：

Core/Inc/nrf24l01.h

Core/Src/nrf24l01.c

然后main.c中需要声明一个缓冲区用于接收模块发来的数据：
```c
// 接收地址
uint8_t addr[5] = {0x31, 0x32, 0x33, 0x34, 0x35};  
volatile uint8_t nrf_rx_buffer[NRF24_PAYLOAD_SIZE];  
volatile uint8_t nrf_rx_flag = 0;
```
初始化模块：
```c
NRF24_Init();  
NRF24_SetRxMode(addr);
```
中断回调中接收数据：
```c
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)  
{  
  if(GPIO_Pin == GPIO_PIN_4)  
  {  
    NRF24_IRQ_Handler(nrf_rx_buffer, &nrf_rx_flag);  
  }  
}
```
主循环中打印到串口：
```c
if(nrf_rx_flag)  
{  
  nrf_rx_flag = 0;  
  HAL_UART_Transmit(&huart1, (uint8_t*) nrf_rx_buffer, NRF24_PAYLOAD_SIZE, 100);  
}
```
发送模式也很简单，切换到发送模式发送即可：
```c
NRF24_SetTxMode(addr);  
NRF24_Send("hello world");
```
