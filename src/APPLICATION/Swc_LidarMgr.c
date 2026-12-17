#include "Swc_LidarMgr.h"
#include "Rte_Swc_LidarMgr.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

/* =========================================================================
 * LIDAR TUNING & PROTOCOL PARAMETERS (Theo New Tài liệu văn bản.txt)
 * ========================================================================= */
#define LIDAR_MIN_DISTANCE_MM       50U
#define LIDAR_MAX_DISTANCE_MM       1000U

#define LIDAR_MIN_POINTS_PER_CLU    3
#define LIDAR_JUMP_THRESHOLD_MM     10
#define LIDAR_MAX_GAP_RAYS          2
#define LIDAR_MIN_OBJ_WIDTH_MM      20.0f
#define LIDAR_MAX_OBJ_WIDTH_MM      350.0f
#define LIDAR_MAX_ANGLE_SPAN_DEG    80

#define LIDAR_REJECT_WEAK_SIGNAL    1
#define LIDAR_CRC_ENFORCE           0
#define LIDAR_RAW_DUMP              0

#define LIDAR_PKT_LEN               22U
#define LIDAR_IDX_FIRST             0xA0U
#define LIDAR_IDX_LAST              0xF9U

#define LIDAR_RAY_NONE              0xFFFFU
#define LIDAR_RAY_EMPTY             0U
#define LIDAR_PI_F                  3.14159265f

/* =========================================================================
 * PRIVATE STATE
 * ========================================================================= */
static Rte_LidarSweepDataType g_sweep;
static boolean                g_sweep_active;

#if LIDAR_RAW_DUMP
static boolean g_raw_dumped;
static char    g_raw_buf[256];
#endif

/* =========================================================================
 * PRIVATE HELPERS
 * ========================================================================= */
static inline boolean Swc_LidarMgr_IdxOk(uint8_t idx)
{
    return ((idx >= LIDAR_IDX_FIRST) && (idx <= LIDAR_IDX_LAST)) ? TRUE : FALSE;
}

static boolean Swc_LidarMgr_PktCrcOk(const uint8_t *p)
{
    uint32_t chk = 0U;
    int i;
    for (i = 0; i < 10; i++)
    {
        chk = (chk << 1) + (uint32_t)((uint32_t)p[2 * i] | ((uint32_t)p[(2 * i) + 1] << 8));
    }
    chk = (chk & 0x7FFFU) + (chk >> 15);
    chk &= 0x7FFFU;
    uint32_t rx = (uint32_t)((uint32_t)p[20] | ((uint32_t)p[21] << 8));
    return (chk == rx) ? TRUE : FALSE;
}

static void Swc_LidarMgr_FinishCluster(int i0, int i1, uint16_t d0, uint16_t d1, uint32_t sum, int n)
{
    if (n < LIDAR_MIN_POINTS_PER_CLU)                  { return; }
    if (g_sweep.numClusters >= RTE_MAX_LIDAR_OBJECTS)  { return; }
    int span = i1 - i0;
    if (span > LIDAR_MAX_ANGLE_SPAN_DEG)               { return; }

    float th = (float)span * (LIDAR_PI_F / 180.0f);
    float f0 = (float)d0;
    float f1 = (float)d1;
    float w2 = (f0 * f0) + (f1 * f1) - (2.0f * f0 * f1 * cosf(th));
    float w  = (w2 > 0.0f) ? sqrtf(w2) : 0.0f;
    if ((w < LIDAR_MIN_OBJ_WIDTH_MM) || (w > LIDAR_MAX_OBJ_WIDTH_MM))
    {
        return;
    }

    Rte_LidarClusterType *c = &g_sweep.clusters[g_sweep.numClusters++];
    c->a0       = (uint16_t)(RTE_LIDAR_ZONE_MIN_DEG + i0);
    c->a1       = (uint16_t)(RTE_LIDAR_ZONE_MIN_DEG + i1);
    c->d0       = d0;
    c->d1       = d1;
    c->d_avg    = (uint16_t)(sum / (uint32_t)n);
    c->n        = (uint8_t)n;
    c->width_mm = (uint16_t)w;
    c->cls      = (uint8_t)RTE_CLS_LIDAR_ONLY;
    c->dA10     = 0;
}

