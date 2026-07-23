#include "qmc5883p.h"


//移植项

#include "stm32f10x.h"
#include "delay.h"

#define SCL_GPIO    GPIOB
#define SCL_PIN     GPIO_Pin_11
#define SCL_CLK     RCC_APB2Periph_GPIOB
#define SDA_GPIO    GPIOB
#define SDA_PIN     GPIO_Pin_10
#define SDA_CLK     RCC_APB2Periph_GPIOB

#define SCL_WR(x) GPIO_WriteBit(SCL_GPIO,SCL_PIN,(BitAction)x)
#define SDA_WR(x) GPIO_WriteBit(SDA_GPIO,SDA_PIN,(BitAction)x)
#define SDA_RD() GPIO_ReadInputDataBit(SDA_GPIO,SDA_PIN)

#define DELAY_5US() delay_us(5);



/**
 * @brief I2C引脚初始化
 * @param None
 * @retval None
 */
static void IIC_Init(void)
{
    GPIO_InitTypeDef scl_cfg = {
        .GPIO_Pin = SCL_PIN,
        .GPIO_Mode = GPIO_Mode_Out_PP,
        .GPIO_Speed = GPIO_Speed_50MHz
    };
    GPIO_InitTypeDef sda_cfg = {
        .GPIO_Pin = SDA_PIN,
        .GPIO_Mode = GPIO_Mode_Out_PP,
        .GPIO_Speed = GPIO_Speed_50MHz
    };

    RCC_APB2PeriphClockCmd(SCL_CLK, ENABLE);
    GPIO_Init(SCL_GPIO, &scl_cfg);

    RCC_APB2PeriphClockCmd(SDA_CLK, ENABLE);
    GPIO_Init(SDA_GPIO, &sda_cfg);
	
	SCL_WR(1);
	SDA_WR(1);
}


/**
 * @brief SDA设置输出模式
 * @param None
 * @retval None
 */
static void SDA_OUT()	
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	
	GPIO_InitStructure.GPIO_Pin=SDA_PIN;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	//推挽输出
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_Out_PP;	
	GPIO_Init(SDA_GPIO,&GPIO_InitStructure);
}


/**
 * @brief SDA设置输入模式
 * @param None
 * @retval None
 */
static void SDA_IN(void)	
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	
	GPIO_InitStructure.GPIO_Pin=SDA_PIN;
	//上拉输入
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPU;	
	GPIO_Init(SDA_GPIO,&GPIO_InitStructure);
}


/**
 * @brief IIC起始信号
 * @param None
 * @retval None
 */
static void IIC_Start(void)	
{
	//sda线输出
	SDA_OUT();     
	SDA_WR(1);	  	  
	SCL_WR(1);
	//要求时间>4.7us
	DELAY_5US();	
 	SDA_WR(0);	
	//要求时间>4us
	DELAY_5US();	
	//钳住I2C总线，准备发送或接收数据
	SCL_WR(0); 
}



/**
 * @brief IIC停止信号
 * @param None
 * @retval None
 */
static void IIC_Stop(void)	
{
	//sda线输出
	SDA_OUT();
	SCL_WR(0);
	SDA_WR(0);
 	SCL_WR(1); 
	//要求时间>4us
	DELAY_5US(); 	
	//发送I2C总线结束信号
	SDA_WR(1);
	//要求时间>4us		
	DELAY_5US();						   	
}



/**
 * @brief 等待应答信号
 * @param None
 * @retval 返回0成功,1失败
 */
static uint8_t IIC_Wait_Ack(void)
{
	uint8_t tempTime=0;
	
	SDA_WR(1);
	delay_us(1);
	//SDA设置为输入  
	SDA_IN();      	   
	SCL_WR(1);
	delay_us(1);
	//等待应答	 
	while(SDA_RD())	
	{
		tempTime++;
		//等待应答的最大时间 超过则失败
		if(tempTime>250)	
		{
			IIC_Stop();
			return 1;
		}
	}
	//时钟输出0 	 
	SCL_WR(0);  
	return 0;  
} 



/**
 * @brief IIC产生应答
 * @param None
 * @retval None
 */
static void IIC_Ack(void)	
{
	SCL_WR(0);
	SDA_OUT();
	SDA_WR(0);
	delay_us(2);
	SCL_WR(1);
	//要求>4us
	DELAY_5US();	
	SCL_WR(0);
}



/**
 * @brief 产生非应答
 * @param None
 * @retval None
 */
static void IIC_NAck(void)	//产生非应答
{
	SCL_WR(0);
	SDA_OUT();
	SDA_WR(1);
	delay_us(2);
	SCL_WR(1);
	//要求>4us
	DELAY_5US();	
	SCL_WR(0);
}



