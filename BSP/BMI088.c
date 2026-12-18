/* ============================================================================
 * BMI088 驱动核心 —— 平台无关
 *
 * 本文件不包含任何 HAL / CubeMX / MCU 头文件，只通过 bmi088_port.h
 * 声明的三个函数访问硬件：片选、SPI 收发、毫秒延时。
 * 因此只要按新平台实现这三个函数，本文件可原样复制到任意工程使用。
 * ========================================================================== */

#include "BMI088.h"
#include "bmi088_port.h"
#include <stdlib.h>     /* abs() */
#include <math.h>       /* tanf/cosf/atan2f/asinf/sqrtf */


/* ---------------------------------------------------------------------------
 * SPI 寄存器访问协议（BMI088 数据手册 6.1）
 *   - 写：地址最高位为 0，随后 1 字节数据
 *   - 读：地址最高位为 1；加速度计会先回 1 个哑字节，再回有效数据
 *        陀螺仪没有这个哑字节
 *   硬件相关的 CS / SPI 收发一律交给 BMI088_Port_xxx()
 * ------------------------------------------------------------------------- */

/** 全 0xFF 的发送缓冲，用于产生 SPI 时钟（读取数据） */
static const uint8_t bmi088_spi_dummy[16] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

/** 写一个寄存器 */
static void bmi088_spi_write(uint8_t is_acc, uint8_t reg, uint8_t data)
{
    uint8_t tx[2];
    uint8_t rx[2];      /* 接收缓冲必须可写，不能用 const 数组 */

    tx[0] = reg & 0x7F;         /* 最高位 0 表示写 */
    tx[1] = data;
    BMI088_Port_CS(is_acc, 0);  /* 选中 */
    BMI088_Port_SPI_Transfer(tx, rx, 2);
    BMI088_Port_CS(is_acc, 1);  /* 释放 */
}

/** 读一个寄存器（加速度计要跳过哑字节） */
static uint8_t bmi088_spi_read(uint8_t is_acc, uint8_t reg)
{
    uint8_t tx = reg | 0x80;    /* 最高位 1 表示读 */
    uint8_t val = 0;

    BMI088_Port_CS(is_acc, 0);
    BMI088_Port_SPI_Transfer(&tx, &val, 1);
    if (is_acc)
        BMI088_Port_SPI_Transfer(bmi088_spi_dummy, &val, 1);  /* 哑字节 */
    BMI088_Port_SPI_Transfer(bmi088_spi_dummy, &val, 1);      /* 有效数据 */
    BMI088_Port_CS(is_acc, 1);
    return val;
}

/** 连续读 len 个字节（加速度计多读 1 字节并丢掉哑字节） */
static void bmi088_spi_read_continuous(uint8_t is_acc, uint8_t reg, uint8_t len, uint8_t *buf)
{
    uint8_t tx = reg | 0x80;
    uint8_t tmp[16];

    BMI088_Port_CS(is_acc, 0);
    BMI088_Port_SPI_Transfer(&tx, tmp, 1);
    if (is_acc)
    {
        BMI088_Port_SPI_Transfer(bmi088_spi_dummy, tmp, len + 1);
        for (uint8_t i = 0; i < len; i++)
            buf[i] = tmp[i + 1];    /* tmp[0] 是哑字节 */
    }
    else
    {
        BMI088_Port_SPI_Transfer(bmi088_spi_dummy, buf, len);
    }
    BMI088_Port_CS(is_acc, 1);
}

/* 寄存器访问宏：1=加速度计, 0=陀螺仪 */
#define BMI088_ACC_WRITE_REG(reg,data) bmi088_spi_write(1,reg,data)
#define BMI088_ACC_READ_REG(reg)       bmi088_spi_read(1,reg)
#define BMI088_ACC_READ_REG_CONTINUE(reg,len,buf) bmi088_spi_read_continuous(1,reg,len,buf)