static void Swc_LidarMgr_SegmentClusters(void)
{
    boolean  in    = FALSE;
    int      start = 0, last = 0, gap = 0, n = 0;
    uint16_t d_first = 0U, d_last = 0U, prev = 0U;
    uint32_t sum   = 0U;
    int      i;

    g_sweep.numClusters = 0U;

    for (i = 0; i < RTE_LIDAR_ZONE_BINS; i++)
    {
        uint16_t d   = g_sweep.rays[i];
        boolean  hit = ((d != LIDAR_RAY_NONE) && (d != LIDAR_RAY_EMPTY)) ? TRUE : FALSE;

        if ((hit == TRUE) && (in == TRUE) && (abs((int)d - (int)prev) >= LIDAR_JUMP_THRESHOLD_MM))
        {
            Swc_LidarMgr_FinishCluster(start, last, d_first, d_last, sum, n);
            in = FALSE;
        }

        if (hit == TRUE)
        {
            if (in == FALSE)
            {
                in      = TRUE;
                start   = i;
                d_first = d;
                sum     = 0U;
                n       = 0;
            }
            last   = i;
            d_last = d;
            prev   = d;
            sum   += d;
            n++;
            gap    = 0;
        }
        else if (in == TRUE)
        {
            gap++;
            if (gap > LIDAR_MAX_GAP_RAYS)
            {
                Swc_LidarMgr_FinishCluster(start, last, d_first, d_last, sum, n);
                in = FALSE;
            }
        }
    }

    if (in == TRUE)
    {
        Swc_LidarMgr_FinishCluster(start, last, d_first, d_last, sum, n);
    }
}

static void Swc_LidarMgr_OnRay(int angle, uint16_t dist, boolean bad)
{
    if ((angle >= RTE_LIDAR_ZONE_MIN_DEG) && (angle <= RTE_LIDAR_ZONE_MAX_DEG))
    {
        if (g_sweep_active == FALSE)
        {
            int i;
            for (i = 0; i < RTE_LIDAR_ZONE_BINS; i++)
            {
                g_sweep.rays[i] = LIDAR_RAY_NONE;
            }
            g_sweep_active = TRUE;
        }

        g_sweep.rays[angle - RTE_LIDAR_ZONE_MIN_DEG] =
            ((bad == FALSE) && (dist >= LIDAR_MIN_DISTANCE_MM) && (dist <= LIDAR_MAX_DISTANCE_MM))
                ? dist
                : LIDAR_RAY_EMPTY;
    }
    else if (g_sweep_active == TRUE)
    {
        g_sweep_active = FALSE;
        g_sweep.sweepCount++;
        Swc_LidarMgr_SegmentClusters();
        Rte_Write_Swc_LidarMgr_SweepData_Data(&g_sweep);
        Rte_Trigger_Swc_LidarMgr_OnSweepCompleted();
    }
}

static void Swc_LidarMgr_ProcessPacket(const uint8_t *p)
{
    int i;
#if LIDAR_REJECT_WEAK_SIGNAL
    const uint8_t flag_mask = 0xC0U;
#else
    const uint8_t flag_mask = 0x80U;
#endif

    g_sweep.rpm = (((uint32_t)p[3] << 8) | (uint32_t)p[2]) >> 6;
    int base    = ((int)p[1] - (int)LIDAR_IDX_FIRST) * 4;

    for (i = 0; i < 4; i++)
    {
        const uint8_t *s = &p[4 + (i * 4)];
        boolean  bad = ((s[1] & flag_mask) != 0U) ? TRUE : FALSE;
        uint16_t d   = (uint16_t)(((uint16_t)(s[1] & 0x3FU) << 8) | (uint16_t)s[0]);
        Swc_LidarMgr_OnRay(base + i, d, bad);
    }
}

