#include "Swc_AdbFusion.h"
#include "Rte_Swc_AdbFusion.h"
#include "App_Cfg.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

/* =========================================================================
 * OPTICAL TUNING & FUSION PARAMETERS (Theo New Tài liệu văn bản.txt)
 * ========================================================================= */
#define ADB_MIN_DISTANCE_MM         50U
#define ADB_MAX_DISTANCE_MM         1000U

#define ADB_LED_NUM_COLS            6U
#define ADB_LED_NUM_ARCS            4U
#define ADB_LED_BULBS_PER_COL       ADB_LED_NUM_ARCS

#define ADB_ARC_DIST_PER_RAY        1
#define ADB_CELL_MIN_RAYS           2

#define ADB_LED_DIST_HYST_MM        20U
#define ADB_LED_OFF_HOLD_MS         800U
#define ADB_LED_RED_HOLD_MS         400U

#define ADB_RED_SHADOW_BEHIND       1
#define ADB_OFF_SHADOW_BEHIND       1

#define ADB_FUSION_ON_OBJ_MARGIN    2.0f
#define ADB_CAM_BLOB_HOLD_MS        400U

#define ADB_COT_MATRIX_ACTIVE       0
#define ADB_LOG_EVERY_SWEEP         0

#define ADB_RAY_NONE                0xFFFFU
#define ADB_RAY_EMPTY               0U

#define ADB_CELL_BIT(col, bulb)     (1UL << (((uint32_t)(col) * ADB_LED_BULBS_PER_COL) + (uint32_t)(bulb)))

_Static_assert((ADB_LED_NUM_COLS * ADB_LED_BULBS_PER_COL) <= 32U,
               "ADB_LED_NUM_COLS * ADB_LED_BULBS_PER_COL phai <= 32");

/* =========================================================================
 * ARC MAPPING TABLES
 * ========================================================================= */
typedef struct
{
    uint16_t dist_start_mm;
    uint16_t width_mm;
    uint16_t ang_start_deg;
    uint16_t ang_end_deg[ADB_LED_NUM_COLS];
} Adb_ArcCfgType;

static const Adb_ArcCfgType ARC_CFG[ADB_LED_NUM_ARCS] =
{
    /*            gan   rong  goc dau   goc ket thuc: bong1 bong2 bong3 bong4 bong5 bong6 */
    /* Cung 0 */ { 150U, 150U, 130U,    { 145U, 160U, 176U, 200U, 210U, 220U } },
    /* Cung 1 */ { 310U, 140U, 140U,    { 150U, 170U, 180U, 200U, 207U, 220U } },
    /* Cung 2 */ { 500U, 260U, 140U,    { 165U, 170U, 180U, 190U, 195U, 205U } },
    /* Cung 3 */ { 790U, 210U, 120U,    { 172U, 176U, 180U, 184U, 188U, 240U } }
};

static const uint8_t ARC_TO_BULB[ADB_LED_NUM_ARCS] = { 3U, 2U, 1U, 0U };

/* =========================================================================
 * PRIVATE STATE
 * ========================================================================= */
static boolean  g_act_off[ADB_LED_NUM_COLS][ADB_LED_BULBS_PER_COL];
static boolean  g_act_red[ADB_LED_NUM_COLS][ADB_LED_BULBS_PER_COL];
static uint32_t g_ts_off[ADB_LED_NUM_COLS][ADB_LED_BULBS_PER_COL];
static uint32_t g_ts_red[ADB_LED_NUM_COLS][ADB_LED_BULBS_PER_COL];

static uint32_t          g_off_mask;
static uint32_t          g_red_mask;
static uint32_t          g_last_off;
static uint32_t          g_last_red;
static Rte_LightModeType g_last_mode;
static boolean           g_last_valid;

static uint8_t           g_prev_nclu;
static uint32_t          g_last_hb_sweeps;
static uint32_t          g_log_drop;
static uint32_t          g_hb_ms;

static char              g_log[1024];
static uint16_t          g_log_len;