#define BMI088_GYRO_WRITE_REG(reg,data) bmi088_spi_write(0,reg,data)
#define BMI088_GYRO_READ_REG(reg)       bmi088_spi_read(0,reg)
#define BMI088_GYRO_READ_REG_CONTINUE(reg,len,buf) bmi088_spi_read_continuous(0,reg,len,buf)


///////////////////////////////////////////////////////////////////////////////
#define BMI088_ACC_CHIP_ID 0x00
#define BMI088_GYRO_CHIP_ID 0x00

#define BMI088_ACC_Z_MSB 0x17
#define BMI088_ACC_Z_LSB 0x16
#define BMI088_ACC_Y_MSB 0x15
#define BMI088_ACC_Y_LSB 0x14
#define BMI088_ACC_X_MSB 0x13
#define BMI088_ACC_X_LSB 0x12
#define BMI088_ACC_CONF 0x40
#define BMI088_ACC_RANGE 0x41
#define BMI088_ACC_PWR_CONF 0x7C
#define BMI088_ACC_PWR_CTRL 0x7D
#define BMI088_ACC_SOFTRESET 0x7E

#define BMI088_GYRO_RANGE 0x0F
#define BMI088_GYRO_BANDWIDTH 0x10
#define BMI088_GYRO_LPM1 0x11
#define BMI088_GYRO_SOFTRESET 0x14
#define BMI088_GYRO_RATE_Z_MSB 0x07
#define BMI088_GYRO_RATE_Z_LSB 0x06
#define BMI088_GYRO_RATE_Y_MSB 0x05
#define BMI088_GYRO_RATE_Y_LSB 0x04
#define BMI088_GYRO_RATE_X_MSB 0x03
#define BMI088_GYRO_RATE_X_LSB 0x02

typedef enum{//加速度计采样率
    ACC_RATE_12_5Hz = 0x05,
    ACC_RATE_25Hz = 0x06,
    ACC_RATE_50Hz = 0x07,
    ACC_RATE_100Hz = 0x08,
    ACC_RATE_200Hz = 0x09,
    ACC_RATE_400Hz = 0x0A,
    ACC_RATE_800Hz = 0x0B,
    ACC_RATE_1600Hz = 0x0C,

    ACC_FILTER_STRONGH = (0x08 << 4),//强滤波
    ACC_FILTER_MEDIUM = (0x09 << 4),//中滤波
    ACC_FILTER_NORMAL = (0x0A << 4),//弱滤波
}BMI088_ACC_CONF_TypeDef;

typedef enum{//加速度计量程
    ACC_RANGE_3G= 0x00,
    ACC_RANGE_6G= 0x01,
    ACC_RANGE_12G= 0x02,
    ACC_RANGE_24G= 0x03,
}BMI088_ACC_RANGE_TypeDef;

typedef enum{//陀螺仪量程
    GYRO_RANGE_2000 = 0x00,
    GYRO_RANGE_1000 = 0x01,
    GYRO_RANGE_500 = 0x02,
    GYRO_RANGE_250 = 0x03,
    GYRO_RANGE_125 = 0x04,
}BMI088_GYRO_RANGE_TypeDef;

typedef enum{//陀螺仪采样率(采样率,带宽)
    GYRO_RATE_2000_532 = 0x00,
    GYRO_RATE_2000_230 = 0x01,
    GYRO_RATE_1000_116 = 0x02,
    GYRO_RATE_400_47 = 0x03,
    GYRO_RATE_200_23 = 0x04,
    GYRO_RATE_100_12 = 0x05,
    GYRO_RATE_200_64 = 0x06,
    GYRO_RATE_100_32 = 0x07,
}BMI088_GYRO_RATE_TypeDef;

typedef struct
{
    BMI088_ACC_CONF_TypeDef acc_rate;    //加速度计采样率
    BMI088_ACC_RANGE_TypeDef acc_range;  //加速度计量程
    BMI088_ACC_CONF_TypeDef acc_filter;  //加速度计滤波

    BMI088_GYRO_RANGE_TypeDef gyro_range;//陀螺仪量程
    BMI088_GYRO_RATE_TypeDef gyro_rate;  //陀螺仪采样率&带宽
}BMI088_Init_Typedef;

