#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>

#include "NK_Export.h"

int main (void)
{
	printf ("Hello World\n");
	pstINIFILE pIniFun = GetInstIniFile();
	if(NK_Nil == pIniFun)
	{
		return NK_Nil;
	}
	HINIFILE hIniFile = pIniFun->create("Test1.Ini");
	if(NK_Nil == hIniFile)
	{
		return NK_Nil;
	}
	pIniFun->write_text(hIniFile, "Test", "Name", "Value");
	pIniFun->write_text(hIniFile, "Test", "Name", "OverWrittenValue");
	pIniFun->write_text(hIniFile,"Test", "Port", "COM1");
	pIniFun->write_text(hIniFile,"Test", "User", "James Brown jr.");

	pIniFun->write_int(hIniFile,"IO-Port", "Com", 2);
	pIniFun->write_bool(hIniFile, "IO-Port", "IsValid", 0);
	pIniFun->write_double(hIniFile,"TheMoney", "TheMoney", 67892.00241);
	pIniFun->write_int(hIniFile, "Test", "ToDelete", 1234);

	pIniFun->SaveFile(hIniFile,"Test2.Ini");
	pIniFun->destory(hIniFile);

	NK_Char ini_buf[1024] = {0};
	HINIFILE hRead = pIniFun->create("hi3507_ipcam.ini");
	if(NK_Nil == hRead)
	{
		return NK_Nil;
	}
	printf("magic:%s \n", pIniFun->read_text(hRead, "FIRMWARE", "magic", "", ini_buf, sizeof(ini_buf)));
	printf("name:%s \n", pIniFun->read_text(hRead, "FIRMWARE", "name", "NAME", ini_buf, sizeof(ini_buf)));
	printf("model:%s \n", pIniFun->read_text(hRead, "FIRMWARE", "model", "MODEL", ini_buf, sizeof(ini_buf)));
	pIniFun->destory(hRead);

	return 0;
}