/* Working buffers (tránh cấp phát struct lớn trên stack S32K144) */
static Rte_CamDataType        g_work_cam;
static Rte_LidarSweepDataType g_work_sweep;

/* =========================================================================
 * LOGGING HELPERS
 * ========================================================================= */
static const char *Swc_AdbFusion_ModeName(Rte_LightModeType m)
{
    return (m == IOHWAB_MODE_PHA) ? "PHA" : ((m == IOHWAB_MODE_COT) ? "COT" : "FOG");
}

static boolean Swc_AdbFusion_MatrixActive(Rte_LightModeType m)
{
    return ((m == IOHWAB_MODE_PHA) || ((m == IOHWAB_MODE_COT) && (ADB_COT_MATRIX_ACTIVE != 0))) ? TRUE : FALSE;
}

static void Swc_AdbFusion_LogBegin(void)
{
    g_log_len = 0U;
    g_log[0]  = '\0';
}

static void Swc_AdbFusion_LogAdd(const char *fmt, ...)
{
    int avail = (int)sizeof(g_log) - (int)g_log_len;
    if (avail <= 1) { return; }

    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(&g_log[g_log_len], (size_t)avail, fmt, ap);
    va_end(ap);

    if (n > 0)
    {
        g_log_len += (uint16_t)((n < avail) ? n : (avail - 1));
    }
}

static void Swc_AdbFusion_LogAddF1(float v)
{
    int t = (int)((v * 10.0f) + ((v >= 0.0f) ? 0.5f : -0.5f));
    int a = (t < 0) ? -t : t;
    Swc_AdbFusion_LogAdd("%s%d.%d", (t < 0) ? "-" : "", a / 10, a % 10);
}

static void Swc_AdbFusion_LogSend(void)
{
    if (g_log_len > 0U)
    {
        (void)Rte_Call_Swc_AdbFusion_IoHwAb_SendLog(g_log, g_log_len);
    }
}

static void Swc_AdbFusion_WaitTxIdle(uint32_t timeoutMs)
{
    uint32_t t0 = Rte_Call_Swc_AdbFusion_Gpt_GetTimeMs();
    while ((Rte_Call_Swc_AdbFusion_IoHwAb_IsLogTxIdle() == FALSE) &&
           ((Rte_Call_Swc_AdbFusion_Gpt_GetTimeMs() - t0) < timeoutMs))
    {
        /* Cho co timeout */
    }
}

/* =========================================================================
 * FUSION & ARC MAPPING HELPERS
 * ========================================================================= */
static boolean Swc_AdbFusion_CamBlobsValid(const Rte_CamDataType *cam, uint32_t now)
{
    return ((cam->hasValidBlobs == TRUE) && ((now - cam->lastBlobTsMs) <= ADB_CAM_BLOB_HOLD_MS))
               ? TRUE : FALSE;
}

static inline int Swc_AdbFusion_ArcAngLo(int r, int col)
{
    return (col == 0) ? (int)ARC_CFG[r].ang_start_deg : ((int)ARC_CFG[r].ang_end_deg[col - 1] + 1);
}

static inline int Swc_AdbFusion_ArcAngHi(int r, int col)
{
    return (int)ARC_CFG[r].ang_end_deg[col];
}

static inline uint32_t Swc_AdbFusion_ArcDistEnd(int r)
{
    return (uint32_t)ARC_CFG[r].dist_start_mm + (uint32_t)ARC_CFG[r].width_mm;
}

static inline boolean Swc_AdbFusion_DistInArc(uint16_t d, int r, boolean active)
{
    uint32_t h  = (active == TRUE) ? ADB_LED_DIST_HYST_MM : 0U;
    uint32_t s  = ARC_CFG[r].dist_start_mm;
    uint32_t e  = Swc_AdbFusion_ArcDistEnd(r);
    uint32_t lo = (s > h) ? (s - h) : 0U;
    return (((uint32_t)d >= lo) && ((uint32_t)d < (e + h))) ? TRUE : FALSE;
}

