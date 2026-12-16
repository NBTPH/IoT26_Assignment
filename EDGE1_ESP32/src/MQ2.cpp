#include <MQ2.h>

QueueHandle_t MQ2_result_queue = NULL;

void TaskMQ2(void *pvParameter){
    MQ2_result_queue = xQueueCreate(5, sizeof(uint16_t));
    uint16_t mq2_result = 0;
    //TODO: Setup other stuff here

    while(1){

        if(SIMULATION_DATA){
            mq2_result = (uint16_t)random(0, 4096);
        }
        else{
            //TODO: Read sensor then assign to mq2_result
            mq2_result = analogRead(1);
        }
        
        //Then push the value into queue
        if(xQueueSend(MQ2_result_queue, (void *)&mq2_result, 1) != pdTRUE){
            // printf("MQ2 queue FULL!\n");
        }

        //Delay whatever
        vTaskDelay(500);
    }
}