/**
 * @brief 发送一个字节
 * @param txd 要发送的字节
 * @retval None
 */
static void IIC_Send_Byte(uint8_t txd)	//发送一个字节
{                        
    uint8_t t;   
	SDA_OUT(); 	
	//拉低时钟开始数据传输    
    SCL_WR(0);
    for(t=0;t<8;t++)
    {          
		//从最高位开始发送    
        if((txd&0x80)>0) 
		{
			SDA_WR(1);
		}
		else
		{
			SDA_WR(0);
        }
		txd<<=1; 	 
		//对TEA5767这三个延时都是必须的 
		delay_us(2);   
		SCL_WR(1);
		delay_us(2); 
		SCL_WR(0);	
		delay_us(2);
    }	 
}



/**
 * @brief 读取一个字节
 * @param ack 1发送应答,0发送非应答
 * @retval 读取的字节
 */
static uint8_t IIC_Read_Byte(uint8_t ack)	
{
	uint8_t i,receive=0;
	//SDA设置为输入
	SDA_IN();
    for(i=0;i<8;i++ )
	{
        SCL_WR(0); 
        delay_us(2);
		SCL_WR(1);
        receive<<=1;
        if(SDA_RD())receive++;   
		delay_us(1); 
    }					 
    if(!ack)
	{
		//发送nACK
        IIC_NAck();
    }
	else
	{
		//发送ACK   
		IIC_Ack(); 
	}
	return receive;
}


/**
 * @brief  从 QMC5883P 连续读取多个字节
 * @param reg 起始寄存器地址
 * @param len 读取长度
 * @param buf 存放读取数据的缓冲区
 * @retval 0成功, 其他表示不同错误
 */
QMC5883P_Status_t QMC5883P_Read_Len(uint8_t reg,uint8_t len,uint8_t *buf)
{
    if (buf == 0)
    {
        return QMC5883P_ERR_NULL_PTR;
    }

 	IIC_Start();
	IIC_Send_Byte((QMC5883P_ADDR_7BIT << 1));
	if(IIC_Wait_Ack())
	{
		IIC_Stop();
		return QMC5883P_ERR_ADDR_WRITE_ACK;
	}
    IIC_Send_Byte(reg);
    if(IIC_Wait_Ack())
    {
        IIC_Stop();
        return QMC5883P_ERR_REG_ACK;
    }
    IIC_Start();
	IIC_Send_Byte(((QMC5883P_ADDR_7BIT << 1)|1));
    if(IIC_Wait_Ack())
    {
        IIC_Stop();
        return QMC5883P_ERR_ADDR_READ_ACK;
    }
	while(len)
	{
		if(len==1)*buf=IIC_Read_Byte(0);
		else *buf=IIC_Read_Byte(1);
		len--;
		buf++;
    }
    IIC_Stop();
	return QMC5883P_OK;
}

/**
 * @brief 向 QMC5883P 写一个字节
 * @param reg 寄存器地址
 * @param data 要写入的数据
 * @retval 0成功, 其他表示不同错误
 */
QMC5883P_Status_t QMC5883P_Write_Byte(uint8_t reg,uint8_t data)
{
    IIC_Start();
	IIC_Send_Byte((QMC5883P_ADDR_7BIT << 1));
	if(IIC_Wait_Ack())
	{
		IIC_Stop();
		return QMC5883P_ERR_ADDR_WRITE_ACK;
	}
    IIC_Send_Byte(reg);
    if(IIC_Wait_Ack())
    {
        IIC_Stop();
        return QMC5883P_ERR_REG_ACK;
    }
	IIC_Send_Byte(data);
	if(IIC_Wait_Ack())
	{
		IIC_Stop();
		return QMC5883P_ERR_DATA_ACK;
	}
    IIC_Stop();
	return QMC5883P_OK;
}

/**
 * @brief 从 QMC5883P 读一个字节
 * @param reg 寄存器地址
 * @param data 存放读取数据的指针
 * @retval 0成功, 其他表示不同错误
 */
QMC5883P_Status_t QMC5883P_Read_Byte(uint8_t reg,uint8_t *data)
{
    if (data == 0)
    {
        return QMC5883P_ERR_NULL_PTR;
    }

    IIC_Start();
	IIC_Send_Byte((QMC5883P_ADDR_7BIT << 1));
	if(IIC_Wait_Ack())
	{
		IIC_Stop();
		return QMC5883P_ERR_ADDR_WRITE_ACK;
	}
    IIC_Send_Byte(reg);
    if(IIC_Wait_Ack())
    {
        IIC_Stop();
        return QMC5883P_ERR_REG_ACK;
    }
    IIC_Start();
	IIC_Send_Byte(((QMC5883P_ADDR_7BIT << 1)|1));
    if(IIC_Wait_Ack())
    {
        IIC_Stop();
        return QMC5883P_ERR_ADDR_READ_ACK;
    }
	*data=IIC_Read_Byte(0);
    IIC_Stop();
	return QMC5883P_OK;
}