static int Swc_AdbFusion_ArcOfDist(uint16_t d)
{
    int r;
    for (r = 0; r < (int)ADB_LED_NUM_ARCS; r++)
    {
        if (Swc_AdbFusion_DistInArc(d, r, FALSE) == TRUE)
        {
            return r;
        }
    }
    return -1;
}

static int Swc_AdbFusion_ArcCfgCheck(void)
{
    int err = 0;
    int r, c, q;
    for (r = 0; r < (int)ADB_LED_NUM_ARCS; r++)
    {
        const Adb_ArcCfgType *a = &ARC_CFG[r];
        if (a->width_mm == 0U)                                                { err++; }
        if (a->dist_start_mm < ADB_MIN_DISTANCE_MM)                           { err++; }
        if (Swc_AdbFusion_ArcDistEnd(r) > (uint32_t)ADB_MAX_DISTANCE_MM)      { err++; }
        if ((int)a->ang_start_deg < RTE_LIDAR_ZONE_MIN_DEG)                   { err++; }
        if (a->ang_start_deg > a->ang_end_deg[0])                             { err++; }
        for (c = 1; c < (int)ADB_LED_NUM_COLS; c++)
        {
            if (a->ang_end_deg[c] <= a->ang_end_deg[c - 1])                   { err++; }
        }
        if ((int)a->ang_end_deg[ADB_LED_NUM_COLS - 1] > RTE_LIDAR_ZONE_MAX_DEG) { err++; }
        if (ARC_TO_BULB[r] >= ADB_LED_BULBS_PER_COL)                          { err++; }
        for (q = 0; q < r; q++)
        {
            if (ARC_TO_BULB[q] == ARC_TO_BULB[r])                             { err++; }
            if ((a->dist_start_mm < Swc_AdbFusion_ArcDistEnd(q)) &&
                (ARC_CFG[q].dist_start_mm < Swc_AdbFusion_ArcDistEnd(r)))
            {
                err++;
            }
        }
    }
    return err;
}

static void Swc_AdbFusion_Classify(Rte_LidarSweepDataType *s, const Rte_CamDataType *cam, uint32_t now)
{
    uint8_t n_blobs = (Swc_AdbFusion_CamBlobsValid(cam, now) == TRUE) ? cam->numBlobs : 0U;
    boolean hit[RTE_MAX_LIDAR_OBJECTS];
    float   best_abs[RTE_MAX_LIDAR_OBJECTS];
    float   best_dA[RTE_MAX_LIDAR_OBJECTS];
    uint8_t k, b;

    for (k = 0U; k < s->numClusters; k++)
    {
        s->clusters[k].cls  = (uint8_t)RTE_CLS_LIDAR_ONLY;
        s->clusters[k].dA10 = 0;
        hit[k]      = FALSE;
        best_abs[k] = 1.0e9f;
        best_dA[k]  = 0.0f;
    }

    for (b = 0U; b < n_blobs; b++)
    {
        float a       = cam->angDeg[b];
        int   own     = -1;
        float own_gap = 1.0e9f;
        float own_abs = 1.0e9f;

        for (k = 0U; k < s->numClusters; k++)
        {
            float lo  = (float)s->clusters[k].a0;
            float hi  = (float)s->clusters[k].a1;
            float gap = (a < lo) ? (lo - a) : ((a > hi) ? (a - hi) : 0.0f);
            if (gap > ADB_FUSION_ON_OBJ_MARGIN)
            {
                continue;
            }

            float ab = fabsf(a - (0.5f * (lo + hi)));
            if ((gap < own_gap) || ((gap == own_gap) && (ab < own_abs)))
            {
                own     = (int)k;
                own_gap = gap;
                own_abs = ab;
            }
        }

        if (own >= 0)
        {
            float dA = a - (0.5f * ((float)s->clusters[own].a0 + (float)s->clusters[own].a1));
            hit[own] = TRUE;
            if (fabsf(dA) < best_abs[own])
            {
                best_abs[own] = fabsf(dA);
                best_dA[own]  = dA;
            }
        }
    }

    for (k = 0U; k < s->numClusters; k++)
    {
        if (hit[k] == TRUE)
        {
            s->clusters[k].cls  = (uint8_t)RTE_CLS_MATCH;
            s->clusters[k].dA10 = (int16_t)((best_dA[k] * 10.0f) + ((best_dA[k] >= 0.0f) ? 0.5f : -0.5f));
        }
    }
}

