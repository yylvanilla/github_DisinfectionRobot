#include "yahboom_camera.h"
#include "app_mywifi.h"
#include "app_myhttpd.hpp"
#include "app_mymdns.h"

#include "esp_log.h"
#include "driver/spi_common.h"
#include "esp_chip_info.h"
#include "esp_system.h"
#include "esp_flash.h"

#include "my_usart.h"
#include "my_usart1_user.h"
#include "my_user_iic.h"
#include "mykey.h"
#include <cstring>

//AI识别部分
#include "yahboom_color_detection.hpp" //颜色识别

//可以在配置改成串口，目前是串口

static QueueHandle_t xQueueAIFrame = NULL;
static QueueHandle_t xQueueAIUSERFrame = NULL;
static QueueHandle_t xQueuemyvirtualKey = NULL;

static const char TAG[] = "main_AI_version";
char Version[] = "AI_V1.5.1";
uint16_t wifi_Mode = 2; 

extern "C" void app_main(void)
{
    uint8_t ver_data[50]="\0";

    xQueueAIFrame = xQueueCreate(2, sizeof(camera_fb_t *));

    xQueueAIUSERFrame = xQueueCreate(2, sizeof(camera_fb_t *));

    xQueuemyvirtualKey = xQueueCreate(1, sizeof(int *));

    My_Uart1_user_Init(xQueuemyvirtualKey);//串口1初始化
    My_i2c_init(xQueuemyvirtualKey);//I2C初始化 

    //连接wifi
    app_mywifi_main();

    //摄像头相关
    my_register_camera(PIXFORMAT_RGB565, FRAMESIZE_QVGA, 2, xQueueAIFrame);// FRAMESIZE_VGA,会卡， _240X240
    app_mymdns_main();

    //颜色识别
    register_color_detection(xQueueAIFrame, xQueuemyvirtualKey, NULL, xQueueAIUSERFrame, true); 
    register_httpd(xQueueAIUSERFrame, NULL, true); 

    //按键初始化 
    Key_Init(xQueuemyvirtualKey);

    //串口0
    My_Uart_Init(xQueuemyvirtualKey);

    //直接把版本号发送出来+ 串口助手也能查询
    sprintf((char*)ver_data,"YAHBOOM Board Ver:%s\r\n",Version);
    Uart_Send_Data(ver_data,strlen((char*)ver_data)); 

}
