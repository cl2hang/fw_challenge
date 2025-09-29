# FW-Challenge

My take-home interview project. It's a small, production-flavored Zephyr application that samples a “battery voltage” channel on a Nordic DK, exposes readings over BLE, persists a counter across reboots, and is configurable at runtime and at build time.

## Deliverables

Here are a list of deliverables as required:

* __source code__: see the __app__ folder.
* __DTS overlays__: see the __app\boards__ folder.
* __Kconfig__: see __Kconfig__, __prj.conf__ and __overlay_ble.conf__ in the __app__ folder.
* __Kconfig (app menu): see __docs__ folder.
* __ztests__: see folders __tests\ztest_app_config__ and __tests\ztest_ble_codec__.
* __screen captures__: a video of system running boot logs showning notification toggling with button click; a video of running with native-sim in the commandline environment; Kconfig app menu screenshot. See __docs__ folder for detail.

__Correction__: due to the file size, the video of firmware running on native_sim is available on [here](https://drive.google.com/file/d/1NVA9mYdKYvTYork-yMGs31dmLUVOWLED/view?usp=share_link) on Google Drive.

## Build & Run Steps

This project has been tested during development on both boards __Ezurio BL652 DVK__, __Seeed XIAO nRF52840__, and the POSIX simulator __Native Sim__. The boards supported (but not yet tested) are __Nordic nRF52840 DK NRF52840__ and __Nordic NRF5340 DK NRF5340 Application__. 

The IDE for development is __VS Code__, and the toolchain and SDK are both __NCS3.1.0__. Please follow the instuctions [here](https://docs.nordicsemi.com/bundle/ncs-latest/page/nrf/installation.html) to set up the IDE, as well as the corrrect toolchain and SDK.

Once the IDE environment is ready, we can open the project folder as an existed NCS application, the add a build configuration according to the supported board chosen. To support BLE, an __overlay config__ named _overlay_ble.conf_ should be included as the __Extra Kconfig fragment__.

To build and run the application, the __app__ sub-folder should be used. To run the __ztest__ suites, choose either __tests\ztest_app_config__ or __tests\ztest_ble_codec__ as the top folder. 

Notably, we can only build and run the code on __native_sim__ on an Linux system. Also, not all features are supported when the firmware is running on __Native Sim__. The features not supported (or configured) include BLE, button, PWM LED, WDT, _etc._

## Key Implementation Features

### 1. Device Tree Choices

An device tree overlay is presented in the __app\boards__ sub-folder for all the boards supported. For each overlay, the peripheral components are chosen at a preference of availability. The includes ADC (__&adc__ for most boards), button (__&button_0__ mostly), PWM LED (mostly __&pwm_led0__), _etc._

For ADC (or ADC Emul), an only channel named __channel@0__ is created. For some boards, the missing components are added, such as __pwm_led0__ for __bl652_dvk__, a button (using GPIO0.28) for __xiao_ble__, _etc_.

What's more, a custom node named __app__ is introduced in each overlay, with 3 properties as __sample-interval-ms__, __voltage-threshold-mv__, and __enable-ble__.

### 2. Kconfig Symbols and Precedence Policy

A few custom Kconfig symbols are introduced in __app\Kconfig__. Some of them contradict with the properties defined in the device tree overlay.

Implemented in the header file __app\include\app_cinfig.c__, here is the __precedence policy__ we are using once such conflicts exist. _The device tree definition will have a higher precedence than Kconfig given that the latter is more application oriented but the former is more board specified_. That is to say, the Kconfig definition is for a more general purpose, but the device tree definition is more specific according to the chosen hardware platform.

### 3. BLE GATT Service & Characteristics Design

The custom service is named as __FCS__ (_abbr_ of Fw-Challenge Service). 

As implemented in __app\src\ble.c__, and UUIDs defined in __app\include\app_uuids.h__, the GATT service and characteristics are designed as follows.

* GATT Service: __FCS__ (uuid: 56435452-0000-0001-435A-46774368616E)
* Characterisitc #1: __voltage_mv__ (uuid: 56435452-0001-0001-435A-46774368616E), __readable__, __notifiable__.
* Atrribute Profile (CCC): __readable__, __writable__.
* Characterisitc #2: __voltage_mv__ (uuid: 56435452-0001-0001-435A-46774368616E), __readable__, __notifiable__.

Here, the UUIDs are kind of designed randomly, but with the 2nd section for the index of characteristcs, and the 3rd section for service index.

The CCC profile above is writable, it is used (_e.g._, through a client app __nRFConnect__) for enabling / disabling the notification of _voltage_mv_ on the client's side. On the device side, Clicking the device button will have a similar effect.

### 4. Persistent Settings in NVS

A variable named __sample_count__ is kept in NVS. It is loaded into memory once the system is restarted, and will be updated are persisted for each round of data sampling. 

See __app\src\nvs_persist.c__ for the implementation detail.

### 5. Power Saving Consideration & Measures

Try to avoid using a busy-loop, so that the system can have more chance entering the different level of lower power consumption modes automatically.

For this reason, we choose to use PWM LED instead of a thread controlling the different patterns of LED blink, and schedule a delayable work for the periodic data sampling.

Also, __PM device suspend/resume__ of ADC are implemented so that the ADC is in a suspended state whenever it's not used.

### 6. Watchdog

Watchdog is implemented (see __app\src\watchdog.c__) to guard the system running. So far, the only issue that needs watchdog's help is the continuous BLE advertising. It is restarted each time after a BLE connection session.

In case BLE advertising fails to start, the system will not be accessible through BLE anymore. This is when the watchdog is needed to trigger a system reset.

 
## Discussion

Some other topics during the firmware development also deserves discussion.

### 1. PWM LED vs LED

I did consider which one to use for some time, but eventually chose PWM LED. In this way, I don't need an extra thread to control the LED state. But, a shortcoming of PWM LED is that, it seems the blinking frequency has to be quite high for both boards I have, as low as about 4Hz. So I have to use a __PWM calibration__ process to determine the best blinking frequency for both slow pattern and fast pattern. Unfortunately, the LED still blinks too fast. 

I don't have time to reimplement this function with normal LED (using GPIO pin to control the LED state). But, the idea will be as follows. First, I will need a dedicated thread for the LED control. Some __events__ should be introduced to notify the thread to launch different LED patterns (slow, fast, double blink). The events should be triggered in the delayable works of data sampling.

### 2. Button Debounce

It looks unnessary to do any button debounce for the development boards I have. But, I still added a similar approach in __app\user_btn.c__ to prevent a continuous clicking of the button. Any such continuous pressing will be treated as only a single button click.

### 3. BLE Codec

Both characteristics are not writable, so that it seems unnecessary to decode a byte array to uint32_t, as well as the interval range check (100~60000ms) for BLE. But, the Little Endian codec and sample interval check functions are still implemented in __app\app_util.c__. Their test cases are presented in __tests\ztest_ble_codec\src\main__.

### 4. DTS Bindings

DTS bindings are needed for detecting DT_PROPs for DT_NODE. Such a binding can be found at __dts\bindings\app,config.yaml__. Such a binding is duplicated in __tests\ztest_app_config__  since it seems the __DTS_ROOT__ option in the CMakeLists.txt of the test folder does not work.

### 5. overlay-ble.conf

Instead of the suggested _overlay_no_ble.conf_, I chose to use __overlay_ble.conf__ as the overlay config. Once this config is not used, a firmware without BLE support should be built. And the BLE library, as well as the code in __app\src\ble.c__, will be ignored.

### 6. NCS 3.1.0 vs NCS 3.1.1

When starting the development, NCS 3.1.1 (the latest toolchain / SDK) was my choice. Until I met some strange issues with BLE advertising, I then started to downgrade it to NCS 3.1.0.

Maybe this issue is not for all boards, but BLE advertising cannot be started successfully (error code: -22) for the __bl652_dvk__ board I have. This cost me quite some time to figure out the reason.

### 7. Native-sim

This is the 1st time that I am using native-sim. My previous work experience are all on the target boards directly. So the first challenge for me is that __I don't have a Linux system and cannot run native-sim directly in VS Code__. I have to install a WSL subsystem on my PC, so that I can at least run native-sim in a commandline environment.

### 8. My Time Management

I started my work on Friday, implemented most of the functions that day. On Saturday, I got all the code refactored and improved, and all functions were implemented. On Sunday, I devoted all my efforts on native-sim and ztests. In Monday morning, my work is on documentation and the various delivarables. 

### 9. Regard the Plagiarism & AI policy

I referred a lot open documents. Most are the Zephyr documentation, samples, source code, and a few Youtube videos. I did not use the AI assistance intentionally. Of course, there's always an "AI Overview" after a Google search. I did have a look at the content for a few times, especially when I want to quickly understand native-sim but could not get enough open resouces promptly. If it counts, this is the only chance that I have an access to AI.
  
## Acknowledgement


Great gratitude for the interview opportunity and your time and effort in reviewing my work! Please feel free to contact me if you have any question about the project or encounter any issue when building and running the firmware. 
