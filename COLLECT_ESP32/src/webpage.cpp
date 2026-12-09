#include <webpage.h>

//Interfaces for the webpage module to control
static void light1_control(bool control){
    coreiot.write_key("light1", control);
}

static void light2_control(bool control){
    coreiot.write_key("light2", control);
}

static void neo_control(std::string control){
    coreiot.write_key("neo", control);
}

static void fan_control(unsigned int control){
    coreiot.write_key("fan", control);
}

//Always updates to the telemetry every 1s
static bool get_light1(){
    bool value = false;
    coreiot.read_key("light1", value);
    return value;
}

static bool get_light2(){
    bool value = false;
    coreiot.read_key("light2", value);
    return value;
}

static std::string get_neo(){
    std::string value;
    coreiot.read_key("neo", value);
    return value;
}

static unsigned int get_fan(){
    unsigned int value = 0;
    coreiot.read_key("fan", value);
    return value;
}

static unsigned int get_gas(){
    unsigned int value = 0;
    coreiot.read_key("gas", value);
    return value;
}

static float get_temp(){
    float value = 0;
    coreiot.read_key("temperature", value);
    return value;
}

static float get_humid(){
    float value = 0;
    coreiot.read_key("humidity", value);
    return value;
}

static float get_tinyml(){
    float value = 0;
    coreiot.read_key("tinyml", value);
    return value;
}

void TaskWebpage(void *pvParameter){
    //Initalize webpage stuff here

    while(1){
        //serve webpage here


    }
}
