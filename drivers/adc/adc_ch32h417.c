/*
 * Copyright (c) 2026 Liu Changjie
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT wch_ch32h417_adc

#include <hal_ch32fun.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/pinctrl.h>
#include <zephyr/drivers/clock_control.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

struct adc_ch32h417_config {
    ADC_TypeDef *regs;
    const struct pinctrl_dev_config *pin_cfg;
    const struct device *clock_dev;
    uint8_t clock_id;
};

struct adc_ch32h417_data {
    struct k_mutex lock;
    uint8_t sampling_time[18];
};

static int adc_ch32h417_channel_setup(const struct device *dev,
                                      const struct adc_channel_cfg *channel_cfg)
{
    struct adc_ch32h417_data *data = dev->data;
    uint8_t sample_time = 1;

    if (channel_cfg->gain != ADC_GAIN_1) {
        return -EINVAL;
    }
    if (channel_cfg->reference != ADC_REF_INTERNAL) {
        return -EINVAL;
    }
    if (channel_cfg->channel_id >= 18) {
        return -EINVAL;
    }

    if (channel_cfg->acquisition_time != ADC_ACQ_TIME_DEFAULT) {
        uint8_t unit = ADC_ACQ_TIME_UNIT(channel_cfg->acquisition_time);
        uint16_t value = ADC_ACQ_TIME_VALUE(channel_cfg->acquisition_time);

        if (unit != ADC_ACQ_TIME_TICKS) {
            return -EINVAL;
        }
        if (value > 7) {
            value = 7;
        }
        sample_time = (uint8_t)value;
    }

    data->sampling_time[channel_cfg->channel_id] = sample_time;
    return 0;
}

static void adc_ch32h417_apply_sampling_time(const struct device *dev,
                                             uint8_t channel)
{
    const struct adc_ch32h417_config *config = dev->config;
    struct adc_ch32h417_data *data = dev->data;
    ADC_TypeDef *regs = config->regs;
    uint8_t st = data->sampling_time[channel];

    if (channel < 10) {
        regs->SAMPTR2 &= ~(0x7U << (channel * 3));
        regs->SAMPTR2 |= ((uint32_t)st << (channel * 3));
    } else {
        uint8_t idx = channel - 10;

        regs->SAMPTR1 &= ~(0x7U << (idx * 3));
        regs->SAMPTR1 |= ((uint32_t)st << (idx * 3));
    }
}

static int adc_ch32h417_read(const struct device *dev,
                             const struct adc_sequence *sequence)
{
    const struct adc_ch32h417_config *config = dev->config;
    struct adc_ch32h417_data *data = dev->data;
    ADC_TypeDef *regs = config->regs;
    uint32_t channels = sequence->channels;
    int rsqr = 2;
    int sequence_id = 0;
    int total_channels = 0;
    int i;
    uint16_t *samples;
    int ret = 0;

    if (sequence->options != NULL) {
        return -ENOTSUP;
    }
    if (sequence->resolution != 12) {
        return -EINVAL;
    }
    if (sequence->oversampling != 0) {
        return -ENOTSUP;
    }
    if (sequence->buffer == NULL || sequence->buffer_size == 0) {
        return -EINVAL;
    }

    samples = (uint16_t *)sequence->buffer;

    k_mutex_lock(&data->lock, K_FOREVER);

    printk("DBG: ENTER read, channels=0x%x, calibrate=%d\n",
           sequence->channels, sequence->calibrate);

    for (i = 0; i < 18; i++) {
        if (channels & BIT(i)) {
            adc_ch32h417_apply_sampling_time(dev, i);
        }
    }

    if (sequence->calibrate) {
        uint32_t t;

        printk("DBG: RSTCAL start, CTLR2=0x%08x\n", regs->CTLR2);
        t = 1000000;
        regs->CTLR2 |= ADC_RSTCAL;
        while ((regs->CTLR2 & ADC_RSTCAL) != 0) {
            if (--t == 0) {
                printk("DBG: RSTCAL timeout, CTLR2=0x%08x\n", regs->CTLR2);
                ret = -ETIMEDOUT;
                goto unlock;
            }
        }
        printk("DBG: RSTCAL done\n");

        t = 1000000;
        regs->CTLR2 |= ADC_CAL;
        while ((regs->CTLR2 & ADC_CAL) != 0) {
            if (--t == 0) {
                printk("DBG: CAL timeout, CTLR2=0x%08x\n", regs->CTLR2);
                ret = -ETIMEDOUT;
                goto unlock;
            }
        }
        printk("DBG: CAL done\n");
    }

    regs->RSQR1 = 0;
    regs->RSQR2 = 0;
    regs->RSQR3 = 0;

    for (i = 0; channels != 0; i++, channels >>= 1) {
        if ((channels & 1) != 0) {
            total_channels++;
            (&regs->RSQR1)[rsqr] |= (uint32_t)i << sequence_id;
            sequence_id += 5;
            if (sequence_id >= 30) {
                sequence_id = 0;
                rsqr--;
            }
        }
    }

    if (total_channels == 0) {
        goto unlock;
    }
    if (sequence->buffer_size < (size_t)total_channels * sizeof(uint16_t)) {
        ret = -ENOMEM;
        goto unlock;
    }

    regs->RSQR1 |= (uint32_t)(total_channels - 1) * ADC_L_0;

    printk("DBG: before SWSTART, CTLR2=0x%08x STATR=0x%08x RSQR1=0x%08x\n",
           regs->CTLR2, regs->STATR, regs->RSQR1);

    regs->CTLR2 |= ADC_SWSTART;

    printk("DBG: after SWSTART, CTLR2=0x%08x STATR=0x%08x\n",
           regs->CTLR2, regs->STATR);

    for (i = 0; i < total_channels; i++) {
        uint32_t t = 1000000;

        while ((regs->STATR & ADC_EOC) == 0) {
            if (--t == 0) {
                printk("DBG: EOC timeout, STATR=0x%08x CTLR2=0x%08x\n",
                       regs->STATR, regs->CTLR2);
                ret = -ETIMEDOUT;
                goto unlock;
            }
        }
        printk("DBG: got EOC, raw=%d\n", regs->RDATAR & ADC_RDATAR_DATA);
        *samples++ = (uint16_t)(regs->RDATAR & ADC_RDATAR_DATA);
    }

unlock:
    k_mutex_unlock(&data->lock);
    return ret;
}

static int adc_ch32h417_init(const struct device *dev)
{
   const struct adc_ch32h417_config *config = dev->config;
    struct adc_ch32h417_data *data = dev->data;
    ADC_TypeDef *regs = config->regs;
    int err;

    k_mutex_init(&data->lock);

    for (int i = 0; i < 18; i++) {
        data->sampling_time[i] = 1;
    }

    err = clock_control_on(config->clock_dev,
                           (clock_control_subsys_t)(uintptr_t)config->clock_id);
    if (err != 0) {
        return err;
    }

    err = pinctrl_apply_state(config->pin_cfg, PINCTRL_STATE_DEFAULT);
    if (err != 0) {
        return err;
    }

    /* 采样时间 */
    regs->SAMPTR2 = ADC_SMP0_1  | ADC_SMP1_1  | ADC_SMP2_1  | ADC_SMP3_1 |
                    ADC_SMP4_1  | ADC_SMP5_1  | ADC_SMP6_1  | ADC_SMP7_1 |
                    ADC_SMP8_1  | ADC_SMP9_1;

    regs->SAMPTR1 = ADC_SMP10_1 | ADC_SMP11_1 | ADC_SMP12_1 | ADC_SMP13_1 |
                    ADC_SMP14_1 | ADC_SMP15_1 | ADC_SMP16_1 | ADC_SMP17_1;

    /* 打开 ADC + 软件触发。不做校准，不打印，不延时 */
    regs->CTLR2 = ADC_ADON | ADC_EXTSEL;

    return 0;
}

