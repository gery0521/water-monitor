#include "stm32f10x.h"
#include "OLED.h"
#include "ADC.h"
#include "Delay.h"
#include "USART.h"
#include "ESP8266.h"
#include "onenet.h"
#include "DHT11.h"
#include "Key.h"
#include <stdio.h>

// 全局页码：0 = 第一页（PH/ORP/温度），1 = 第二页（TDS/浊度/光照/湿度）
uint8_t page_num = 0;
// WiFi 连接状态：0 = 未连接，1 = 已连接（OLED 上显示）
uint8_t g_wifi_ok = 0;

// 非阻塞 WiFi 连接状态机
static uint8_t  wifi_step = 0;       // ESP8266 初始化步骤 0~3
static uint16_t wifi_retry_cnt = 0;  // 重试间隔计数器
static uint8_t  mqtt_fail_cnt = 0;   // MQTT 连续失败次数
static uint16_t wifi_cooldown = 0; // 重连冷却计数器(100ms/tick)

extern unsigned char esp8266_buf[128];

int main(void)
{
    UART_Init();
    ADC_DataInit();
    OLED_Init();
    Key_Init();

    printf("\r\n--- Water Monitor System Start ---\r\n");

    // 上电即显示，不等待 WiFi
    OLED_ShowString(1, 1, "Water Monitor");
    OLED_ShowString(2, 1, "Starting...");
    Delay_ms(800);
    OLED_Clear();

    uint8_t temp_val, humi_val;

    while (1)
    {
        // ============================================
        // 1. 按键扫描，切换 OLED 页面
        // ============================================
        if (Key_Scan()) 
				{
            page_num = !page_num;
            OLED_Clear();
        }

        // ============================================
        // 2. 处理云端下发数据（心跳保活 / 命令下发）
        // ============================================
        {
            unsigned char *cloud_msg = ESP8266_GetIPD(0);
            if (cloud_msg != NULL) {
                OneNet_RevPro(cloud_msg);
            }
        }

        // ============================================
        // 3. 读取传感器数据（始终执行，不依赖 WiFi）
        // ============================================
        float current_ph   = ADC_Get_PH();
        int   current_tds  = (int)ADC_Get_TDS();
        float current_turb = ADC_Get_Turbidity();
        int   current_orp  = (int)ADC_Get_ORP();
        int   current_lux  = (int)ADC_Get_Light();

        DHT11_Read_Data(&temp_val, &humi_val);
        int   current_humi = (int)humi_val;
        float current_temp = (float)temp_val;

        // ============================================
        // 4. OLED 显示（始终刷新，WiFi 状态在第二行最右边）
        // ============================================
        if (page_num == 0)
        {
            OLED_ShowString(1, 1, "Water Monitor: ");
            
            OLED_ShowString(2, 1, "PH:");
            OLED_ShowNum(2, 4, (uint32_t)current_ph, 2);
            OLED_ShowChar(2, 6, '.');
            OLED_ShowNum(2, 7, (uint32_t)(current_ph * 10) % 10, 1);
					OLED_ShowString(2, 8, " pH");
            // WiFi状态：第2行最右边(第16列) '0'未连接 / '1'已连接
            OLED_ShowChar(2, 16, g_wifi_ok ? '1' : '0');
          
            OLED_ShowString(3, 1, "ORP:     mV");
            // ORP 可能是负数，必须用带符号显示；否则负数会被当成无符号数，OLED 会显示成 6000 多。
            OLED_ShowSignedNum(3, 5, current_orp, 4);
            
            OLED_ShowString(4, 1, "Temp:   .  C");
            OLED_ShowNum(4, 6, (uint32_t)current_temp, 2);
            OLED_ShowChar(4, 8, '.');
            OLED_ShowNum(4, 9, (uint32_t)(current_temp * 10) % 10, 1);
        }
        else
        {
           
            OLED_ShowString(1, 1, "TDS:     ppm");
            OLED_ShowNum(1, 5, current_tds, 4);
           
            OLED_ShowString(2, 1, "Turb:   .  NTU");
            OLED_ShowNum(2, 6, (uint32_t)current_turb, 4);
            OLED_ShowChar(2, 10, '.');
            OLED_ShowNum(2, 11, (uint32_t)(current_turb * 10) % 10, 1);
            // 光照: 4位整数，单位 lux
            OLED_ShowString(3, 1, "Lux:     lux");
            OLED_ShowNum(3, 5, current_lux, 4);
            // 湿度: 3位整数，单位 %%
            OLED_ShowString(4, 1, "Humi:    %%");
            OLED_ShowNum(4, 6, current_humi, 3);
        }

        // ============================================
        // 5. 非阻塞 WiFi 连接（后台逐步进行，带冷却机制防1401错误）
        // ============================================
        if (wifi_cooldown > 0)
        {
            wifi_cooldown--;
        }
        else
        {
            wifi_retry_cnt++;
            if (!g_wifi_ok && wifi_retry_cnt >= 20)   // 每 ~2 秒尝试一步
            {
                wifi_retry_cnt = 0;
                uint8_t result = ESP8266_InitStep(wifi_step);

                if (result == 0)
                {
                    // 当前步骤成功，进入下一步
                    wifi_step++;
                    if (wifi_step >= 4)
                    {
                        // ESP8266 四步全部完成，尝试 MQTT 连接
                        if (OneNet_DevLink() == 0)
                        {
                            g_wifi_ok = 1;
                            mqtt_fail_cnt = 0;
                            wifi_cooldown = 0;
                            printf("--- MQTT Online! ---\r\n");
                        }
                        else
                        {
                            mqtt_fail_cnt++;
                            if (mqtt_fail_cnt >= 3)
                            {
                                // MQTT 连续失败，从 WiFi 第一步重来，加入冷却等待
                                wifi_step = 0;
                                mqtt_fail_cnt = 0;
                                wifi_cooldown = 50;  // 5秒冷却
                                printf("--- MQTT Fail x3, cooldown 5s then restart ---\r\n");
                            }
                            else
                            {
                                wifi_step = 3;   // 保持 TCP，重试 MQTT
                                printf("--- MQTT Failed (%d), retry... ---\r\n", mqtt_fail_cnt);
                            }
                        }
                    }
                }
                // result == 1: 当前步骤失败，保持 wifi_step 不变，下次重试
            }
        }

        // ============================================
        // 6. 定时上传数据
        // ============================================
        static uint16_t upload_cnt = 0;
        upload_cnt++;
        if (upload_cnt >= 20)
        {
            upload_cnt = 0;

            if (g_wifi_ok)
            {
                OneNet_SendData(current_ph, current_tds, current_orp,
                               current_turb, current_lux, current_temp, current_humi);
                printf("Cloud Sync -> PH:%.1f, TDS:%d, ORP:%d, Turb:%.1f, Lux:%d, Temp:%.1f, Humi:%d\r\n",
                       current_ph, current_tds, current_orp, current_turb, current_lux, current_temp, current_humi);
            }
        }

        Delay_ms(100);
    }
}
