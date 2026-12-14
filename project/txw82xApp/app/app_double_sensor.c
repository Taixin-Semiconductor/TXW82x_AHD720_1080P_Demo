#include "sys_config.h"
#include "basic_include.h"
#include "lib/common/atcmd.h"
#include "lib/net/eloop/eloop.h"
#include "lib/video/isp/isp_dev.h"
#include "lib/video/dvp/jpeg/jpg.h"
#include "lib/video/mipi_csi/mipi_csi.h"
#include "lib/video/h264/h264_drv.h"
#include "lib/video/vpp/vpp_dev.h"
#include "lib/video/para_in/para_in_dev.h"
#include "lib/multimedia/msi.h"
#include "stream_define.h"
#include "syscfg.h"

#include "app_lcd/app_lcd.h"
#include "lib/net/dhcpd/dhcpd.h"

#include "audio_msi/audio_adc.h"
#include "audio_msi/audio_dac.h"
#include "lib/audio/audio_code/audio_code.h"
#include "lib/audio/audio_proc/audio_proc.h"
#include "lib/audio/wsola/wsola_process.h"
#include "lib/audio/resample/resample.h"

#if RTT_USB_EN
#include "rtthread.h"
#endif
#include "lib/heap/av_psram_heap.h"
#include "lib/heap/av_heap.h"
#include "app/spook/spook.h"
#include "app/recorder/recorder_viidure.h"
#include "app/app_iic/app_iic.h"
#include "app/video_app/record_thumb.h"
#include "ota.h"

#include "cjson/cJSON.h"
#include "scale_msi/scale_msi.h"
#include "lib/touch/touch_pad.h"
#include "gen420_hardware_msi.h"
#include "lib/sdhost/sdhost.h"
#include "hg_lv_mem.h"
#include "keyWork.h"
#include "video_app/video_msi.h"
#include "video_app/video_app_csc_msi.h"
#include "video_app/yuv_to_yuv_msi.h"

#include "lib/lvgl_rotate_rpc/lvgl_rotate_msi.h"
#include "fpv_mem.h"
#include "hal/i2s.h"
#include "scale/scale_common.h"
#include "takephoto_module/takephoto.h"
#include "scale_msi/scale3_normal_msi.h"
#include "lib/video/miniMP4/mp4_encode_msi2.h"
#include "avi_encode/avi_encode_msi.h"

/******************************************************************************************
 * 推屏(本地预览)布局: 屏 800x480 横向, 主/副镜头各占一半, 即每路都是 400x480
 * 主镜头 1080P: ISP -> VPP data0 -> scale3 -> 400x480 YUV420P -> R_VIDEO_P0
 * 副镜头 720P : AHD YUV422 -> dual_org -> CSC(1280x720 YUV420P) -> scale2 -> 400x480 -> R_VIDEO_P1
 ******************************************************************************************/
#define PREVIEW_LAYER_P0_W   400  /* 主镜头在屏上占的宽度(源图宽) */
#define PREVIEW_LAYER_P0_H   480  /* 主镜头在屏上占的高度(源图高) */
#define PREVIEW_LAYER_P1_W   400  /* 副镜头在屏上占的宽度 */
#define PREVIEW_LAYER_P1_H   480  /* 副镜头在屏上占的高度 */
#define PREVIEW_LAYER_P1_X   400  /* 副镜头层的屏上 x 坐标 */
#define PREVIEW_LAYER_P1_Y   0    /* 副镜头层的屏上 y 坐标 */
#define AHD_VIDEO_CHECK_PIN  255  /* ahd 镜头状态检测引脚, 如：PA_9 */

extern void user_workqueue_init(uint16 pri, void *stack, uint16 stack_size);

/*  
 *  ahd 镜头状态检测，需要自行实现
 *  返回 1 表示在线，0 表示离线
 */
#ifdef SYS_APP_DOUBLE_SENSOR
uint8_t ahd_video_check(void)
{
#if 0
    static uint8_t init_flag = 0;
    static uint8_t last_status = 0;
    uint8_t status = 0;
    if(!init_flag)
    {
        gpio_set_dir(AHD_VIDEO_CHECK_PIN, GPIO_DIR_INPUT);
        init_flag = 1;
    }

    status = gpio_get_val(AHD_VIDEO_CHECK_PIN);
    if (last_status != status)
    {
        if(status)
        {
            os_printf(KERN_INFO "ahd video online\r\n");
        }
        else
        {
            os_printf(KERN_INFO "ahd video offline\r\n");
        }
        last_status = status;
    }
    return status ? 0 : 1;
#endif
    return 1;
}
#endif

