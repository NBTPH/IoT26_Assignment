#include <tinyml.h>
#include <model_weights.h>
#include <TensorFlowLite_ESP32.h>

#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/system_setup.h"
#include "tensorflow/lite/schema/schema_generated.h"

float tinyml_result = 0;
QueueHandle_t TinyML_result_queue = NULL;

tflite::ErrorReporter *error_reporter = nullptr;
tflite::MicroInterpreter *interpreter = nullptr;
TfLiteTensor *input = nullptr;
TfLiteTensor *output = nullptr;

float tinyml_prob = 0.0f;
SemaphoreHandle_t TinyML_Mutex = NULL;

constexpr int kTensorArenaSize = 10 * 1024;  // Adjust to your model size
uint8_t tensor_arena[kTensorArenaSize];

float input1 = 0;
float input2 = 0;

void setupTinyML(){
    Serial.println("TensorFlow Lite Init....");
    static tflite::MicroErrorReporter micro_error_reporter;
    error_reporter = &micro_error_reporter;

    const tflite::Model *model = tflite::GetModel(model_weights); // g_model_data is from model_data.h
    if (model->version() != TFLITE_SCHEMA_VERSION)
    {
        error_reporter->Report("Model provided is schema version %d, not equal to supported version %d.",
                               model->version(), TFLITE_SCHEMA_VERSION);
        return;
    }

    static tflite::AllOpsResolver resolver;
    static tflite::MicroInterpreter static_interpreter(
        model, resolver, tensor_arena, kTensorArenaSize, error_reporter);
    interpreter = &static_interpreter;

    TfLiteStatus allocate_status = interpreter->AllocateTensors();
    if (allocate_status != kTfLiteOk)
    {
        error_reporter->Report("AllocateTensors() failed");
        return;
    }

    input = interpreter->input(0);
    output = interpreter->output(0);

    Serial.println("TensorFlow Lite Micro initialized on ESP32.");
}

void setInput(float val1, float val2){
    input1 = val1;
    input2 = val2;
}

void TaskTinyML(void *pvParameter){
    TinyML_result_queue = xQueueCreate(5, sizeof(float));
    float tinyml_result = 0;
    //TODO: Setup other stuff here

    setupTinyML();

    while(1){
        String print_buffer;

        if(SIMULATION_DATA){
            tinyml_result = random(0, 1000) * 0.001;
        }
        else{
            //TODO: Read sensor then assign to mq2_result

            int input_temp = static_cast<int>(round(input1));
            int input_humi = static_cast<int>(round(input2));

            // print_buffer = "[TinyML] Input: " + String(input_temp) + "C " +  String(input_humi) + "%\n";
            // Serial.print(print_buffer);
            // Serial.flush();

            input->data.f[0] = input_temp;
            input->data.f[1] = input_humi;

            TfLiteStatus invoke_status = interpreter->Invoke();
            if (invoke_status != kTfLiteOk){
                error_reporter->Report("Invoke failed");
                return;
            }

            tinyml_result = output->data.f[0];

        }

        //Then push the value into queue
        if(xQueueSend(TinyML_result_queue, (void *)&tinyml_result, 1) != pdTRUE){
            printf("TinyML read queue FULL!\n");
        }

        // print_buffer = "[TinyML] Inference result, how likely the data is abnormal: " + String(result) + "\n\n";
        // Serial.print(print_buffer);
        // Serial.flush();

        vTaskDelay(2000);
    }
}