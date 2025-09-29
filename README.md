# NRF52_Zephyr_Base_Drivers
Here, we will be taking a closer look of how Zephyr is using its own macros to run some of the most basic peripherals (gpios, timers, console readout) on the nrf52.

We will be using a custom board definitions, albeit they will all be directly compatible with the nrf52840DK devboard, thus no need for any other hardware but the DK board.

## General description
### On macros
Macros are the bread and butter of Zephyr to the point that handling them is called “macro magic” within Zephyr circles. Using them well is a make or break of any Zephyr project.

Think HAL for ST but much more streamlined and generalised across multiple different platforms. It is also a lot more agnostic to coding errors which of course makes for a nasty process of setting them up. One reaaalllly has to know, where to look to know if something is amiss and even then, it might be a blur what needs to be done.

Anyway, what is there to know about macros?

#### CAPITAL or non_capital?
In general, macros can be “static” or “dynamic” in a sense that they need to be called as static macros – before the loop – or dynamic – within the loop.

The difference between two is indicated by the lettering: static ones are always CAPITAL letters, while dynamic ones are small letters. This should help us defining, in which section do we need to call which macro.

An example for static macros would be the extraction of device handles from the devtree or the definition of RTOS elements, such as threads. A dynamic macro on the other hand would be a specific action we want our driver to do, such as toggling a pin.

#### _dt or not _dt?
Macros can be “_dt” macros or normal macros (“_dt” indicates “devtree”). Technically speaking, the two macros will eventually do the same thing, albeit the data they must be fed will be different.

“_dt” macros demand a specific “_dt”-style handle to nodes, while normal ones may take only a simple device handle. In reality, a “_dt” handle is going to include the simple device handle, albeit only as an element within its struct – a struct within a struct. For example, “gpio_dt_spec” struct will hold the devtree handle for a gpio, where the “port” element will be the device handle for the GPIO driver controlling the pin. We could extract the same “port” information by calling the “DEVICE_DT_GET” macro instead on the node, though the output will only be a “device” handle, and not the “gpio_dt_spec” struct.

ALLWAYS check what type of handle a macro needs and what type of handle you are actually extracting from the node!

Also, check if the extraction is through alias or proper node name! The two ARE NOT the same.

(We technically have a lot of redundancy in how we extract data from a node and each version will have a compatible macro. Mixing them up will not result in an error though but we won’t have any proper results. The redundancy is partly due to how “dt” sections did not exists in older Zephyr versions.)

#### Macro-in, macro-out
Sometimes, macros demand an entire struct as an input which struct will have to be defined as a static variable prior to the macro being called.

Other times, the macro will take only a name as input and then define that name AS the handle for the device driver by itself without doing any prior variable definition. An example for this would be the setup for “gpio_init_callback()” macro, which takes a pre-defined static “gpio_callback” struct as input, while the “K_TIMER_DEFINE” will take only the name of the timer and then define the timer with that name. Sometimes, the macro’s return value will be what we need to take and use, such as with “GPIO_DT_SPEC_GET”.

All in all, we must be very cautious of what we need to feed the macro and what we end up extracting from it. ALLWAYS check this before using a macro! And ESPECIALLY be specific about where the macro demands a pointer and where a variable/constant!

#### Macro returns
Macros will fill their respective structs with values that we can then investigate for output.

At the same time, they will also return values directly, that is, a “0” if they have successfully executed their task and a negative value if they have failed.

Unfortunately, the value of the negative will not tell you, why the macro was throwing the error, nor have I found an error description yet. At any rate, negative return value for the macro is BAD NEWS and means that it was not set up properly.
Of note, the error messages can be various, such as “-EIO” for “I/O error” and “-ENOSYS” for “System error”, though I am not sure what the difference will be between them from a practical point of view.

### Zephyr mannerisms
After playing around, I have noticed another few things regarding Zephyr that I wish to share here.

#### No more blocking?
I sometimes use rudimentary “while()” style conditional forever blocks/mutexes in my super loops if I want to avoid delay functions.

In Zephyr, I have found that these aren’t working anymore. To be more precise, blocking using a “while()” loop doesn’t seem to work if the release comes from an ISR – say, waiting for a variable to change by a driver executing an action. We get permanently blocked despite the variable actually changing value in the ISR.

Now, I am not sure about what the source of this is, though it may be since we are running threads all the time even if we have just defined one super loop (I saw many hints of this within the Zephyr documentation). Thinking back to FreeRTOS, this would mean that external static variables are not going to be updated between ISR handlers and threads – i.e., static variables would not be thread secure.

Anyway, my point is that certain solutions that might have been relied on for a quick and dirty way to sort a problem may not be applicable when using Zephyr. We are forced to be efficient.

One way to get around this issue is by staying non-blocking in our code all the time.

The other alternative would be to use Zephyr RTOS mutexes or semaphores even when we otherwise aren’t running an RTOS. I will explore this in another project.

#### Threading the needle
Closely related to the issue above is the question of non-blocking macros.