/**
 * @brief 初始化 QMC5883P 传感器
 * @note  检查芯片 ID 并配置控制寄存器
 * @retval 0成功, 其他表示不同错误
 */
QMC5883P_Status_t QMC5883P_Init(void)
{
    uint8_t id;
    QMC5883P_Status_t status;

    IIC_Init();

    status = QMC5883P_Read_Byte(QMC5883P_REG_CHIPID, &id);
    if (status != QMC5883P_OK)
        return status;
    if (id != QMC5883P_CHIP_ID)
        return QMC5883P_ERR_CHIP_ID;
    status = QMC5883P_Write_Byte(0x29, 0x06);
    if (status != QMC5883P_OK)
        return status;
    status = QMC5883P_Write_Byte(QMC5883P_REG_CTRL1, QMC5883P_CTRL1_CFG);
    if (status != QMC5883P_OK)
        return status;
    status = QMC5883P_Write_Byte(QMC5883P_REG_CTRL2, QMC5883P_CTRL2_CFG);
    if (status != QMC5883P_OK)
        return status;

    return QMC5883P_OK;
}


/**
 * @brief 读取 QMC5883P 芯片 ID
 * @retval 芯片 ID 值 (0x80)
 */
uint8_t QMC5883P_GetID(void)
{
    uint8_t id = 0;

    (void)QMC5883P_Read_Byte(QMC5883P_REG_CHIPID, &id);
    return id;
}


/**
 * @brief 读取 QMC5883P 三轴磁场数据
 * @param x X轴数据指针 (输出)
 * @param y Y轴数据指针 (输出)
 * @param z Z轴数据指针 (输出)
 * @retval 0成功, 其他表示不同错误
 */
QMC5883P_Status_t QMC5883P_GetData(int16_t *x, int16_t *y, int16_t *z)
{
    uint8_t buff[6];
    QMC5883P_Status_t status;

    if ((x == 0) || (y == 0) || (z == 0))
    {
        return QMC5883P_ERR_NULL_PTR;
    }

    status = QMC5883P_Read_Len(QMC5883P_REG_XL,6,buff);
    if (status != QMC5883P_OK)
        return status;

    *x = (int16_t)((uint16_t)buff[1] << 8 | buff[0]);
    *y = (int16_t)((uint16_t)buff[3] << 8 | buff[2]);
    *z = (int16_t)((uint16_t)buff[5] << 8 | buff[4]);

    return QMC5883P_OK;
}





/*
通常采集 1000 到 5000 个采样点。
各个方向的采样数量尽量均匀。
然后利用corr/t4_mag.py计算出系数填入下面两个数组
*/
//硬铁修正
static float b[3] = {
	328.27909478,40.81705258,256.31762881
};

//软铁修正
static float S[3][3] = {
	{6.17373146e-04,-1.77267537e-05,2.78576261e-05},
 	{-1.77267537e-05,5.65528625e-04,-2.11263649e-05},
	{2.78576261e-05,-2.11263649e-05,6.31550855e-04}
};


/**
 * @brief  对磁力计原始数据进行硬铁/软铁修正
 * @param  x      原始 X 轴读数
 * @param  y      原始 Y 轴读数
 * @param  z      原始 Z 轴读数
 * @param  x_new  修正后的 X 轴输出
 * @param  y_new  修正后的 Y 轴输出
 * @param  z_new  修正后的 Z 轴输出
 * @note   先减去硬铁偏移 b[]，再乘以软铁校正矩阵 S[3][3]
 */
void magnetometer_calibrate(
	const float x,
	const float y,
	const float z,
	float *x_new,
	float *y_new,
	float *z_new)
{
    float centered[3];

    centered[0] = x - b[0];
    centered[1] = y - b[1];
    centered[2] = z - b[2];

    *x_new = S[0][0] * centered[0] + S[0][1] * centered[1] + S[0][2] * centered[2];
    *y_new = S[1][0] * centered[0] + S[1][1] * centered[1] + S[1][2] * centered[2];
    *z_new = S[2][0] * centered[0] + S[2][1] * centered[1] + S[2][2] * centered[2];
}


//这只是示例，具体方向根据安装位置自己调整
//0->west
//90->north
//+-180->east
//-90->south
float calculate_heading(float mx, float my)
{
    const float RAD_TO_DEG = 57.29577951308232f;

    float heading = atan2f(my,mx) * RAD_TO_DEG;

    return heading;
}