/* =========================================================================
 * PUBLIC API
 * ========================================================================= */
void Swc_LidarMgr_Init(void)
{
    (void)memset(&g_sweep, 0, sizeof(g_sweep));
    g_sweep_active = FALSE;
#if LIDAR_RAW_DUMP
    g_raw_dumped = FALSE;
#endif
    Rte_Write_Swc_LidarMgr_SweepData_Data(&g_sweep);
}

void Swc_LidarMgr_Runnable(void)
{
    boolean stat_dirty = FALSE;

#if LIDAR_RAW_DUMP
    if ((g_raw_dumped == FALSE) &&
        (Rte_Call_Swc_LidarMgr_UartRing_GetCount() >= 64U) &&
        (Rte_Call_Swc_LidarMgr_IoHwAb_IsLogTxIdle() == TRUE))
    {
        uint16_t pos = 0U;
        uint16_t i;
        g_raw_dumped = TRUE;
        pos += (uint16_t)snprintf(&g_raw_buf[pos], sizeof(g_raw_buf) - pos, "[RAW] ");
        for (i = 0U; (i < 64U) && (pos < (sizeof(g_raw_buf) - 4U)); i++)
        {
            pos += (uint16_t)snprintf(&g_raw_buf[pos], sizeof(g_raw_buf) - pos,
                                      "%02X ", (unsigned)Rte_Call_Swc_LidarMgr_UartRing_Peek(i));
        }
        pos += (uint16_t)snprintf(&g_raw_buf[pos], sizeof(g_raw_buf) - pos, "\r\n");
        (void)Rte_Call_Swc_LidarMgr_IoHwAb_SendLog(g_raw_buf, pos);
    }
#endif

    while (Rte_Call_Swc_LidarMgr_UartRing_GetCount() >= (uint16_t)(LIDAR_PKT_LEN + 2U))
    {
        if ((Rte_Call_Swc_LidarMgr_UartRing_Peek(0U) == 0xFAU) &&
            (Swc_LidarMgr_IdxOk(Rte_Call_Swc_LidarMgr_UartRing_Peek(1U)) == TRUE) &&
            (Rte_Call_Swc_LidarMgr_UartRing_Peek(LIDAR_PKT_LEN) == 0xFAU) &&
            (Swc_LidarMgr_IdxOk(Rte_Call_Swc_LidarMgr_UartRing_Peek((uint16_t)(LIDAR_PKT_LEN + 1U))) == TRUE))
        {
            uint8_t  pkt[LIDAR_PKT_LEN];
            uint16_t i;
            for (i = 0U; i < LIDAR_PKT_LEN; i++)
            {
                pkt[i] = Rte_Call_Swc_LidarMgr_UartRing_Peek(i);
            }
            Rte_Call_Swc_LidarMgr_UartRing_Consume(LIDAR_PKT_LEN);

            boolean crc_ok = Swc_LidarMgr_PktCrcOk(pkt);
            if (crc_ok == FALSE)
            {
                g_sweep.crcBad++;
            }
#if LIDAR_CRC_ENFORCE
            if (crc_ok == FALSE)
            {
                stat_dirty = TRUE;
                continue;
            }
#endif
            g_sweep.pktOk++;
            stat_dirty = TRUE;
            Swc_LidarMgr_ProcessPacket(pkt);
        }
        else
        {
            Rte_Call_Swc_LidarMgr_UartRing_Consume(1U);
            g_sweep.badSync++;
            stat_dirty = TRUE;
        }
    }

    /* Cap nhat pkt/badsync/crcbad/rpm sang RTE khi ngoai vung quet de [HB] phan anh ngay */
    if ((stat_dirty == TRUE) && (g_sweep_active == FALSE))
    {
        Rte_Write_Swc_LidarMgr_SweepData_Data(&g_sweep);
    }
}
