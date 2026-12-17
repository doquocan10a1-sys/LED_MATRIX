#include "Swc_CamMgr.h"
#include "Rte_Swc_CamMgr.h"
#include "App_Cfg.h"
#include <string.h>
#include <math.h>

/* =========================================================================
 * CAMERA TUNING PARAMETERS (Theo New Tài liệu văn bản.txt)
 * ========================================================================= */
#define CAM_ANGLE_OFFSET_DEG    APP_CAM_ANGLE_OFFSET_DEG
#define CAM_ANGLE_SIGN          APP_CAM_ANGLE_SIGN
#define CAM_HFOV_DEG            APP_CAM_HFOV_DEG
#define CAM_IMG_WIDTH_PX        160
#define CAM_AXIS_LIDAR_DEG      APP_CAM_AXIS_LIDAR_DEG
#define CAM_MIN_BLOB_PIXELS     15

#define CAM_LINE_MAX            192U
#define CAM_PREFIX              "CAM_DATA:"
#define CAM_PI_F                3.14159265f

/* =========================================================================
 * PRIVATE STATE
 * ========================================================================= */
static char            g_cam_line[CAM_LINE_MAX];
static uint16_t        g_cam_line_len;
static boolean         g_cam_line_ovf;
static float           g_cam_f_px;
static Rte_CamDataType g_cam_data;

/* =========================================================================
 * PRIVATE HELPERS
 * ========================================================================= */
static boolean Swc_CamMgr_ParseInt(const char **pp, int *out)
{
    const char *p = *pp;
    boolean neg   = FALSE;
    int v         = 0;
    int digits    = 0;

    if (*p == '-')
    {
        neg = TRUE;
        p++;
    }

    while ((*p >= '0') && (*p <= '9'))
    {
        v = (v * 10) + (*p - '0');
        p++;
        digits++;
        if (digits > 5)
        {
            return FALSE;
        }
    }

    if (digits == 0)
    {
        return FALSE;
    }

    *out = (neg == TRUE) ? -v : v;
    *pp  = p;
    return TRUE;
}

static float Swc_CamMgr_XToLidarDeg(int x)
{
    float phi = atanf((float)x / g_cam_f_px) * (180.0f / CAM_PI_F);
    return CAM_AXIS_LIDAR_DEG + (CAM_ANGLE_SIGN * phi) + CAM_ANGLE_OFFSET_DEG;
}

static boolean Swc_CamMgr_ParseLine(const char *s, uint32_t now)
{
    size_t prefixLen = strlen(CAM_PREFIX);
    if (strncmp(s, CAM_PREFIX, prefixLen) != 0)
    {
        return FALSE;
    }
    s += prefixLen;

    int16_t  tx[RTE_CAM_MAX_BLOBS];
    int16_t  ty[RTE_CAM_MAX_BLOBS];
    uint16_t tp[RTE_CAM_MAX_BLOBS];
    int n = 0;

    while (*s != '\0')
    {
        int x, y, px;
        if ((Swc_CamMgr_ParseInt(&s, &x)  == FALSE) || (*s != ',')) { return FALSE; }
        s++;
        if ((Swc_CamMgr_ParseInt(&s, &y)  == FALSE) || (*s != ',')) { return FALSE; }
        s++;
        if ((Swc_CamMgr_ParseInt(&s, &px) == FALSE) || (*s != ';')) { return FALSE; }
        s++;

        if ((x < -CAM_IMG_WIDTH_PX) || (x > CAM_IMG_WIDTH_PX) || (px < 0))
        {
            return FALSE;
        }

        if ((px >= CAM_MIN_BLOB_PIXELS) && (n < (int)RTE_CAM_MAX_BLOBS))
        {
            tx[n] = (int16_t)x;
            ty[n] = (int16_t)y;
            tp[n] = (uint16_t)px;
            n++;
        }
    }

    if (n > 0)
    {
        int i;
        g_cam_data.numBlobs = (uint8_t)n;
        for (i = 0; i < n; i++)
        {
            g_cam_data.x[i]      = tx[i];
            g_cam_data.y[i]      = ty[i];
            g_cam_data.pix[i]    = tp[i];
            g_cam_data.angDeg[i] = Swc_CamMgr_XToLidarDeg((int)tx[i]);
        }
        g_cam_data.hasValidBlobs = TRUE;
        g_cam_data.lastBlobTsMs  = now;
    }

    g_cam_data.lastFrameTsMs = now;
    g_cam_data.totalLines++;
    return TRUE;
}

/* =========================================================================
 * PUBLIC API
 * ========================================================================= */
void Swc_CamMgr_Init(void)
{
    (void)memset(&g_cam_data, 0, sizeof(g_cam_data));
    g_cam_line_len = 0U;
    g_cam_line_ovf = FALSE;
    g_cam_f_px     = ((float)CAM_IMG_WIDTH_PX * 0.5f) / tanf(CAM_HFOV_DEG * 0.5f * (CAM_PI_F / 180.0f));

    Rte_Write_Swc_CamMgr_CamData_Data(&g_cam_data);
}

void Swc_CamMgr_Runnable(void)
{
    uint8_t  b         = 0U;
    uint32_t now       = Rte_Call_Swc_CamMgr_Gpt_GetTimeMs();
    size_t   prefixLen = strlen(CAM_PREFIX);

    while (Rte_Call_Swc_CamMgr_UartRing_PopByte(&b) == TRUE)
    {
        if (b == (uint8_t)'\n')
        {
            if ((g_cam_line_ovf == FALSE) && (g_cam_line_len > 0U))
            {
                g_cam_line[g_cam_line_len] = '\0';
                if (strncmp(g_cam_line, CAM_PREFIX, prefixLen) == 0)
                {
                    if (Swc_CamMgr_ParseLine(g_cam_line, now) == FALSE)
                    {
                        g_cam_data.badLines++;
                    }
                    Rte_Write_Swc_CamMgr_CamData_Data(&g_cam_data);
                }
            }
            g_cam_line_len = 0U;
            g_cam_line_ovf = FALSE;
        }
        else if (b != (uint8_t)'\r')
        {
            if (g_cam_line_len < (CAM_LINE_MAX - 1U))
            {
                g_cam_line[g_cam_line_len++] = (char)b;
            }
            else
            {
                g_cam_line_ovf = TRUE;
            }
        }
    }
}
