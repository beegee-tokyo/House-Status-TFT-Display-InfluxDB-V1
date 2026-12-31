# Sensor Display for equipment around the house
| <center><img src="./assets/rakstar.jpg" alt="RAKstar" width=50%></center>  | <center><img src="./assets/RAK-Whirls.png" alt="RAKWireless" width=50%></center> | <center><img src="./assets/WisBlock.png" alt="WisBlock" width=50%></center> | <center><img src="./assets/Yin_yang-48x48.png" alt="BeeGee" width=50%></center>  |
| -- | -- | -- | -- | 

# DISCLAIMER
This application is very specific to the sensor setup around my house and will not work without changes in other enviroments. It is a showcase what can be achieved with RAKwireless products.

<center><img src="./assets/display.jpg" alt="Display" width=100%></center>

# Overview

This application displays information for the water tank, solar panel and environment conditions around my house. 

## Hardware used

The display is build with 
- [RAK3312 Starter Kit](https://store.rakwireless.com/products/wisblock-starter-kit?index=515&variant=41786684965062) 
- [RAK14014 TFT display](https://store.rakwireless.com/products/240x320-pixel-full-color-tft-display-with-touch-screen-rak14014) 
- [RAK18001 Buzzer module](https://store.rakwireless.com/products/wisblock-buzzer-module-rak18001)
assembled into a 3D printed enclosure.

The information displayed is coming from an InfluxDB database which is fed with sensor data by two devices that are collecting the information:

- [SensorHub with multiple sensors](https://store.rakwireless.com/collections/sensor-hub-all)
- [RAK3312 connected to Solar Panel inverter through WiFi](https://store.rakwireless.com/products/wisblock-starter-kit?index=515&variant=41786684965062)

The SensorHub is connected to
- [Weather Station Monitoring sensor](https://store.rakwireless.com/products/weather-station-monitoring) which provides Wind speed, wind direction, temperature, humidity, barometric pressure
- [Water Level Monitoring sensor](https://store.rakwireless.com/products/water-level-monitoring) which measures the water level in the water tank
- [Solar Power Monitoring sensor](https://store.rakwireless.com/products/solar-power-monitoring) which measures measures solar radiation
- Third party water pressure sensors with 4-20mA interface that measure the incoming water pressure from the water supplier
- Third party water pressure sensors with 4-20mA interface that measure the water pressure provided to the house by a water pump and a pressure tank
- [Solar Battery Lite RAK9154](https://store.rakwireless.com/products/rak-battery-lite-solar-power-solution-rak9154) to provide the power supply for the SensorHub and all connected sensors.

The RAK3312 is reading the current solar power, collected daily solar wattage and collected monthly solar wattage from the [SMA Sunnyboy solar panel inverter](https://www.sma.de/en/products/solarinverters/sunny-boy-30-36-40-50-60) via its WiFi API.

## Enclosure

The enclosure for the display is 3D printed. I reused an enclosure I designed for another application. The STEP and print files can be found in MakerWorld ==> [WisBlock BambuHelper Landscape](https://makerworld.com/en/models/2571194-wisblock-bambuhelper-landscape#profileId-2834395).

## Functions

The collected data is displayed on a [RAK14014 240x320 pixel TFT display](https://store.rakwireless.com/products/240x320-pixel-full-color-tft-display-with-touch-screen-rak14014). If water levels or supply water pressure reaches critical values, an alarm is issued using the [RAK18001 Buzzer](https://store.rakwireless.com/products/wisblock-buzzer-module-rak18001). The touch functionality of the [RAK14014 240x320 pixel TFT display](https://store.rakwireless.com/products/240x320-pixel-full-color-tft-display-with-touch-screen-rak14014) is used to cancel the alarms.

No LoRa or LoRaWAN is used in the display application, only WiFi.
The sensor data used is sent over LoRaWAN from the collecting devices to a local LoRaWAN server (Chirpstack on a RPi4) through a RAKwireless gateway [RAK7268V2 WisGate Edge Lite 2](https://store.rakwireless.com/products/rak7268-8-channel-indoor-lorawan-gateway) Gateway. The InfluxDB database is installed on the same RPi4 as the LNS.