///////////////////////////////////////////////////////////////////////////////////
static float bmi088_gyroScale;     // 角速度量程缩放因子 raw -> rad/s
static float bmi088_accelScale;    // 加速度计量程缩放因子 raw -> g
static float bmi088_dt_acc;        // 加速度计采样周期(s) 自动由配置生成
static float bmi088_dt_gyro;       // 陀螺仪采样周期(s) 自动由配置生成

/**
 * @brief 按配置写寄存器：软复位 -> 量程/ODR/滤波 -> 使能传感器
 * @note  量程变化时，本函数会同步计算 raw -> 物理量的缩放系数和采样周期
 */
static void bmi088_register_init(BMI088_Init_Typedef* _this)
{
    float temp_acc_scale;
    float temp_gyro_scale;
		BMI088_Port_DelayMs(100);
	
	    //加速度计复位:复位后至少延时1ms
    BMI088_ACC_WRITE_REG(BMI088_ACC_SOFTRESET,0xB6);
    BMI088_Port_DelayMs(50);

    //陀螺仪复位:复位后至少延时30ms
    BMI088_GYRO_WRITE_REG(BMI088_GYRO_SOFTRESET,0xB6);
    BMI088_Port_DelayMs(50);
	
    switch (_this->acc_rate)
    {
        case ACC_RATE_12_5Hz:  bmi088_dt_acc = 1.0f / 12.5f;   break;
        case ACC_RATE_25Hz:    bmi088_dt_acc = 1.0f / 25.0f;    break;
        case ACC_RATE_50Hz:    bmi088_dt_acc = 1.0f / 50.0f;    break;
        case ACC_RATE_100Hz:   bmi088_dt_acc = 1.0f / 100.0f;   break;
        case ACC_RATE_200Hz:   bmi088_dt_acc = 1.0f / 200.0f;   break;
        case ACC_RATE_400Hz:   bmi088_dt_acc = 1.0f / 400.0f;   break;
        case ACC_RATE_800Hz:   bmi088_dt_acc = 1.0f / 800.0f;   break;
        case ACC_RATE_1600Hz:  bmi088_dt_acc = 1.0f / 1600.0f;  break;
        default: bmi088_dt_acc = 0.01f; //默认100Hz
    }

    switch (_this->gyro_rate)
    {
        case GYRO_RATE_2000_532:
        case GYRO_RATE_2000_230:
            bmi088_dt_gyro = 1.0f / 2000.0f; break;
        case GYRO_RATE_1000_116:
            bmi088_dt_gyro = 1.0f / 1000.0f; break;
        case GYRO_RATE_400_47:
            bmi088_dt_gyro = 1.0f / 400.0f; break;
        case GYRO_RATE_200_23:
        case GYRO_RATE_200_64:
            bmi088_dt_gyro = 1.0f / 200.0f; break;
        case GYRO_RATE_100_12:
        case GYRO_RATE_100_32:
            bmi088_dt_gyro = 1.0f / 100.0f; break;
        default: bmi088_dt_gyro = 0.005f; //默认200Hz
    }

    /* BMI088 数据手册 Table 4: 灵敏度为 10920/5460/2730/1365 LSB/g
     * 原参考驱动写的是 4096/2048/1024/512, 差 2.67 倍,
     * 会把 1g 误算成 2.67g, 导致 Mahony 的重力门控永远不通过 */
    switch (_this->acc_range)
    {
        case ACC_RANGE_3G:
            temp_acc_scale = 10920.0f;
            break;
        case ACC_RANGE_6G:
            temp_acc_scale = 5460.0f;
            break;
        case ACC_RANGE_12G:
            temp_acc_scale = 2730.0f;
            break;
        case ACC_RANGE_24G:
            temp_acc_scale = 1365.0f;
            break;
        default:
            temp_acc_scale = 2730.0f;
            break;
    }

    /* BMI088 数据手册 Table 5: 262.144/131.072/65.536/32.768/16.384 LSB/(deg/s) */
    switch (_this->gyro_range)
    {
        case GYRO_RANGE_125:
            temp_gyro_scale = 262.144f;
            break;
        case GYRO_RANGE_250:
            temp_gyro_scale = 131.072f;
            break;
        case GYRO_RANGE_500:
            temp_gyro_scale = 65.536f;
            break;
        case GYRO_RANGE_1000:
            temp_gyro_scale = 32.768f;
            break;
        case GYRO_RANGE_2000:
            temp_gyro_scale = 16.384f;
            break;
        default:
            temp_gyro_scale = 16.384f;
            break;
    }
    bmi088_accelScale = 1.0f / temp_acc_scale;
    bmi088_gyroScale  = 0.0174533f / temp_gyro_scale; // deg -> rad

    //加速度计
    BMI088_ACC_WRITE_REG(BMI088_ACC_SOFTRESET,0xB6);
    BMI088_Port_DelayMs(10);
    BMI088_ACC_WRITE_REG(BMI088_ACC_CONF,_this->acc_rate | _this->acc_filter);
    BMI088_Port_DelayMs(1);
    BMI088_ACC_WRITE_REG(BMI088_ACC_RANGE,_this->acc_range);
    BMI088_Port_DelayMs(1);
    BMI088_ACC_WRITE_REG(BMI088_ACC_PWR_CONF,0x00);
    BMI088_Port_DelayMs(1);
    BMI088_ACC_WRITE_REG(BMI088_ACC_PWR_CTRL,0x04);
    BMI088_Port_DelayMs(50);

    //陀螺仪
    BMI088_GYRO_WRITE_REG(BMI088_GYRO_SOFTRESET,0xB6);
    BMI088_Port_DelayMs(50);
    BMI088_GYRO_WRITE_REG(BMI088_GYRO_RANGE,_this->gyro_range);
    BMI088_Port_DelayMs(1);
    BMI088_GYRO_WRITE_REG(BMI088_GYRO_BANDWIDTH,_this->gyro_rate);
    BMI088_Port_DelayMs(1);
    BMI088_GYRO_WRITE_REG(BMI088_GYRO_LPM1,0x00);
    BMI088_Port_DelayMs(50);
}

