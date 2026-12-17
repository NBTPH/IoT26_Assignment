# Smart house IoT system demonstration
This repository is the implementation of the demonstration showcasing a smart house IoT system for the "Internet of Things Application Development" course semester 261. This system is designed and implemented to have all technology elements choosen out from the list in the assignment's announcement file.

## Technology elements used in this project

| Code  | Technology elements                                                                 | Points | Implemented by |
| :---: | ----------------------------------------------------------------------------------- | :----: | :------------: |
|  T02  | Sensor using the Modbus RS485 interface                                             |   1    |     NBTPH      |
|  T03  | Sensor connected to another device via BLE                                          |  1.5   |   kai-madmax   |
|  T04  | Information inferred by AI (TinyML running on the device)                           |   1    |     NBTPH      |
|  T05  | Tooling for data collection, training and exporting a TinyML model                  |   1    |     NBTPH      |
|  T06  | Wireless communication using ESP-NOW                                                |  1.5   |   kai-madmax   |
|  T07  | On-device web server (self-implemented – local display and control)                 |   1    |  MacKnight1110 |
|  T08  | IoT Gateway implemented on a PC (or Raspberry Pi)                                   |   1    |  MacKnight1110 (NBTPH supported)      |
|  T11  | Develop the application, design dashboards, monitor and control remotely on CoreIOT |   1    |  MacKnight1110 |
|  T15  | IoT Gateway on CoreIOT synchronized with the local IoT Gateway                      |   2    |     kai-madmax (NBTPH supported)      |

## Advanced features demonstrated

| Code  | Advance features                                                                    | Points |   Deployed by  |
| :---: | ----------------------------------------------------------------------------------- | :----: | :------------: |
|  N07  | Self-deployed ThingsBoard on a local machine                                        |   1    |     NBTPH      |

## System architecture

The system is designed to utilize a star network connection topology where there would be a central IoT gateway that connects to the platform on the cloud and forward traffics from the local devices to the cloud. Connects to the gateway can be directly to an edge device or through a intermediate devices that collects data from multiple edge devices and forward to the gateway and vice versa with control commands. This connection topology is naturally deployable in a smart house environment where the devices are distributed in different rooms and floors.

![IoT system hierarchical diagram](images/hierarchical_diagram.png)

Implementation in this repository is only an a single branch of the star connection but still demonstrates the full conenction functionality of the system with a Raspberry Pi as the central IoT Gateway, an ESP32 as the intermediate collection device (Name: COLLECT_ESP32) and two ESP32 devices as the edge devices (Name: EDGE1_ESP32 and EDGE2_ESP32). 

The connections in between devices can be illustrated in the graphic bellow with the Raspberry Pi connects to the platform through the internet, COLLECT_ESP32 will connects to the local IoT gateway running on the Raspberry Pi through local networks, finally EDGE1_ESP32 and EDGE2_ESP32 can communicates with COLLECT_ESP32 through wireless technologies (BLE, ESP-NOW).

![Demo system diagram](images/demo_diagram.png)

## Devices technologies and features

### Edge device 1 (`EDGE1_ESP32`)

This edge device is primary for **data collection from sensors and machine learning interpretation**.

The data keys are not meant to be controlled so this device can simply transmit data to the collection device via **one way BLE** where this device will act as a **BLE server** and the collection device will run an instance of **BLE client** to receive the data.

#### Devices roles

- Collect temperature and sensor data from **SHT35** sensor through **Modbus RS485** (T02)
- Collect gas sensor data from **MQ2** sensor through analog signal
- Runs **TinyML** interpretation through collected data once in a while (T04, T05)
- Transmit telemetry data to collection device through **BLE**. (T03)

---

### Edge device 2 (`EDGE2_ESP32`)

This edge device will be used to **manage external peripherals** (such as light, fan, etc) and controllable data keys.

Because of that communication must be **bi-directional** to the collection device and that can be done via **ESP-NEW** which is a wireless communication protocol defined by Espressif.

