#include <SHT35.h>

void task_delay(unsigned int ms);

float temp, humid;
TinyModbusMaster modbus(Serial1, task_delay);
QueueHandle_t SHT35_result_queue = NULL;
TempHumiSensor SHT35;

void TaskSHT35(void *pvParameter){
    temp = humid = 0;
    
    SHT35_result_queue = xQueueCreate(5, sizeof(TempHumiSensor));
    Serial1.begin(9600, SERIAL_8N1, 18, 17);
    modbus.set_timeout(2000);

    Serial.println("TaskSHT35 initialized");

    while (1){
        TinyModbusMaster_ret ret = modbus.read_holding_register(0x01, 0x0000, 2);
        if (ret == TinyModbusMaster_ret::OK || SIMULATION_DATA){
            uint16_t raw_temp = modbus.get_response(0);
            uint16_t raw_humi = modbus.get_response(1);

            if(SIMULATION_DATA){
                SHT35.temperature = random(20000, 40000) * 0.001f;
                SHT35.humidity = random(60000, 100000) * 0.001f;
            }
            else{
                SHT35.temperature = raw_temp / 10.0f;
                SHT35.humidity = raw_humi / 10.0f;
            }

            // Serial.printf("Temp data %.6f\r\n", temp);
            // Serial.printf("Humi data %.6f\r\n\n", humid);

            if(xQueueSend(SHT35_result_queue, (void *)&SHT35, 1) != pdTRUE){
                printf("SHT35 queue FULL!\n");
            }

        } else {
            Serial.printf("Modbus error: 0x%02X\r\n", ret);
        }

        //Make this one read at 10Hz because main task will send an update every 1s so read a bit fast
        vTaskDelay(100);
    }   
}


void task_delay(unsigned int ms){
    vTaskDelay(ms);
}