/**
 * @brief 初始化：清零结构体 -> 配置芯片 -> 校验 ID
 * @note  当前配置：加速度 12g/200Hz/普通滤波，陀螺 2000dps/200Hz
 *        如需改量程或采样率，修改下面 bmi088_init_struct 的五个字段
 */
int8_t BMI088_init(BMI088* _this)
{    
    _this->q0 = 1.0f;
	_this->q1 = 0.0f;
	_this->q2 = 0.0f;
	_this->q3 = 0.0f;

    // 初始化陀螺仪零偏为0（校准完成后会被覆盖）
    _this->gyro_zero_x = 0;
    _this->gyro_zero_y = 0;
    _this->gyro_zero_z = 0;

    // 初始化欧拉角为0
    _this->yaw   = 0.0f;
    _this->roll  = 0.0f;
    _this->pitch = 0.0f;

    // 初始化三轴速度为0
    _this->vel_x = 0.0f;
    _this->vel_y = 0.0f;
    _this->vel_z = 0.0f;
    /* 两个片选初始置高（硬件 SPI 模式下由 GPIO 手动控制） */
    BMI088_Port_CS(1, 1);   /* 加速度计 CS 拉高 */
    BMI088_Port_CS(0, 1);   /* 陀螺仪 CS 拉高 */

    BMI088_Init_Typedef bmi088_init_struct;
    /* 加速度计 ODR 设为 200Hz，和 TIM3 的 200Hz 调用周期一致 */
    bmi088_init_struct.acc_rate    = ACC_RATE_200Hz;
    bmi088_init_struct.acc_range   = ACC_RANGE_12G;
    bmi088_init_struct.acc_filter  = ACC_FILTER_NORMAL;
    bmi088_init_struct.gyro_range  = GYRO_RANGE_2000;
    bmi088_init_struct.gyro_rate   = GYRO_RATE_200_23;
    bmi088_register_init(&bmi088_init_struct);

    //ID校验
    uint8_t acc_id  = BMI088_get_acc_id();
    uint8_t gyro_id = BMI088_get_gyro_id();
    if(acc_id != 0x1e || gyro_id != 0x0F)
        return -1;
    return 0;
}

