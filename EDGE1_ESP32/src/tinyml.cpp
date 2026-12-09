#include <tinyml.h>

float tinyml_result = 0;
QueueHandle_t TinyML_result_queue = NULL;

void TaskTinyML(void *pvParameter){
    TinyML_result_queue = xQueueCreate(5, sizeof(float));
    float tinyml_result = 0;
    //TODO: Setup other stuff here

    while(1){

        if(SIMULATION_DATA){
            tinyml_result = random(0, 1000) * 0.001;
        }
        else{
            //TODO: Read sensor then assign to mq2_result
        }

        //Then push the value into queue
        if(xQueueSend(TinyML_result_queue, (void *)&tinyml_result, 1) != pdTRUE){
            printf("TinyML read queue FULL!\n");
        }

        //Delay whatever
        vTaskDelay(5000);
    }
}