static void app_user_protocol()
{
    spook_init();
    config_Viidure(80);
}

// 过滤类型,因为缩略图的stype一定大于FSYPTE_INVALID
static uint8_t filter(void *f, uint8_t recv_type)
{
    struct framebuff *fb  = (struct framebuff *) f;
    uint8_t           res = 1;

    if (fb->mtype == F_JPG && fb->stype == recv_type)
    {
        res = 0;
    }

    return res;
}

// 应用程序初始化
__init static void app_init(void)
{
#ifdef PSRAM_HEAP
    cJSON_Hooks hook;
    hook.malloc_fn = _os_malloc_psram;
    hook.free_fn   = _os_free_psram;
    cJSON_InitHooks(&hook);
#endif

    eloop_init();
    os_task_create("eloop_run", user_eloop_run, NULL, OS_TASK_PRIORITY_NORMAL + 2, 0, NULL, 2048);
    // 独立的文件保存msi(独立线程,后续可以所有的fb需要保存都发到这个msi去执行)
    extern struct msi *file_msi_init(const char *msi_name);
    file_msi_init(R_FILE_MSI);

    auto_h264_msi_init(AUTO_H264, VPP_DATA0, 0, 0, ~0, 0, 0);

    extern struct msi *dual_org_to_msi_init(const char *name, uint16_t w, uint16_t h);
    struct msi *dual_org_msi = dual_org_to_msi_init(S_DUAL_ORG_YUV, 1280, 720);
    
    /* CSC: YUYV422 -> YUV420P, 用于 AHD 720P 这一路的帧格式转换 */
    video_app_csc_msi_init(R_CSC_MSI, CSC_YUYV422, CSC_YUV420P, 1280, 720);
    struct msi *csc_msi = msi_find(R_CSC_MSI, 1);
    if (dual_org_msi && csc_msi) {
        msi_do_cmd(csc_msi, MSI_CMD_CSC, MSI_CSC_MSI_SET_STYPE, FSTYPE_YUV_P1);
        int32 ret = msi_add_output(dual_org_msi, NULL, R_CSC_MSI);
        if (ret != RET_OK) {
            os_printf(KERN_ERR"dual_org_to_msi bind %s fail:%d\r\n", R_CSC_MSI, ret);
        }
    } else {
        os_printf(KERN_ERR"dual_org_to_msi init/bind %s fail, src=%p csc=%p\r\n", R_CSC_MSI, dual_org_msi, csc_msi);
    }

    extern struct msi *yuv_time_watermark(const char *name, uint8_t filter);
    struct msi *watermark = yuv_time_watermark(SR_YUV_WATERMARK, FSTYPE_YUV_P1);
    if (watermark && csc_msi) {
        int32 ret = msi_add_output(csc_msi, NULL, watermark->name);
        if (ret != RET_OK) {
            os_printf(KERN_ERR"csc bind %s fail:%d\r\n", watermark->name, ret);
        }
    }

    static uint16_t gen420_filter[] = {FSTYPE_YUV_P1, FSTYPE_NONE};
    struct msi *gen420_jpg_msi = gen420_jpg_msi_init(SR_VIDEO_AHD, JPGID0, FSTYPE_YUV_P1, JPG_LOCK_GEN420_RECODE, GEN420_QUEUE_JPEG_RECODE, gen420_filter, filter);
    if (gen420_jpg_msi && watermark) {
        int32 ret = msi_add_output(watermark, NULL, gen420_jpg_msi->name);
        if (ret != RET_OK) {
            os_printf(KERN_ERR"watermark bind %s fail:%d\r\n", gen420_jpg_msi->name, ret);
        }
    } else {
        os_printf(KERN_ERR"csc bind %s fail, csc=%p gen420=%p\r\n", gen420_jpg_msi->name, csc_msi, gen420_jpg_msi);
    }

    struct msi *scale2_msi = yuv_to_yuv_msi_init(SR_SCALE2_YUV, R_CSC_MSI, 1);
    if (!scale2_msi)
    {
        os_printf(KERN_ERR"%s init fail\r\n", SR_SCALE2_YUV);
    }

#if LCD_EN

    /* 主镜头: 从 VPP data0 取整帧, scale3 缩成 400x480, 打 FSTYPE_YUV_P0 送 P0(默认坐标 0,0) */
    struct msi *scale3_msi = scale3_normal_msi2(S_PREVIEW_SCALE3, FSTYPE_YUV_P0, PREVIEW_LAYER_P0_W, PREVIEW_LAYER_P0_H);
    if (scale3_msi)
    {
        if (msi_add_output(scale3_msi, NULL, R_VIDEO_P0) != RET_OK)
        {
            os_printf(KERN_ERR"scale3 bind %s fail\r\n", R_VIDEO_P0);
        }
        else
        {
            msi_do_cmd(scale3_msi, MSI_CMD_SCALE3_NORMAL, MSI_SCALE3_START, 1);
        }
    }
    else
    {
        os_printf(KERN_ERR"%s init fail\r\n", S_PREVIEW_SCALE3);
    }

    // /* 副镜头: 从 AHD YUV422 取整帧, dual_org -> CSC -> scale2 -> 400x480 -> R_VIDEO_P1 */
    struct yuv_to_yuv_route_cfg scale2_view_cfg = {0};
    scale2_view_cfg.output_name    = R_VIDEO_P1;
    scale2_view_cfg.filter_stype   = FSTYPE_YUV_P1;
    scale2_view_cfg.filter_src_id  = FRAMEBUFF_SOURCE_CSC;
    scale2_view_cfg.filter_w       = 1280;
    scale2_view_cfg.filter_h       = 720;
    scale2_view_cfg.output_w       = PREVIEW_LAYER_P1_W;
    scale2_view_cfg.output_h       = PREVIEW_LAYER_P1_H;
    scale2_view_cfg.output_stype   = FSTYPE_YUV_P1;
    scale2_view_cfg.output_x       = PREVIEW_LAYER_P1_X;
    scale2_view_cfg.output_y       = PREVIEW_LAYER_P1_Y;
    scale2_view_cfg.priority       = 0;
    int32_t view_handle = yuv_to_yuv_msi_register(scale2_msi, &scale2_view_cfg);
    if (view_handle < 0)
    {
        os_printf(KERN_ERR"%s view route register fail\r\n", SR_SCALE2_YUV);
    }

    msi_cmd(R_VIDEO_P0, MSI_CMD_LCD_VIDEO, MSI_VIDEO_ENABLE, 1);
    msi_cmd(R_VIDEO_P1, MSI_CMD_LCD_VIDEO, MSI_VIDEO_ENABLE, 1);

#else

    // 启动无屏的scale3
    scale3_msi_no_lcd(S_PREVIEW_SCALE3, 0, FSTYPE_YUV_P0, 320, 180);

#endif

#if TAKEPHOTO_EN

    // 正常拍照和缩略图
    extern uint8_t get_vpp_w_h(uint16_t *w, uint16_t *h);
    extern void    takephoto_with_thumb_init(const char *thumb_msi_name);
    uint16_t       camera_w, camera_h;
    get_vpp_w_h(&camera_w, &camera_h);
    common_takephoto_normal_init(R_THUMB);

    // 使用 usb 的拍照缩略图接口
    extern void ahd_takephoto_with_thumb_init(const char *source_msi_name, const char *photo_msi_name, const char *thumb_msi_name);
    ahd_takephoto_with_thumb_init(SR_VIDEO_AHD, R_JPG_PHOTO_AHD, R_THUMB_AHD);

#endif

#if JPG_EN == 1

    auto_jpg_msi_init(AUTO_JPG, JPGID0, VPP_DATA0);

#endif

    // mp4录卡缩略图通道注册
    struct record_thumb mp4_cfg = {0};
    mp4_cfg.msi_name   = SR_MP4_THUMB;
    mp4_cfg.input_name = S_PREVIEW_SCALE3;
    mp4_cfg.in_type    = F_YUV;
    mp4_cfg.srcID      = FRAMEBUFF_SOURCE_CAMERA0;
    mp4_cfg.filter     = FSTYPE_NONE;
    mp4_cfg.in_w       = 320;
    mp4_cfg.in_h       = 180;
    mp4_cfg.out_w      = 320;
    mp4_cfg.out_h      = 180;
    mp4_cfg.which_jpg  = JPGID0;
    mp4_cfg.request_en = 1; // 录像时向scale3发F_YUV_CMD请求一帧320*180
    mp4_cfg.gen420_queue = GEN420_QUEUE_THUMB_JPEG_MP4;
    record_thumb_msi_init(&mp4_cfg);

    // avi录卡缩略图通道注册
    struct record_thumb avi_cfg = {0};
    avi_cfg.msi_name   = SR_AVI_THUMB;
    avi_cfg.input_name = SR_SCALE2_YUV;
    avi_cfg.in_type    = F_YUV;
    avi_cfg.srcID      = FRAMEBUFF_SOURCE_CSC;
    avi_cfg.filter     = FSTYPE_YUV_P1;
    avi_cfg.in_w       = 320;
    avi_cfg.in_h       = 180;
    avi_cfg.out_w      = 320;
    avi_cfg.out_h      = 180;
    avi_cfg.which_jpg  = JPGID1;
    avi_cfg.gen420_queue = GEN420_QUEUE_THUMB_JPEG_AVI;
    record_thumb_msi_init(&avi_cfg);

    struct yuv_to_yuv_route_cfg scale2_avi_cfg = {0};
    scale2_avi_cfg.output_name   = SR_AVI_THUMB;
    scale2_avi_cfg.filter_stype  = FSTYPE_YUV_P1;
    scale2_avi_cfg.filter_src_id = FRAMEBUFF_SOURCE_CSC;
    scale2_avi_cfg.filter_w      = 1280;
    scale2_avi_cfg.filter_h      = 720;
    scale2_avi_cfg.output_w      = 320;
    scale2_avi_cfg.output_h      = 180;
    scale2_avi_cfg.output_stype  = FSTYPE_YUV_P1;
    scale2_avi_cfg.priority      = 1;
    if (scale2_msi)
    {
        int32_t avi_handle = yuv_to_yuv_msi_register(scale2_msi, &scale2_avi_cfg);
        if (avi_handle < 0)
        {
            os_printf("%s avi route register fail\r\n", SR_SCALE2_YUV);
        }
    }
    
    app_user_protocol();
}

