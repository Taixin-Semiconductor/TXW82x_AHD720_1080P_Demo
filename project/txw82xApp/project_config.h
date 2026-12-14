#ifndef __SDK_PROJECT_CONFIG_H__
#define __SDK_PROJECT_CONFIG_H__

#define CUSTOMER_ID 13

/*
 * CUSTOMER_ID :
 *
 * 13 82xApp_AHD720_1080P_Demo
 */
#if (CUSTOMER_ID == 13)
/*****************************************************************************
 * 双路 MIPI 1080P(H264) + AHD 720P(MJPEG)
 * 两路都是 25 fps，H264 纯 I 帧编码
 * 录卡图传都是原分辨率
 * MIPI录卡(MP4)：H264 + aac(8KHz/16bit)
 * AHD录卡(AVI)：MJPEG + pcm
 * 拍照(MJPEG)：两路原分辨率拍照
 * 图传:RTSP
 * 默认地址(MIPI): rtsp://ip:554/h264?0
 * 默认地址(AHD): rtsp://ip:554/webcam?ahd
 * 文件系统：FAT32、EXFAT(配合ffconf.h设置)
 * 支持录风者APP
 * 注意：双路方案需要配置 CPU 240M, FLASH 80M, 4线SD
 ****************************************************************************/

/***************************************************************
 * 打开PIN_FROM_PARAM,通过脚本和config.cfg去生成对应的io配置信息
 * 请查看重要的文件:pin_param.h、config.cfg两个文件
 *************************************************************/
#define PIN_FROM_PARAM

/*****************************************
 * 打开对应demo的宏
 ****************************************/
#define SYS_APP_DOUBLE_SENSOR

/**********************************************************************
 * 系统必要信息宏
 * CONFIG_PSRAM_AVHEAP_SIZE:为应用分配的psram宏,需要根据应用场景分配
 * PSRAM_HEAP:如果需要用到psram,需要打开PSRAM_HEAP
 ********************************************************************/
#define DEFAULT_SYS_CLK                 (240*1000000) 

#define PSRAM_HEAP                      //如果需要psram当作heap,需要打开这个宏
#define AV_PSRAM_HEAP
#define AV_HEAP

#define CONFIG_PSRAM_AVHEAP_SIZE        (7*1024*1024 + 512*1024)
#define CONFIG_AVHEAP_SIZE              (100*1024 + 78*1024)

#define MORE_SRAM                       1

/******************************************************************************
 * wifi的必要参数配置
 ******************************************************************************/
///////////////wifi parameter////////////
#define WIFI_RF_PWR_LEVEL               0           //选择WIFI功率
#define WIFI_RTS_THRESHOLD              -1          //RTS阈值，-1等效于不用RTS
#define WIFI_RTS_MAX_RETRY              2           //RTS重试次数，范围为2~16
#define WIFI_TX_MAX_RETRY               15          //最大传输次数，范围为1~31

#define WIFI_TX_SUPP_RATE               0x0FFFFF    //TX速率支持，每1bit对应一种速率
#define WIFI_MULICAST_RETRY             0           //组播帧传输次数
#define WIFI_ACS_CHAN_LISTS             0x1FFF      //要扫描的信道。每1bit对应1个信道(bit 0~11 -> chan 1~12)
#define WIFI_ACS_SCAN_TIME              150         //每个信道的扫描时间，单位ms
#define CHANNEL_DEFAULT                 0
#define SSID_DEFAULT                    "150X1-"    //"150X1-0768c1a3"
#define WIFI_TX_DUTY_CYCLE              100         //tx发送占空比，单位是%，范围是0~100
#define WIFI_SSID_FILTER_EN             0           //是否使能SSID过滤功能。使能后，只有隐藏SSID和指定SSID的beacon才会上传
#define WIFI_PREVENT_PS_MODE_EN         1           //是否尽可能的阻止sta进入休眠
#define WIFI_PS_NO_FRM_LOSS_EN          1           //tx缓存的休眠帧是否不允许丢弃
#define WIFI_TX_AGG_EN                  1           //没时延要求可以开聚合。一般来说连路由就设1，连手机就设0
#define WIFI_RX_AGG_EN                  0           //没时延要求可以开聚合。一般来说连路由就设1，连手机就设0
#define NET_IP_ADDR_DEFAULT             0x01A9A8C0  //192.168.169.1
#define NET_MASK_DEFAULT                0x00FFFFFF  //255.255.255.0
#define NET_GW_IP_DEFAULT               0x01A9A8C0  //192.168.169.1
#define DHCPD_START_IP_DEFAULT          0x64A9A8C0  //192.168.169.100
#define DHCPD_END_IP_DEFAULT            0xFEA9A8C0  //192.168.169.254
#define DHCPD_DNS1_DEFAULT              0x01A9A8C0  //192.168.169.1
#define DHCPD_DNS2_DEFAULT              0x01A9A8C0  //192.168.169.1
#define DHCPD_ROUTER_DEFAULT            0x01A9A8C0  //192.168.169.1