static boolean Swc_AdbFusion_CellHit(const Rte_LidarSweepDataType *s,
                                     const Rte_LidarClusterType *c,
                                     int r,
                                     int col,
                                     boolean active)
{
    int a_lo = Swc_AdbFusion_ArcAngLo(r, col);
    int a_hi = Swc_AdbFusion_ArcAngHi(r, col);
    int lo   = ((int)c->a0 > a_lo) ? (int)c->a0 : a_lo;
    int hi   = ((int)c->a1 < a_hi) ? (int)c->a1 : a_hi;
    if (lo > hi)
    {
        return FALSE;
    }

#if ADB_ARC_DIST_PER_RAY
    int need = (hi - lo) + 1;
    int cnt  = 0;
    int ang;
    if (need > ADB_CELL_MIN_RAYS) { need = ADB_CELL_MIN_RAYS; }

    for (ang = lo; ang <= hi; ang++)
    {
        uint16_t d = s->rays[ang - RTE_LIDAR_ZONE_MIN_DEG];
        if ((d != ADB_RAY_NONE) && (d != ADB_RAY_EMPTY) && (Swc_AdbFusion_DistInArc(d, r, active) == TRUE))
        {
            cnt++;
            if (cnt >= need)
            {
                return TRUE;
            }
        }
    }
    return FALSE;
#else
    return Swc_AdbFusion_DistInArc(c->d_avg, r, active);
#endif
}

static void Swc_AdbFusion_LedCompute(const Rte_LidarSweepDataType *s, uint32_t now)
{
    uint32_t offm = 0U, redm = 0U;
    uint32_t shadow_off = 0U, shadow_red = 0U;
    int r, col, q;
    uint8_t k;

    for (r = 0; r < (int)ADB_LED_NUM_ARCS; r++)
    {
        uint8_t bulb = ARC_TO_BULB[r];

        for (col = 0; col < (int)ADB_LED_NUM_COLS; col++)
        {
            boolean was_off = g_act_off[col][bulb];
            boolean was_red = g_act_red[col][bulb];
            boolean t_off   = FALSE;
            boolean t_red   = FALSE;

            for (k = 0U; k < s->numClusters; k++)
            {
                uint8_t cls = s->clusters[k].cls;
                if ((cls == (uint8_t)RTE_CLS_MATCH) && (t_off == FALSE))
                {
                    if (Swc_AdbFusion_CellHit(s, &s->clusters[k], r, col, was_off) == TRUE)
                    {
                        t_off = TRUE;
                    }
                }
                else if ((cls == (uint8_t)RTE_CLS_LIDAR_ONLY) && (t_red == FALSE))
                {
                    if (Swc_AdbFusion_CellHit(s, &s->clusters[k], r, col, was_red) == TRUE)
                    {
                        t_red = TRUE;
                    }
                }
            }

            if (t_off == TRUE)
            {
                g_act_off[col][bulb] = TRUE;
                g_ts_off[col][bulb]  = now;
            }
            else if ((g_act_off[col][bulb] == TRUE) && ((now - g_ts_off[col][bulb]) >= ADB_LED_OFF_HOLD_MS))
            {
                g_act_off[col][bulb] = FALSE;
            }

            if (t_red == TRUE)
            {
                g_act_red[col][bulb] = TRUE;
                g_ts_red[col][bulb]  = now;
            }
            else if ((g_act_red[col][bulb] == TRUE) && ((now - g_ts_red[col][bulb]) >= ADB_LED_RED_HOLD_MS))
            {
                g_act_red[col][bulb] = FALSE;
            }

            uint32_t bit = ADB_CELL_BIT(col, bulb);
            if (g_act_off[col][bulb] == TRUE) { offm |= bit; }
            if (g_act_red[col][bulb] == TRUE) { redm |= bit; }
        }
    }

    for (col = 0; col < (int)ADB_LED_NUM_COLS; col++)
    {
        for (r = 0; r < (int)ADB_LED_NUM_ARCS; r++)
        {
            uint32_t bit   = ADB_CELL_BIT(col, ARC_TO_BULB[r]);
            boolean  d_off = ((offm & bit) != 0U) ? TRUE : FALSE;
            boolean  d_red = ((redm & bit) != 0U) ? TRUE : FALSE;
            if ((d_off == FALSE) && (d_red == FALSE)) { continue; }

            for (q = 0; q < (int)ADB_LED_NUM_ARCS; q++)
            {
                if (ARC_CFG[q].dist_start_mm > ARC_CFG[r].dist_start_mm)
                {
                    uint32_t qbit = ADB_CELL_BIT(col, ARC_TO_BULB[q]);
                    if ((d_off == TRUE) && (ADB_OFF_SHADOW_BEHIND != 0)) { shadow_off |= qbit; }
                    if ((d_red == TRUE) && (ADB_RED_SHADOW_BEHIND != 0)) { shadow_red |= qbit; }
                }
            }
        }
    }

    offm |= shadow_off;
    redm  = (redm | shadow_red) & ~offm;

    g_off_mask = offm;
    g_red_mask = redm;
}

