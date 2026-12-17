#ifndef RTE_TYPE_H
#define RTE_TYPE_H

#include "Std_Types.h"
#include "IoHwAb.h"

/* 1. Chế độ đèn hệ thống */
typedef IoHwAb_LightModeType Rte_LightModeType;

/* 2. Dữ liệu cụm vật thể từ LiDAR (Swc_LidarMgr -> Swc_AdbFusion) */
#define RTE_MAX_LIDAR_OBJECTS       4U
#define RTE_LIDAR_ZONE_MIN_DEG      110
#define RTE_LIDAR_ZONE_MAX_DEG      250
#define RTE_LIDAR_ZONE_BINS         (RTE_LIDAR_ZONE_MAX_DEG - RTE_LIDAR_ZONE_MIN_DEG + 1)

typedef enum
{
    RTE_CLS_LIDAR_ONLY = 0U,
    RTE_CLS_MATCH      = 1U
} Rte_ObjectClassType;

typedef struct
{
    uint16_t a0;
    uint16_t a1;
    uint16_t d0;
    uint16_t d1;
    uint16_t d_avg;
    uint8_t  n;
    uint16_t width_mm;
    uint8_t  cls;
    int16_t  dA10;
} Rte_LidarClusterType;

typedef struct
{
    uint8_t              numClusters;
    Rte_LidarClusterType clusters[RTE_MAX_LIDAR_OBJECTS];
    uint16_t             rays[RTE_LIDAR_ZONE_BINS];
    uint32_t             sweepCount;
    uint32_t             sweepsPerSec;
    uint32_t             pktOk;
    uint32_t             badSync;
    uint32_t             crcBad;
    uint32_t             rpm;
} Rte_LidarSweepDataType;

/* 3. Dữ liệu nguồn sáng từ ESP32-CAM (Swc_CamMgr -> Swc_AdbFusion) */
#define RTE_CAM_MAX_BLOBS           10U

typedef struct
{
    boolean  hasValidBlobs;
    uint8_t  numBlobs;
    int16_t  x[RTE_CAM_MAX_BLOBS];
    int16_t  y[RTE_CAM_MAX_BLOBS];
    uint16_t pix[RTE_CAM_MAX_BLOBS];
    float    angDeg[RTE_CAM_MAX_BLOBS];
    uint32_t lastBlobTsMs;
    uint32_t lastFrameTsMs;
    uint32_t totalLines;
    uint32_t badLines;
} Rte_CamDataType;

#endif /* RTE_TYPE_H */