/**
 * @brief 读原始数据：加速度/角速度均按小端合成 int16，角速度减去零偏
 */
void BMI088_Get_raw_data(BMI088* _this)
{
    uint8_t dat[6];

    BMI088_ACC_READ_REG_CONTINUE(BMI088_ACC_X_LSB, 6, dat);
    _this->acc_x = (int16_t)(((uint16_t)dat[1] << 8 | dat[0]));
    _this->acc_y = (int16_t)(((uint16_t)dat[3] << 8 | dat[2]));
    _this->acc_z = (int16_t)(((uint16_t)dat[5] << 8 | dat[4]));

    BMI088_GYRO_READ_REG_CONTINUE(BMI088_GYRO_RATE_X_LSB, 6, dat);
    _this->gyro_x = (int16_t)((uint16_t)dat[1] << 8 | dat[0]);
    _this->gyro_y = (int16_t)((uint16_t)dat[3] << 8 | dat[2]);
    _this->gyro_z = (int16_t)((uint16_t)dat[5] << 8 | dat[4]);
	
		_this->gyro_x -= _this->gyro_zero_x;
		_this->gyro_y -= _this->gyro_zero_y;
		_this->gyro_z -= _this->gyro_zero_z;
}

#define bmi088_INTEGRAL_LIMIT  0.5f
#define bmi088_ACC_GATE_LOW    0.81f    // 加速度模长平方下限(≈0.9g)，低于此视为失重/加减速
#define bmi088_ACC_GATE_HIGH   1.21f    // 加速度模长平方上限(≈1.1g)，高于此视为大过载/震动
#define bmi088_INTEGRAL_DECAY  0.9f     // 运动期间积分项每采样衰减系数
// 快速平方根倒数算法
static inline float invSqrt(float x) {
    union {
        float f;
        uint32_t u;
    } conv;
    float halfx = 0.5f * x;
    float y = x;

    conv.f = y;
    conv.u = 0x5f3759dfU - (conv.u >> 1);
    y = conv.f;
    y = y * (1.5f - (halfx * y * y));  // 一次牛顿迭代
    return y;
}
static float constrain(float value, float min_val, float max_val) {
    if (value < min_val) return min_val;
    else if (value > max_val) return max_val;
    else return value;
}

/**
 * @brief Mahony 互补滤波：陀螺积分做主体，加速度计重力方向做 PI 修正
 *
 * 流程：读数据 -> 重力门控 -> 叉乘误差 -> PI 修正角速度 ->
 *       四元数积分+归一化 -> 转欧拉角 -> yaw 解卷绕
 * @note  加速度模长不在 0.9~1.1g 时只用陀螺仪（避免运动加速度污染姿态）
 */