/*****************************************************************
 * VCAM开关,部分io电源域需要打开才有电
 *****************************************************************/
#define VCAM_EN                         1
#define VCCSD_33                        0

/*******************************************************************
 * 图像编码相关参数
 * 根据sensor的类型打开 DVP_EN 或者是 MIPI_CSI_EN
 * DUAL_EN     : 多个sensor打开，空间不足保持关闭
 * H264_I_ONLY : 1080p 打开
 ******************************************************************/
#define DET_EN							0
#define DVP_EN                          0
#define MIPI_CSI_EN                     1
#define DUAL_EN                         1
#define VPP_EN                          1
#define ISP_EN                          1	
#define JPG_EN                          1
#define H264_EN                         1
#define H264_I_ONLY                     1
#define SCALE_EN                        1
#define SDH_EN                          1
#define FS_EN                           1

/*******************************************************************
 * 打开拍照模式(紧紧支持录风者模式)
 ******************************************************************/
#define TAKEPHOTO_EN                      1

/***************************************************
 * sensor型号配置
#define DEV_SENSOR_OV7725               0
#define DEV_SENSOR_OV7670               0
#define DEV_SENSOR_OV9734				0
#define DEV_SENSOR_GC0308               0
#define DEV_SENSOR_OV2640               0
#define DEV_SENSOR_BF3A03               0
#define DEV_SENSOR_BF2013               0
#define DEV_SENSOR_OV2685               0
#define DEV_SENSOR_BF30A2               0
#define DEV_SENSOR_H62                  0
#define DEV_SENSOR_H63P                 0
#define DEV_SENSOR_SC1346               0
#define DEV_SENSOR_GC1084               0
#define DEV_SENSOR_GC2083               0
#define DEV_SENSOR_GC2053               0
#define DEV_SENSOR_GC20C3               0
#define DEV_SENSOR_SC2336P              0
#define DEV_SENSOR_SC2331               0
#define DEV_SENSOR_F38P                 0
#define DEV_SENSOR_F37P                 0
#define DEV_SENSOR_TP9950               0
 **************************************************/
#define DEV_SENSOR_XS9950               1
#define DEV_SENSOR_GC2053   			1

/***********************************************************
 *默认mjpeg的节点数量,要根据mjpeg启动的分辨率去考虑
 默认节点大小:16*1024
 720P:算mjpeg大小50-80K,给10个节点足够
 1080P:算mjpeg大小100-150K,给20个节点足够
 TARGET_JPG_LEN ： 目标mjpeg的大小
 其他分辨率,根据实际情况去配置
 * ********************************************************/
#define JPG_NODE_COUNT                  20
#define TARGET_JPG_LEN                  50000
#define MAX_JPG_CONCAT_RECV             62

/*************************************************************
 * scale3 节点数量
 ************************************************************/
#define MAX_COUNT                       2

/***********************************************************
 *音频及功放使能io配置
 * ********************************************************/
#define AUDIO_EN                        1
#define AAC_ENC_CTRL                    2
#define AUADC_TIME_INTERVAL             20
#define MAX_AUADC_TXBUF                 125
#define MAX_AAC_ENCODE_RXBUF            125
#define MAX_AAC_ENCODE_TXBUF            20

#define AVI_AUDIO_WRITE_FRAME_NUM       6
#define LOOP_REMAIN_CAP                 900
#define CAM_MASK_ENABLE                 18	// BIT(1) || BIT(4)
#define CSC_MSI_TX_NUM                  1

/***********************************************************
* LCD屏
********************************************************** */
#define LCD_EN                          1
#define DMA2D_EN                        1
#define LCD_ST7701S_MIPI_EN             1
#define LCD_ST7735_EN                   0

#define KEY_MODULE_EN                   1
#define TOUCH_PAD_EN                    0

/************************************************************************
* 开启文件系统优化
 ************************************************************************/
#define USE_FAT_CACHE                   1

/*================== end =================*/

#endif

#endif