It is not even fun to note, how many times I have been burned by my in-built assumption that whatever is being executed by a Zephyr macro that would take time, it would execute before it will be attempted to be executed a second time.
That is ABSOLUTELY NOT the case!

Since everything is (seemingly) running in threads and everything is governed by interrupt routines, it is perfectly plausible to continuously overwrite our, say, I2C TX macro by the exact same I2C TX macro when running a loop, resulting in either the same byte being put on the bus or nothing at all.

In other words, the peripherals are “blocking” that they need time to execute what we demand them to, but Zephyr is not “blocking” and would happily overrun the peripheral with new commands before the old one would be executed. No obvious execution errors would come up when execution overrun occurs though.

It is thus very good practice to always check a macro’s return value for indications of errors. Subsequently, “while(macro’s-return-value != 0)” can be used to delay code execution until the macro finished its action. Mind, this will block the thread and NOT put it to sleep as it should be done. I only suggest doing this if it is absolutely necessary, say, within the setting up phase of your device.

#### Abyss under the macro hood?
Zephyr becomes the more convenient the more one gets accustomed to its macros. Yet, I can already notice some limitations that may become an issue.

One such matter worth noting is that using macros to set up certain peripherals (a timer, for instance) will not give us the option to physically know on which peripherals we are running within the SOC. In case of the timer example for our nrf52, this isn’t an issue since we have five equally capable timers, but this could be an issue when using any of the ST devices where certain timers don’t have access to all capabilities/triggers/enables/PWM.

Anyway, what I want to say is, tread lightly when using macros not to accidentally lock down resources that would be needed somewhere else instead.

#### Get some sleep
Pretty much all example code I have come across during my research of Zephyr have had some form of sleep in the super loop, often times only having said sleep in there and nothing else. I think that those are there to somewhat deal with the problem mentioned above: that we are not blocking any code any time ever.

It may also be that Zephyr simply does not like when our super loop is empty. This practically means that we must give our code some room to execute, otherwise it will just constantly reset itself.

#### Dts problems on DKs?
Another issue I have noticed that sometimes GPIO definition in the dts file just being ignored. As I mentioned in my previous Zephyr project, I assumed that this was due to importing the DKs original devtree as a template and there indeed going custom with our board solved the issue. Going further though, I did notice that certain GPIO outputs just straight up refuse to work on the DK board as drivers for external LEDs. Now, this might be related to the DKs schematic, though I haven’t seen any obvious note on that. It can also be a build problem, i.e. me mucking something up royally.

Anyway, I just want to flag this just in case it comes around for someone else as well.

#### To console or not to console
When using uart0 on virtual port, it sometimes does not work when flashing the code. The message does not come through. Compiling to another board (so, using the original DK dts files, not the custom v3 one I made) repairs the problem.

Disabling uart in the dts, flash and then re-enable it flash seems to be the way to break it regularly.

Likely reason for this is that a “full pristine build” as VS Code calls it, does not always occur when we simply “flash” the code into the board, meaning that we will end up with a Frankenstein build that will not work properly.

It is ALLWAYS recommended to do a full rebuild, albeit that does take a lot of time to pull off…

## To read
Macro information can be searched here:

[Zephyr API: Introduction](https://docs.nordicsemi.com/bundle/zephyr-apis-latest/page/index.html)

## Particularities
I will be sharing some macro magic in the repo with the appropriately calibrate board files. Below I am sharing a bit of explanation for each driver use case.

### Debugging
We activate debugging by building the project for debugging (selected in the build configuration). When done, we will have access to do a “Debug” alongside “Flash” and “Build” within the actions section of the SDK.

How debug is used then is mostly the same as what we are used to using STM32 IDE where we can see the value of variables, state of peripherals, activities going on in threads and of course, the memory map in the “NRF debug” panel (where the “terminal” and “com” port is displayed).

Anyway, the elements above are quite standard. There are some slight differences with Zephyr debugging though compared to ST. One such thing is the option to use conditional breakpoints, which are useful when we want to add a breakpoint within a loop (i.e., the breakpoint will be activated only when, say, the loop’s counter has reached a certain value). Another thing is to debug in “halt” mode, that is, the CPU is stopped when run is paused/blocked, and “monitor” mode, which allows critical time sensitive elements to execute even when the code execution is paused. This latter is crucial for debugging BLE since if the timing is missed there, the entire communication will collapse and crash the code. Monitor mode must be enabled within Kconfig as well as the VS Code extension. We won’t be using it yet and will stay in halt mode for the time being.

Of note, debugging will be done in a separate thread.

Of note-of note, optimization for debugging will add extra code elements to the build and thus will be chunkier than just doing a normal build. Keep this is mind if memory consumption may become an issue (i.e., hello stack overflows).

Other important things to remember is that the build log will run through the terminal giving (sometimes coloured, sometimes blank) indications on where and what failed during a build – if at all. This makes it easier to track a problem with a build. Lastly, in case fatal errors come around even before the Zephyr kernel could fire up, one can set up core dump and inspect the dump files for error messages, albeit I am yet to make use of this.

### Button polling (blinky_button_custom)
To start, we will do a simple modified blinky using our custom board definition. The modification will come from button pushes where, with the button pushed, we will change the blinking speed. Luckily, we don’t need to do much extra work compared to what has been done with the blinky, we merely need to add two more GPIOs in the dts files and then define them as inputs instead of outputs. We will use the “gpio_pin_get_dt()” macro to read out the button values.

Code section: we are changing the blinking speed depending on what the button values are.

Board type: custom board v2

### Timer (blinky_button_timer_custom)
Timers are defined using the K_TIMER_DEFINE() macro. The macro takes the name of the timer (the handle), the expiry function – the callback of the timer – and the stop function – the function to be executed upon stopping the timer. The functions then need to be defined each. If no function is used, we can just add a NULL pointer. We start the timer using the k_timer_start() macro, which takes the name of the timer, the duration and the period of the timer as parameter. The duration parameter will actually define the delay of the timer to fire the first time. Mind, the timers are ISR based, so the callback function will actually be running a hardware interrupt.

Code section: we replace the sleep and the LED toggle with a timer that will do the toggling for us. The toggling will be done once the timer ticks over once, so we have “K_FOREVER” on the period. The code itself is non-blocking to avoid permanently blocking the execution (see above).

Board type: custom board v2

### Button push using an ISR (blinky_button_isr_timer_custom)
We have already done the button push using polling, now we will do interrupts. We will use the “gpio_pin_interrupt_configure_dt()” macro to activate the interrupt on the buttons. The callback information will be stored in a “gpio_callback” struct, which we will need to define for our specific ISR. This struct is then fed into the “gpio_init_callback()“ with the callback function for the ISR as well a masking removal section for the pin to fill up the struct with relevant information. The struct is then attached to the appropriate port using “gpio_add_callback()” or “gpio_add_callback_dt()”. Calling the dt version on the gpio_dt handle is the same as calling the non dt version on the “port” element – the device - of the gpio_dt handle.

Code section: we have removed the polling of the button states and use ISRs and callback to indicate a button push. We change the timer period depending on which button was pushed.

Board type: custom board v2

### Console interaction and logging (blinky_button_isr_timer_log_custom)
Printk: this is the basic print function for Zephyr. It must be included as a header file in main.c plus must be allowed CONFIG_CONSOLE and CONFIG_UART_CONSOLE to uart to console driving. Defconfig file carried over enables them already, though if forgotten there/if removed by mistake, must add them to the proj.conf.

uart0 must be enabled and configured in the board dts file or within an overlay (within my original one board from the first repo, it was already configured, just disabled) to make console writing work. We are not going to configure uart0 though, just carry over what was left of it when we defined the first original custom dts file (remember, we didn’t erase that from the original DK dts file). To give an explanation on why this is to be done (i.e. to run uart0), it is actually pretty simple: even though we are programming through SWDIO and SWCLK lines, the actual programming interface optionally also includes a serial uart line that will carry the console communication. If we don’t need to use it, we still will be able to program up our custom board but we won’t have console feedback through the Segger probe (see previous repo on what Segger does). On the DK board, the programming uart is hard-wired to be on pins P0.06 and P0.08, thus we need to use those.

The “chosen” section in dts is where we define uart0 as the console serial. That what will funnel any console communication to the uart0 output.

Baudrate and other parameters must match between serial port setup in VScode and the device.

(Of note, we could use another uart peripheral to do the console communication of course, but then we will have to assign the P0.06 and P0.08 pins to that peripheral AND change the “chosen” assignment from uart0 to the other uart...a bit too complex for my taste here. We will do full peripheral calibration in the next repo...)

We have no macros for printk.

Log: add config_log to kconfig project file. We have a macro “LOG_MODULE_REGISTER()” which takes in a module name parameter (technically, the name of the app) and the severity of the message to be logged on screen. We can then select the message according to severity using some “LOG_XXXX” macros. The message written on the console then shows in which module we have the logging happening plus a millis-style timer. Kconfig can be used to configure the logging module, remove colours, for instance. Unlike printk, logging is done is a separate thread.

Code section: we have added a printk and a log to both of our blink modes from above. We also have added a small delay at the end of the superloop so it won’t just run empty when there is nothing to do. It will instead go to sleep. Not having that sleep in there will block the uart from publishing to the terminal.

Board type: custom board v3

### Board versions
We will have different board versions for each project above. Even though they are building on each other, I recommend using the designated custom board definition for each project element since it should very much help with understating what is going on.

Just as a note, the boards are the following:
-	v1: custom version of a simple blinky with one button, used in the previous repo
-	v2: added a second button to control the LED blink
-	v3: added console communications

(v2 version is used for multiple project elements since the hardware is not changed, only the functions it is driven by.)

## User guide
A short description on what is going on in each project elements was provided above.

As mentioned, the shared codes are for the boards and the main.c. Build the main for the indicated board and the project should run.

## Conclusion
Here we have implemented some basic drivers using Zephyr. Next we will do the com peripherals.