#define ADC_CH32H417_DEVICE(n)                                                    \
    PINCTRL_DT_INST_DEFINE(n);                                                    \
                                                                                  \
    static struct adc_ch32h417_data adc_ch32h417_data_##n;                        \
                                                                                  \
    static DEVICE_API(adc, adc_ch32h417_api_##n) = {                              \
        .channel_setup = adc_ch32h417_channel_setup,                              \
        .read = adc_ch32h417_read,                                                \
        .ref_internal = DT_INST_PROP_OR(n, vref_mv, 3300),                        \
    };                                                                            \
                                                                                  \
    static const struct adc_ch32h417_config adc_ch32h417_config_##n = {           \
        .regs = (ADC_TypeDef *)DT_INST_REG_ADDR(n),                               \
        .pin_cfg = PINCTRL_DT_INST_DEV_CONFIG_GET(n),                             \
        .clock_dev = DEVICE_DT_GET(DT_INST_CLOCKS_CTLR(n)),                       \
        .clock_id = DT_INST_CLOCKS_CELL(n, id),                                   \
    };                                                                            \
                                                                                  \
    DEVICE_DT_INST_DEFINE(n, adc_ch32h417_init, NULL,                             \
                          &adc_ch32h417_data_##n,                                 \
                          &adc_ch32h417_config_##n,                               \
                          POST_KERNEL, CONFIG_ADC_INIT_PRIORITY,                  \
                          &adc_ch32h417_api_##n);

DT_INST_FOREACH_STATUS_OKAY(ADC_CH32H417_DEVICE)