static void Swc_AdbFusion_LedApply(Rte_LightModeType mode)
{
    boolean matrix_on = Swc_AdbFusion_MatrixActive(mode);
    boolean changed   = ((g_last_valid == FALSE) ||
                         (mode != g_last_mode) ||
                         ((matrix_on == TRUE) && ((g_off_mask != g_last_off) || (g_red_mask != g_last_red))))
                            ? TRUE : FALSE;

    g_last_off   = g_off_mask;
    g_last_red   = g_red_mask;
    g_last_mode  = mode;
    g_last_valid = TRUE;

    if (changed == TRUE)
    {
        Rte_Call_Swc_AdbFusion_IoHwAb_UpdateMatrix(mode, matrix_on, g_off_mask, g_red_mask);
    }
}

static void Swc_AdbFusion_LogSweep(const Rte_LidarSweepDataType *s,
                                   const Rte_CamDataType *cam,
                                   Rte_LightModeType mode,
                                   uint32_t now)
{
    boolean lost        = ((s->numClusters == 0U) && (g_prev_nclu > 0U)) ? TRUE : FALSE;
    boolean led_changed = ((g_last_valid == FALSE) ||
                           (g_off_mask != g_last_off) ||
                           (g_red_mask != g_last_red)) ? TRUE : FALSE;
    g_prev_nclu = s->numClusters;

    if ((s->numClusters == 0U) && (lost == FALSE) && (led_changed == FALSE) && (ADB_LOG_EVERY_SWEEP == 0))
    {
        return;
    }
    if (Rte_Call_Swc_AdbFusion_IoHwAb_IsLogTxIdle() == FALSE)
    {
        g_log_drop++;
        return;
    }

    uint8_t k, b;
    int r, col;

    Swc_AdbFusion_LogBegin();
    if (s->numClusters == 0U)
    {
        Swc_AdbFusion_LogAdd("[S%lu] no object\r\n", (unsigned long)s->sweepCount);
    }

    for (k = 0U; k < s->numClusters; k++)
    {
        const Rte_LidarClusterType *c = &s->clusters[k];
        int arc = Swc_AdbFusion_ArcOfDist(c->d_avg);
        Swc_AdbFusion_LogAdd("[S%lu] OBJ%u ang=%u(%u-%u) w=%umm d=%umm arc=",
                             (unsigned long)s->sweepCount, (unsigned)k,
                             (unsigned)((c->a0 + c->a1) / 2U), (unsigned)c->a0, (unsigned)c->a1,
                             (unsigned)c->width_mm, (unsigned)c->d_avg);
        if (arc >= 0) { Swc_AdbFusion_LogAdd("%d", arc); }
        else          { Swc_AdbFusion_LogAdd("--"); }

        Swc_AdbFusion_LogAdd(" cam=");
        if (c->cls == (uint8_t)RTE_CLS_MATCH)
        {
            Swc_AdbFusion_LogAdd("MATCH dA=");
            if (c->dA10 >= 0) { Swc_AdbFusion_LogAdd("+"); }
            Swc_AdbFusion_LogAddF1((float)c->dA10 / 10.0f);
        }
        else
        {
            Swc_AdbFusion_LogAdd("NONE->RED");
        }
        Swc_AdbFusion_LogAdd("\r\n");
    }

    if (cam->totalLines == 0U)
    {
        Swc_AdbFusion_LogAdd("[CAM] no data\r\n");
    }
    else if (Swc_AdbFusion_CamBlobsValid(cam, now) == TRUE)
    {
        Swc_AdbFusion_LogAdd("[CAM] blob age=%lums n=%u",
                             (unsigned long)(now - cam->lastBlobTsMs), (unsigned)cam->numBlobs);
        for (b = 0U; (b < cam->numBlobs) && (b < 4U); b++)
        {
            Swc_AdbFusion_LogAdd(" (x=%d y=%d px=%u ang=",
                                 (int)cam->x[b], (int)cam->y[b], (unsigned)cam->pix[b]);
            Swc_AdbFusion_LogAddF1(cam->angDeg[b]);
            Swc_AdbFusion_LogAdd(")");
        }
        Swc_AdbFusion_LogAdd("\r\n");
    }
    else
    {
        Swc_AdbFusion_LogAdd("[CAM] no blob (last frame %lums ago)\r\n",
                             (unsigned long)(now - cam->lastFrameTsMs));
    }

    Swc_AdbFusion_LogAdd("[G]");
    for (r = 0; r < (int)ADB_LED_NUM_ARCS; r++)
    {
        uint8_t bulb = ARC_TO_BULB[r];
        Swc_AdbFusion_LogAdd(" A%d=", r);
        for (col = 0; col < (int)ADB_LED_NUM_COLS; col++)
        {
            uint32_t bit = ADB_CELL_BIT(col, bulb);
            Swc_AdbFusion_LogAdd("%c",
                                 ((g_off_mask & bit) != 0U) ? '0' :
                                 (((g_red_mask & bit) != 0U) ? 'R' : '1'));
        }
    }
    if (Swc_AdbFusion_MatrixActive(mode) == FALSE)
    {
        Swc_AdbFusion_LogAdd(" (%s: 24 den dang tat)", Swc_AdbFusion_ModeName(mode));
    }
    Swc_AdbFusion_LogAdd("\r\n");
    Swc_AdbFusion_LogSend();
}