void BMI088_Get_Angle_Plus(BMI088* _this)
{
    static float Kp, Ki;
    static float integralX = 0.0f, integralY = 0.0f, integralZ = 0.0f;
    static float unwrapped_yaw = 0.0f;
    static float last_yaw = 0.0f;
    static uint8_t first_run   = 1;
    static uint16_t startup_cnt = 0;   // 开机快速收敛计数器

    BMI088_Get_raw_data(_this);

    float new_ax = (float)_this->acc_x * bmi088_accelScale;
    float new_ay = (float)_this->acc_y * bmi088_accelScale;
    float new_az = (float)_this->acc_z * bmi088_accelScale;
    float new_gx = (float)_this->gyro_x * bmi088_gyroScale;
    float new_gy = (float)_this->gyro_y * bmi088_gyroScale;
    float new_gz = (float)_this->gyro_z * bmi088_gyroScale;

    static float ax_buf = 0, ay_buf = 0, az_buf = 0;

    ax_buf = new_ax;
    ay_buf = new_ay;
    az_buf = new_az;

    float accMag = ax_buf * ax_buf + ay_buf * ay_buf + az_buf * az_buf;

    // 开机前200次：大Kp更相信加速度计，姿态快速收敛到重力方向
    if(startup_cnt < 200){
        Kp = 8.0f;
        Ki = 0.005f;
        startup_cnt++;
    }else{
        Kp = 1.2f;
        Ki = 0.04f;
    }

    //仅当加速度模长接近1g(静止/匀速)时信任加速度计，计算重力误差、积分校正
    if (accMag > bmi088_ACC_GATE_LOW && accMag < bmi088_ACC_GATE_HIGH)
    {
        float recipNorm = invSqrt(accMag);
        float ax_norm = ax_buf * recipNorm;
        float ay_norm = ay_buf * recipNorm;
        float az_norm = az_buf * recipNorm;

        float vx = 2.0f * (_this->q1 * _this->q3 - _this->q0 * _this->q2);
        float vy = 2.0f * (_this->q0 * _this->q1 + _this->q2 * _this->q3);
        float vz = _this->q0 * _this->q0 - _this->q1 * _this->q1 - _this->q2 * _this->q2 + _this->q3 * _this->q3;

        float ex = ay_norm * vz - az_norm * vy;
        float ey = az_norm * vx - ax_norm * vz;
        float ez = ax_norm * vy - ay_norm * vx;

        if (Ki > 0.0f)
        {
            integralX += ex * bmi088_dt_acc;
            integralY += ey * bmi088_dt_acc;
            integralZ += ez * bmi088_dt_acc;

            integralX = constrain(integralX, -bmi088_INTEGRAL_LIMIT, bmi088_INTEGRAL_LIMIT);
            integralY = constrain(integralY, -bmi088_INTEGRAL_LIMIT, bmi088_INTEGRAL_LIMIT);
            integralZ = constrain(integralZ, -bmi088_INTEGRAL_LIMIT, bmi088_INTEGRAL_LIMIT);
        }

        new_gx += Kp * ex;
        new_gy += Kp * ey;
        new_gz += Kp * ez;
    }
    else
    {
        // 运动/失重期间衰减积分项，避免污染零偏估计
        integralX *= bmi088_INTEGRAL_DECAY;
        integralY *= bmi088_INTEGRAL_DECAY;
        integralZ *= bmi088_INTEGRAL_DECAY;
    }

    new_gx += Ki * integralX;
    new_gy += Ki * integralY;
    new_gz += Ki * integralZ;

    //四元数微分使用陀螺仪采样间隔 dt_gyro
    float qDot0 = 0.5f * (-_this->q1 * new_gx - _this->q2 * new_gy - _this->q3 * new_gz);
    float qDot1 = 0.5f * (_this->q0 * new_gx + _this->q2 * new_gz - _this->q3 * new_gy);
    float qDot2 = 0.5f * (_this->q0 * new_gy - _this->q1 * new_gz + _this->q3 * new_gx);
    float qDot3 = 0.5f * (_this->q0 * new_gz + _this->q1 * new_gy - _this->q2 * new_gx);

    _this->q0 += qDot0 * bmi088_dt_gyro;
    _this->q1 += qDot1 * bmi088_dt_gyro;
    _this->q2 += qDot2 * bmi088_dt_gyro;
    _this->q3 += qDot3 * bmi088_dt_gyro;

    float norm = invSqrt(_this->q0 * _this->q0 + _this->q1 * _this->q1 + _this->q2 * _this->q2 + _this->q3 * _this->q3);
    _this->q0 *= norm;
    _this->q1 *= norm;
    _this->q2 *= norm;
    _this->q3 *= norm;

    //四元数转欧拉角(deg)
    _this->roll  = atan2f(2.0f * (_this->q0 * _this->q1 + _this->q2 * _this->q3),
                          1.0f - 2.0f * (_this->q1 * _this->q1 + _this->q2 * _this->q2)) * 57.29578f;

    _this->pitch = asinf(2.0f * (_this->q0 * _this->q2 - _this->q3 * _this->q1)) * 57.29578f;

    float current_yaw = atan2f(2.0f * (_this->q0 * _this->q3 + _this->q1 * _this->q2),
                               1.0f - 2.0f * (_this->q2 * _this->q2 + _this->q3 * _this->q3)) * 57.29578f;

    //yaw解卷绕
    if (first_run)
    {
        unwrapped_yaw = current_yaw;
        last_yaw = current_yaw;
        first_run = 0;
    }
    else
    {
        float diff = current_yaw - last_yaw;
        if (diff > 180.0f) diff -= 360.0f;
        else if (diff < -180.0f) diff += 360.0f;
        unwrapped_yaw += diff;
        last_yaw = current_yaw;
    }
    _this->yaw = unwrapped_yaw;
}