The collection device will receives any control commands from the gateway and transmit it to this device and vice versa, receives telemetry state of this device and transmit it to the gateway. It also supports for external controls such as buttons and ADC inputs.

#### Device roles

- Manages controls for **2 lights, 1 fan and an RGB LED (NeoPixel)**.
- Transmit current periferal state to collection devices and receive control commands via **ESP-NOW** (T06).

---

### Intermediate collection device (`COLLECT_ESP32`)

This device will be communicating with the edge devices to **collect telemetry data states and distributes control commands** receives from the gateway devices. It acts as an **intermediate bridge node** that communicates with a few edge devices within a zone.

With the current implementation it has to manage both instance of wireless communication which is **BLE and ESP-NOW**.

It also support for local controls and monitoring through **self hosted webpage** if platform or external controls are not used.

#### Device roles

- Connects and communicates with 2 edge devices via **BLE and ESP-NOW**.
- Connects with the local gateway and bridge traffics between that and the edge devices.
- Hosting a webpage providing controls and monitoring to the zone of edge devices it manage. (T07)

---

### Local IoT Gateway (Raspberry Pi)

Using Raspberry Pi, an instance of the local IoT gateway for **CoreIoT (ThingsBoards)** can be run and managed within **Docker**. From that local gateway instance it can then be synchronized with and connects to the platform by setting up a gateway on the platform.

In order for this device to also act as a **local MQTT server**, an instance of **Mosquitto** can be setup to act as an MQTT broker to all local devices to connects to. This MQTT broker instance can then be setup as the bridge between the local gateway instance and the local devices connects to it.

#### Device roles

- Connects with the IoT platform via an instance of a local gateway, synchronize with the platform's gateway instance through setups. (T08, T15)
- For east of use and development, instead of having a unique custom protocols to be managed, an MQTT Broker server can be setup using **Mosquitto**. This way any local devices that were setup to connect's to the platform's via MQTT can just route its traffic to the local gateway.

## Connection protocol between edge devices (SimpleProtocol)

Because edge devices can use multiple means of wireless protocols, to make sure that the application have a **common communication interface** without having to mess with the actual communication driver API itself and also provide another layer of **error handling**, SimpleProtocol was written.

As the name suggest, this protocol was meant to be a simple way of standardize communications between devices without having to worry about what the underlying layer do.

A frame of a SimpleProtocol contains as follow:

```txt
:[Message ID][Length][Payload][Checksum]
```

- **Message ID (16 bits):** identification for this particular message. All message receives by a device must all have unique IDs.
- **Length (16 bits):** payload data length in number of bytes. Can be zero in some particular cases
- **Payload (Length bytes):** the actual payload data itself.
- **Checksum (16 bits):** a CRC16 checksum that's calculated from from the start of frame (start of Message ID) to the end of Payload (if there is any).

The protcol can be used as **one way communication** or **bi directionally**.

If the receiving device has the ability to transmit data back to the transmitter then the protocol also support for **delivery check** if enabled.

1. The device transmit a message
2. It then waits for an **acknowledgement frame**.
3. Receiver when receives the message will then parse and check the CRC field.
4. If valid it will construct an acknowledge frame and send back.

   The acknowledgement frame will contains the actual message id of the previous transmit message (because every message will have a unique message id), but with **0 length and no payload**. Check sum field will be calculated as normal.

5. Transmitter receives the acknowledge frame and knows that receiver has received the message.

From that flow, **retransmit** can also be implemented where transmitter after transmit a message will then puts it in a list of awaiting acknowledgement.

If receives acknowledge for it then it will removes it from the list, if not it will keep restransmit in an interval until **max retries** has been reached.

Because of this, for ease of the libray being simple, the firmware will dedicate a **communication tasks as a background service** implemented with **FreeRTOS**, that will manage all communication management and restransmittion.

This way the library can stay simple without having to make it into service loops and state management.

## Appendix

Some other technologies elements are setup on the platform's side **(T11, T12, T13)** which most are either interpretations of the temeletry sent or automatic controls sending back after a rule has been satisfied.
