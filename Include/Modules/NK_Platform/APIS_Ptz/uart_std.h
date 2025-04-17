#ifndef __UART_STD_H__
#define __UART_STD_H__

typedef struct {
	int FdDev;
} Uart_Cxt;

Uart_Cxt * UART_Init(char * DevName);
void UART_Exit(Uart_Cxt * Cxt);

int UART_Setting(Uart_Cxt * Cxt, int BaudRate, int DataBits, char Parity, int StopBits);
int UART_Send(Uart_Cxt * Cxt, unsigned char * buff, int size);

#endif //__UART_STD_H__
