#include <temp.h>

static esp_adc_cal_characteristics_t *adc_chars;    // Đối tượng để lưu trữ thông số ADC
static const adc_channel_t channel = ADC_CHANNEL_6; // Kênh ADC bạn đã kết nối LM35
static const adc_atten_t atten = ADC_ATTEN_DB_0;    // Khả năng giảm áp ADC
static const adc_unit_t unit = ADC_UNIT_1;          // Đơn vị ADC

void adc_init()
{
    // Khởi tạo ADC
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(channel, atten);
    adc_chars = (esp_adc_cal_characteristics_t *)calloc(1, sizeof(esp_adc_cal_characteristics_t));
    esp_adc_cal_characterize(unit, atten, ADC_WIDTH_BIT_12, DEFAULT_VREF, adc_chars);
}

uint32_t get_temperature()
{
    // Đọc giá trị ADC
    uint32_t adc_reading = 0;
    for (int i = 0; i < NO_OF_SAMPLES; i++) {
        adc_reading += adc1_get_raw((adc1_channel_t)channel);
    }
    adc_reading /= NO_OF_SAMPLES;

    // Chuyển đổi giá trị ADC thành giá trị nhiệt độ
    uint32_t temperature = esp_adc_cal_raw_to_voltage(adc_reading, adc_chars);
    temperature = temperature / 10; // Chuyển đổi đơn vị nhiệt độ thành độ C (tùy thuộc vào phép chia)
    return temperature;
}

