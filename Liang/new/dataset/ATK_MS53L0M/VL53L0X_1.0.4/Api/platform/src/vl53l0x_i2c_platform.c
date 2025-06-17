/*
 * COPYRIGHT (C) STMicroelectronics 2015. All rights reserved.
 *
 * This software is the confidential and proprietary information of
 * STMicroelectronics ("Confidential Information").  You shall not
 * disclose such Confidential Information and shall use it only in
 * accordance with the terms of the license agreement you entered into
 * with STMicroelectronics
 *
 * Programming Golden Rule: Keep it Simple!
 *
 */

/*!
 * \file   VL53L0X_platform.c
 * \brief  Code function defintions for Ewok Platform Layer
 *
 */

#include <stdio.h>    // sprintf(), vsnprintf(), printf()

#ifdef _MSC_VER
#define snprintf _snprintf
#endif

#include "vl53l0x_i2c_platform.h"
#include "vl53l0x_def.h"

#include "delay.h"
#include "atk_ms53l0m_iic.h"
#include "vl53l0x_platform_log.h"

#ifdef VL53L0X_LOG_ENABLE
#define trace_print(level, ...) trace_print_module_function(TRACE_MODULE_PLATFORM, level, TRACE_FUNCTION_NONE, ##__VA_ARGS__)
#define trace_i2c(...) trace_print_module_function(TRACE_MODULE_NONE, TRACE_LEVEL_NONE, TRACE_FUNCTION_I2C, ##__VA_ARGS__)
#endif



char  debug_string[VL53L0X_MAX_STRING_LENGTH_PLT];


#define MIN_COMMS_VERSION_MAJOR     1
#define MIN_COMMS_VERSION_MINOR     8
#define MIN_COMMS_VERSION_BUILD     1
#define MIN_COMMS_VERSION_REVISION  0

#define STATUS_OK              0x00
#define STATUS_FAIL            0x01

int32_t VL53L0X_comms_close(void)
{
    return STATUS_OK;
}

uint8_t VL53L0X_write_byte(uint8_t slave_address, uint8_t reg_address, uint8_t rdata)
{
    uint8_t status = STATUS_OK;
    
    atk_ms53l0m_iic_start();
    atk_ms53l0m_iic_send_byte(slave_address);

    if (atk_ms53l0m_iic_wait_ack())
    {
        atk_ms53l0m_iic_stop();
        status  = STATUS_FAIL;
    }
    
    atk_ms53l0m_iic_send_byte(reg_address);
    atk_ms53l0m_iic_wait_ack();
    atk_ms53l0m_iic_send_byte(rdata);
    atk_ms53l0m_iic_wait_ack();
    atk_ms53l0m_iic_stop();

    return status;
}

uint8_t VL53L0X_write_nbyte(uint8_t slave_address, uint8_t reg_address, uint16_t len, uint8_t *buf)
{
    uint8_t status = STATUS_OK;
    
    atk_ms53l0m_iic_start();
    atk_ms53l0m_iic_send_byte(slave_address);

    if (atk_ms53l0m_iic_wait_ack())
    {
        atk_ms53l0m_iic_stop();
        status  = STATUS_FAIL;
        return status;
    }
    
    atk_ms53l0m_iic_send_byte(reg_address);
    atk_ms53l0m_iic_wait_ack();
    
    while (len--)
    {
        atk_ms53l0m_iic_send_byte(*buf++);
        atk_ms53l0m_iic_wait_ack();
    }

    atk_ms53l0m_iic_stop();

    return status;
}

uint8_t VL53L0X_read_byte(uint8_t slave_address, uint8_t reg_address, uint8_t *rdata)
{
    uint8_t status = STATUS_OK;
    
    atk_ms53l0m_iic_start();
    atk_ms53l0m_iic_send_byte(slave_address);

    if (atk_ms53l0m_iic_wait_ack())
    {
        atk_ms53l0m_iic_stop();
        status  = STATUS_FAIL;
        return status;
    }
    
    atk_ms53l0m_iic_send_byte(reg_address);
    atk_ms53l0m_iic_wait_ack();
    atk_ms53l0m_iic_start();
    atk_ms53l0m_iic_send_byte(slave_address | 0x01);
    atk_ms53l0m_iic_wait_ack();
    *rdata = atk_ms53l0m_iic_read_byte(0);
    atk_ms53l0m_iic_stop();

    return status;
}

uint8_t VL53L0X_read_nbyte(uint8_t slave_address, uint8_t reg_address, uint16_t len, uint8_t *buf)
{
    uint8_t status = STATUS_OK;
    
    atk_ms53l0m_iic_start();
    atk_ms53l0m_iic_send_byte(slave_address);

    if (atk_ms53l0m_iic_wait_ack())
    {
        atk_ms53l0m_iic_stop();
        status  = STATUS_FAIL;
    }
    
    atk_ms53l0m_iic_send_byte(reg_address);
    atk_ms53l0m_iic_wait_ack();
    
    atk_ms53l0m_iic_start();
    atk_ms53l0m_iic_send_byte(slave_address | 0x01);
    atk_ms53l0m_iic_wait_ack();
    
    while (len)
    {
        if (len == 1)
        {
            *buf = atk_ms53l0m_iic_read_byte(0);
        }
        else
        {
            *buf = atk_ms53l0m_iic_read_byte(1);
        }
        
        buf++;
        len--;
    }
    
    atk_ms53l0m_iic_stop();

    return status;
}