static uint8_t app_vcam_en(void)
{
#if VCAM_EN

#ifdef VCAM_33
    pmu_vcam_ldo_en(1, VCAM_VOL_3V30);
#else
    pmu_vcam_ldo_en(1, VCAM_VOL_2V80);
#endif

#endif
    return TRUE;
}

extern void scale2_mutex_init();

static void app_hardware_init(uint8_t vcam)
{
    void eff_stop();
    eff_stop();
    iic_thread_init();
    sensor_info_init();
    scale2_mutex_init();
    scale_mutex_init();

#if KEY_MODULE_EN == 1
    keyWork_init(10);
#endif

#if JPG_EN == 1
    extern int32 jpg_mutex_init();
    extern void  jpg_mem_init(int num);
    jpg_mutex_init();
    jpg_mem_init(32);
#endif

    // 默认打开gen420的模块
    gen420_hardware_msi_init();

#if SDH_EN && FS_EN
   extern bool fatfs_register();
   sd_open();
   fatfs_register();
   file_ota();
#endif

#if MIPI_CSI_EN
    struct mipi_csi_debug mipi_debug;
    os_memset(&mipi_debug, 0, sizeof(struct mipi_csi_debug));
    mipi_debug.debug_enable = 0;
    mipi_debug.debug_io0    = PD_4;
    mipi_debug.debug_io1    = PD_5;
    mipi_debug.debug_io2    = PD_6;
    mipi_debug.debug_io3    = PD_7;
    mipi_debug.debug_io4    = 0xff;
    mipi_debug.debug_io5    = 0xff;
    mipi_debug.debug_type0  = 6;
    mipi_debug.debug_type1  = 7;
    mipi_debug.debug_type2  = 8;
    mipi_debug.debug_type3  = 9;

    mipi_csi_hardware_config(HG_MIPI_CSI_DEVID, 1, CAM_SINGLE_MASTER_MODE, 0, SENSOR_TYPE_MASTER, 24, &mipi_debug);
    mipi_csi_hardware_config(HG_MIPI1_CSI_DEVID, 1, CAM_DUAL_AHD_SINGLE_MODE, 0, SENSOR_TYPE_SLAVE0, 24, &mipi_debug);
#endif

#if ISP_EN
    isp_cfg_dev();
    ircut_init(); 
#endif

#if VPP_EN
    extern uint8_t set_vpp_bu1_shrink(uint16_t w, uint16_t shrink_w);
    extern void    get_vpp_size(uint16_t *dev_type,uint16_t *w,uint16_t *h);
    uint16_t       w = 0, h = 0;
    get_vpp_dev_w_h(NULL,&w,&h);
    os_printf(KERN_INFO "vpp_cfg w:%d h:%d\n", w, h);
    vpp_cfg(w, h, VPP_INPUT_FROM);
#endif

#if DUAL_EN
	extern void dorg_double_sensor(uint32 src0_w,uint32 src0_h,uint32 src1_w,uint32 src1_h,uint32 src0_fmt,uint32 src1_fmt,uint8_t dvp_role, uint8_t csi0_role, uint8_t csi1_role);
    dorg_double_sensor(1280, 720, 0, 0, YUV422, 0, 0, 0, 1);
#endif

#if AUDIO_EN
	reg_auproc_alloc(_os_malloc_psram, _os_zalloc_psram, _os_calloc_psram, _os_realloc_psram, _os_free_psram);
	reg_wsola_alloc(_os_malloc_psram, _os_zalloc_psram, _os_calloc_psram, _os_realloc_psram, _os_free_psram);
	reg_aures_alloc(_os_malloc_psram, _os_zalloc_psram, _os_calloc_psram, _os_realloc_psram, _os_free_psram);
    reg_aucoder_alloc(_os_malloc_psram, _os_zalloc_psram, _os_calloc_psram, _os_realloc_psram, _os_free_psram);
    aucode_mutex_init();
    audio_adc_init(AUSYS_AUAD, 8000, 1, 4, 0);
    audio_dac_init();
#endif

#if LCD_EN
    uint16_t osd_w, osd_h;
    uint16_t screen_w, screen_h;
    uint16_t video_w, video_h;
    uint8_t  rotate, video_rotate;
    lcd_hardware_init(&osd_w, &osd_h, &rotate, &screen_w, &screen_h, &video_w, &video_h, &video_rotate);
    lcd_arg_setting(osd_w, osd_h, rotate, screen_w, screen_h, video_w, video_h, video_rotate);
    lcd_driver_init(R_OSD_ENCODE, R_LCD_OSD, R_VIDEO_P0, R_VIDEO_P1);
#endif
}