/* =========================================================================
 * PUBLIC API
 * ========================================================================= */
void Swc_AdbFusion_Init(void)
{
    uint32_t          now  = Rte_Call_Swc_AdbFusion_Gpt_GetTimeMs();
    Rte_LightModeType mode = Rte_Read_Swc_AdbFusion_LightMode_Mode();
    int r;

    (void)memset(g_act_off,     0, sizeof(g_act_off));
    (void)memset(g_act_red,     0, sizeof(g_act_red));
    (void)memset(g_ts_off,      0, sizeof(g_ts_off));
    (void)memset(g_ts_red,      0, sizeof(g_ts_red));
    (void)memset(&g_work_cam,   0, sizeof(g_work_cam));
    (void)memset(&g_work_sweep, 0, sizeof(g_work_sweep));

    g_off_mask       = 0U;
    g_red_mask       = 0U;
    g_last_off       = 0U;
    g_last_red       = 0U;
    g_last_mode      = IOHWAB_MODE_PHA;
    g_last_valid     = FALSE;
    g_prev_nclu      = 0U;
    g_last_hb_sweeps = 0U;
    g_log_drop       = 0U;

    /* Khoi dong LED o che do mac dinh (PHA: 24 bong trang + 2 bong phu 60%) */
    Swc_AdbFusion_LedCompute(&g_work_sweep, now);
    Swc_AdbFusion_LedApply(mode);

    /* Log khoi dong (chia 2 lan de khong tran g_log) */
    Swc_AdbFusion_LogBegin();
    Swc_AdbFusion_LogAdd("\r\n=== S32K144 LiDAR + CAM fusion + PTD8 LED Matrix Ready ===\r\n");
    Swc_AdbFusion_LogAdd("Scan %d-%d deg, %u-%u mm, hyst=%umm, hold off/red=%u/%ums, dist-mode=%s\r\n",
                         RTE_LIDAR_ZONE_MIN_DEG, RTE_LIDAR_ZONE_MAX_DEG,
                         (unsigned)ADB_MIN_DISTANCE_MM, (unsigned)ADB_MAX_DISTANCE_MM,
                         (unsigned)ADB_LED_DIST_HYST_MM, (unsigned)ADB_LED_OFF_HOLD_MS,
                         (unsigned)ADB_LED_RED_HOLD_MS,
                         ADB_ARC_DIST_PER_RAY ? "per-ray" : "cluster-avg");
    Swc_AdbFusion_LogAdd("Fusion: offset=");
    Swc_AdbFusion_LogAddF1(APP_CAM_ANGLE_OFFSET_DEG);
    Swc_AdbFusion_LogAdd(" on-object margin=");
    Swc_AdbFusion_LogAddF1(ADB_FUSION_ON_OBJ_MARGIN);
    Swc_AdbFusion_LogAdd(" sign=%s hfov=", (APP_CAM_ANGLE_SIGN >= 0.0f) ? "+1" : "-1");
    Swc_AdbFusion_LogAddF1(APP_CAM_HFOV_DEG);
    Swc_AdbFusion_LogAdd(" axis=");
    Swc_AdbFusion_LogAddF1(APP_CAM_AXIS_LIDAR_DEG);
    Swc_AdbFusion_LogAdd(" blobhold=%ums\r\n", (unsigned)ADB_CAM_BLOB_HOLD_MS);
    Swc_AdbFusion_LogAdd("Btn PTC13(PHA<->COT, thoat FOG)=%s, PTC12(FOG)=%s | aux LED %d,%d pha=%d%% cot=%d%% fog=%d,%d,%d | mode=%s\r\n",
                         (APP_BTN_MODE_ACTIVE_LEVEL == STD_HIGH) ? "HIGH" : "LOW",
                         (APP_BTN_FOG_ACTIVE_LEVEL == STD_HIGH) ? "HIGH" : "LOW",
                         APP_AUX_LED_A_IDX, APP_AUX_LED_B_IDX, APP_AUX_PHA_PCT, APP_AUX_COT_PCT,
                         APP_FOG_COLOR_R, APP_FOG_COLOR_G, APP_FOG_COLOR_B, Swc_AdbFusion_ModeName(mode));
    {
        int cfg_err = Swc_AdbFusion_ArcCfgCheck();
        if (cfg_err == 0)
        {
            Swc_AdbFusion_LogAdd("[CFG] arc table OK\r\n");
        }
        else
        {
            Swc_AdbFusion_LogAdd("[CFG] !!! %d loi trong ARC_CFG / ARC_TO_BULB !!!\r\n", cfg_err);
        }
    }
    Swc_AdbFusion_LogSend();
    Swc_AdbFusion_WaitTxIdle(300U);

    Swc_AdbFusion_LogBegin();
    for (r = 0; r < (int)ADB_LED_NUM_ARCS; r++)
    {
        Swc_AdbFusion_LogAdd("A%d bulb=%u d=%u-%umm (w=%umm) ang=%u|%u,%u,%u,%u,%u,%u\r\n",
                             r, (unsigned)ARC_TO_BULB[r],
                             (unsigned)ARC_CFG[r].dist_start_mm,
                             (unsigned)Swc_AdbFusion_ArcDistEnd(r),
                             (unsigned)ARC_CFG[r].width_mm,
                             (unsigned)ARC_CFG[r].ang_start_deg,
                             (unsigned)ARC_CFG[r].ang_end_deg[0], (unsigned)ARC_CFG[r].ang_end_deg[1],
                             (unsigned)ARC_CFG[r].ang_end_deg[2], (unsigned)ARC_CFG[r].ang_end_deg[3],
                             (unsigned)ARC_CFG[r].ang_end_deg[4], (unsigned)ARC_CFG[r].ang_end_deg[5]);
    }
    Swc_AdbFusion_LogSend();
    Swc_AdbFusion_WaitTxIdle(300U);

    g_hb_ms = Rte_Call_Swc_AdbFusion_Gpt_GetTimeMs();
}

