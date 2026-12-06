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
    coreiot.write_key("neo", control);
}

//Always updates to the telemetry every 1s
static bool get_light1(){
    return coreiot.read_key("light1");
}

static bool get_light2(){
    return coreiot.read_key("light2");
}

static std::string get_neo(){
    return coreiot.read_key("neo");
}

static unsigned int get_fan(){
    return coreiot.read_key("fan");
}

static unsigned int get_gas(){
    return coreiot.read_key("gas");
}

static unsigned int get_temp(){
    return coreiot.read_key("temperature");
}

static unsigned int get_humid(){
    return coreiot.read_key("humidity");
}

static unsigned int get_tinyml(){
    return coreiot.read_key("tinyml");
}

void TaskWebpage(void *pvParameter){
    //Initalize webpage stuff here

    while(1){
        //serve webpage here


    }
}