static struct os_work app_wk;
static int32 app_loop(struct os_work *work)
{
    os_run_work_delay(work, 1000);
    return 0;
}

/**********************************************************************
 * print_level设置打印的等级,7是将所有打印都打开(调试的时候可以打开)
 * 例子:对应不同等级参考string.h
 *      os_printf(KERN_DEBUG"ABC"); //等级7
 *      os_printf(KERN_EMERG"ABC"); //等级1
 * disable_print_color 是否关闭打印颜色(特定串口工具)
 *******************************************************************/
int sys_app_double_sensor_init(void)
{
    print_level(7);
    disable_print_color(1);
    uint8_t vcam;
    user_heap_init();
    vcam = app_vcam_en();
    pmu_vcam2_ldo_en(1, VCC_LDO_VOL_1V80);
    msi_core_init();
    // 初始化fpv应用用的workqueue,注意这个workqueu是应用,尽量不要执行过长时间
    user_workqueue_init(OS_TASK_PRIORITY_HIGH, NULL, 2048);
    app_hardware_init(vcam);
	extern uint8_t ahd_video_check(void);
    ahd_video_check();
    app_init();
    OS_WORK_INIT(&app_wk, app_loop, 0);
    os_run_work_delay(&app_wk, 1000);
    return 0;
}