uint8_t VL53L0X_write_multi(uint8_t address, uint8_t index, uint8_t *pdata, uint16_t count)
{
    uint8_t status = STATUS_OK;
    
    if (VL53L0X_write_nbyte(address, index, count, pdata))
    {
        status = STATUS_FAIL;
    }
    
    return status;
}

uint8_t VL53L0X_read_multi(uint8_t address, uint8_t index, uint8_t *pdata, uint16_t count)
{
    uint8_t status = STATUS_OK;
    
    if (VL53L0X_read_nbyte(address, index, count, pdata))
    {
        status = STATUS_FAIL;
    }
    
    return status;
}

uint8_t VL53L0X_write_data(uint8_t address, uint8_t index, uint8_t data)
{
    uint8_t status = STATUS_OK;
    const int32_t cbyte_count = 1;

    status = VL53L0X_write_multi(address, index, &data, cbyte_count);

    return status;
}

uint8_t VL53L0X_write_word(uint8_t address, uint8_t index, uint16_t data)
{
    uint8_t status = STATUS_OK;
    
    uint8_t buffer[BYTES_PER_WORD];
    
    // Split 16-bit word into MS and LS uint8_t
    buffer[0] = (uint8_t)(data >> 8);
    buffer[1] = (uint8_t)(data & 0xff);
    
    if (index % 2 == 1)
    {
        status = VL53L0X_write_multi(address, index, &buffer[0], 1);
        status = VL53L0X_write_multi(address, index, &buffer[0], 1);
    }
    else
    {
        status = VL53L0X_write_multi(address, index, buffer, BYTES_PER_WORD);
    }
    
    return status;
}

uint8_t VL53L0X_write_dword(uint8_t address, uint8_t index, uint32_t data)
{
    uint8_t status = STATUS_OK;

    uint8_t buffer[BYTES_PER_DWORD];

    // Split 32-bit word into MS ... LS bytes
    buffer[0] = (uint8_t)(data >> 24);
    buffer[1] = (uint8_t)((data & 0xff0000) >> 16);
    buffer[2] = (uint8_t)((data & 0xff00) >> 8);
    buffer[3] = (uint8_t)(data & 0xff);

    status = VL53L0X_write_multi(address, index, buffer, BYTES_PER_DWORD);

    return status;
}

uint8_t VL53L0X_read_data(uint8_t address, uint8_t index, uint8_t *pdata)
{
    uint8_t status = STATUS_OK;
    int32_t cbyte_count = 1;

    status = VL53L0X_read_multi(address, index, pdata, cbyte_count);

    return status;
}

uint8_t VL53L0X_read_word(uint8_t address, uint8_t index, uint16_t *pdata)
{
    uint8_t status = STATUS_OK;

    uint8_t buf[2];

    status = VL53L0X_read_multi(address, index, buf, 2);

    *pdata = ((uint16_t)buf[0] << 8) + (uint16_t)buf[1];

    return status;
}

uint8_t VL53L0X_read_dword(uint8_t address, uint8_t index, uint32_t *pdata)
{
    uint8_t status = STATUS_OK;

    uint8_t buf[4];

    status = VL53L0X_read_multi(address, index, buf, 4);

    *pdata = ((uint32_t)buf[0] << 24) + ((uint32_t)buf[1] << 16) + ((uint32_t)buf[2] << 8) + ((uint32_t)buf[3]);

    return status;
}

int32_t VL53L0X_platform_wait_us(int32_t wait_us)
{
    delay_us(wait_us);
    
    return STATUS_OK;
}


int32_t VL53L0X_wait_ms(int32_t wait_ms)
{
    delay_ms(wait_ms);
    
    return STATUS_OK;
}


int32_t VL53L0X_set_gpio(uint8_t level)
{
    return STATUS_OK;
}


int32_t VL53L0X_get_gpio(uint8_t *plevel)
{
    return STATUS_OK;
}


int32_t VL53L0X_release_gpio(void)
{
    return STATUS_OK;
}

int32_t VL53L0X_cycle_power(void)
{
    return STATUS_OK;
}


int32_t VL53L0X_get_timer_frequency(int32_t *ptimer_freq_hz)
{
    *ptimer_freq_hz = 0;
    
    return STATUS_FAIL;
}


int32_t VL53L0X_get_timer_value(int32_t *ptimer_count)
{
    *ptimer_count = 0;
    
    return STATUS_FAIL;
}