void Swc_AdbFusion_OnSweepCompletedRunnable(void)
{
    uint32_t          now  = Rte_Call_Swc_AdbFusion_Gpt_GetTimeMs();
    Rte_LightModeType mode = Rte_Read_Swc_AdbFusion_LightMode_Mode();

    Rte_Read_Swc_AdbFusion_CamData_Data(&g_work_cam);
    Rte_Read_Swc_AdbFusion_SweepData_Data(&g_work_sweep);

    Swc_AdbFusion_Classify(&g_work_sweep, &g_work_cam, now);
    Swc_AdbFusion_LedCompute(&g_work_sweep, now);
    Swc_AdbFusion_LogSweep(&g_work_sweep, &g_work_cam, mode, now); /* TRUOC led_apply() */
    Swc_AdbFusion_LedApply(mode);
}

void Swc_AdbFusion_OnModeChangedRunnable(void)
{
    Rte_LightModeType mode = Rte_Read_Swc_AdbFusion_LightMode_Mode();
    Swc_AdbFusion_LedApply(mode);
}

void Swc_AdbFusion_HeartbeatRunnable(void)
{
    uint32_t now = Rte_Call_Swc_AdbFusion_Gpt_GetTimeMs();

    /* TX ban thi KHONG cap nhat g_hb_ms -> thu lai o vong sau */
    if (((now - g_hb_ms) < 1000U) || (Rte_Call_Swc_AdbFusion_IoHwAb_IsLogTxIdle() == FALSE))
    {
        return;
    }
    g_hb_ms = now;

    Rte_LightModeType mode    = Rte_Read_Swc_AdbFusion_LightMode_Mode();
    uint32_t          rx_ovf  = Rte_Call_Swc_AdbFusion_UartRing_GetLidarOvf();
    uint32_t          cam_ovf = Rte_Call_Swc_AdbFusion_UartRing_GetCamOvf();

    Rte_Read_Swc_AdbFusion_CamData_Data(&g_work_cam);
    Rte_Read_Swc_AdbFusion_SweepData_Data(&g_work_sweep);

    uint32_t sweeps_sec = g_work_sweep.sweepCount - g_last_hb_sweeps;
    g_last_hb_sweeps = g_work_sweep.sweepCount;
    uint32_t cam_age = (g_work_cam.totalLines > 0U) ? (now - g_work_cam.lastFrameTsMs) : 99999U;

    Swc_AdbFusion_LogBegin();
    Swc_AdbFusion_LogAdd("[HB] mode=%s sweep/s=%lu pkt=%lu badsync=%lu crcbad=%lu rpm=%lu rxovf=%lu rxerr=%lu logdrop=%lu"
                         " | cam=%lu cambad=%lu camerr=%lu camovf=%lu camage=%lums\r\n",
                         Swc_AdbFusion_ModeName(mode),
                         (unsigned long)sweeps_sec,
                         (unsigned long)g_work_sweep.pktOk,
                         (unsigned long)g_work_sweep.badSync,
                         (unsigned long)g_work_sweep.crcBad,
                         (unsigned long)g_work_sweep.rpm,
                         (unsigned long)rx_ovf,
                         (unsigned long)Rte_Call_Swc_AdbFusion_UartRing_GetLidarErr(),
                         (unsigned long)g_log_drop,
                         (unsigned long)g_work_cam.totalLines,
                         (unsigned long)g_work_cam.badLines,
                         (unsigned long)Rte_Call_Swc_AdbFusion_UartRing_GetCamErr(),
                         (unsigned long)cam_ovf,
                         (unsigned long)cam_age);
    Swc_AdbFusion_LogSend();
}