/** @brief 保留接口：SPI 模式下没有 I2C 地址，空实现 */
void BMI088_Scan_Add(void)
{
}

/** @brief 让加速度计进入低功耗模式 */
void bmi088_suspend(void)
{
    BMI088_ACC_WRITE_REG(BMI088_ACC_PWR_CONF, 0x03);
}

/** @brief 读加速度计 ID，正常应为 0x1E */
uint8_t BMI088_get_acc_id(void)
{
    return BMI088_ACC_READ_REG(BMI088_ACC_CHIP_ID);
}

/** @brief 读陀螺仪 ID，正常应为 0x0F */
uint8_t BMI088_get_gyro_id(void)
{
    return BMI088_GYRO_READ_REG(BMI088_GYRO_CHIP_ID);
}

/**
 * @brief 陀螺零偏迭代校准
 * @param sample_count : 每批采样点数（以固定周期调用）
 * @retval 0=校准完成, 1=校准中
 * @note  每累计 sample_count 个点，把残差均值并入零偏，直到残差 <= 2 LSB
 *        校准期间必须保持传感器静止，否则会把运动写进零偏
 */
#define BMI088_CALIBRATION_LEVEL 2   // 校准完成阈值(补偿后残差LSB)，残差小于该值即校准成功
uint8_t BMI088_calibration(BMI088* _this,uint16_t sample_count){
    static uint16_t i = 0;
    static int32_t  gx_sum=0, gy_sum=0, gz_sum = 0;

    BMI088_Get_raw_data(_this);   // 内部已 gyro -= gyro_zero, 读到的是补偿后残差

    gx_sum += _this->gyro_x;
    gy_sum += _this->gyro_y;
    gz_sum += _this->gyro_z;
    i++;

    if(i >= sample_count){
        i = 0;
        int16_t gx_ave = (int16_t)(gx_sum / sample_count);   // 本批补偿后残差均值
        int16_t gy_ave = (int16_t)(gy_sum / sample_count);
        int16_t gz_ave = (int16_t)(gz_sum / sample_count);
        gx_sum = 0;
        gy_sum = 0;
        gz_sum = 0;

        // 迭代补偿: 把本批残差并入零偏(即"应用零偏后再测")
        _this->gyro_zero_x += gx_ave;
        _this->gyro_zero_y += gy_ave;
        _this->gyro_zero_z += gz_ave;

        // 残差已收敛到阈值内 -> 校准成功; 否则继续卡死下一批, 直到补偿到位
        if(abs(gx_ave) <= BMI088_CALIBRATION_LEVEL &&
           abs(gy_ave) <= BMI088_CALIBRATION_LEVEL &&
           abs(gz_ave) <= BMI088_CALIBRATION_LEVEL){
            return 0;
        }
    }
    return 1;
}

