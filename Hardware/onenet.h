#ifndef _ONENET_H_
#define _ONENET_H_
#include "stm32f10x.h"  


//#define MQTT_PUBLISH_ID			30

_Bool OneNet_DevLink(void);


void OneNet_RevPro(unsigned char *cmd);

unsigned char MqttOnenet_Savedata(char *t_payload, float ph_val, float tds_val);

void OneNet_SendData(float ph, int tds, int orp, float turb, int light, float temp, int humi);

#endif
