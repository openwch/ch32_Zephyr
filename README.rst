WCH CH32 Zephyr
===============

Overview
--------

This repository is a downstream distribution of the `Zephyr RTOS`_ that adds
support for WCH CH32 RISC-V microcontrollers. It provides the SoC port, board
definitions, drivers, devicetree bindings and the WCH HAL integration needed to
build Zephyr applications for CH32 devices.

CH32-specific changes are maintained here. Generic Zephyr changes should be
submitted to `zephyrproject-rtos/zephyr`_. The CH32 port is being gradually
upstreamed.

.. _Zephyr RTOS: https://www.zephyrproject.org/
.. _zephyrproject-rtos/zephyr: https://github.com/zephyrproject-rtos/zephyr

Supported hardware
------------------

SoCs
~~~~

* CH32V003, CH32V006
* CH32V103
* CH32V203, CH32V303, CH32V305, CH32V307
* CH32H417 (dual-core: V3F waker + V5F)

Boards
~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 38 42 20

   * - Board target
     - Board
     - Notes
   * - ``ch32v003evt``
     - CH32V003 EVT
     -
   * - ``ch32v003f4p6_dev_board``
     - CH32V003F4P6 development board
     -
   * - ``ch32v006evt``
     - CH32V006 EVT
     -
   * - ``ch32v103evt``
     - CH32V103 EVT
     -
   * - ``ch32v203c8t6evt``
     - CH32V203C8T6 EVT
     -
   * - ``ch32v303vct6_evt``
     - CH32V303VCT6 EVT
     -
   * - ``ch32v305f_evt_r0``
     - CH32V305F EVT R0
     -
   * - ``ch32v307v_evt_r1``
     - CH32V307V-EVT-R1
     - RAM variants: ``/ch32v307/ram_64k``, ``ram_96k``, ``ram_128k``, ``ram_192k``
   * - ``ch32h417evt/ch32h417/v3f``
     - CH32H417EVT (V3F waker)
     -
   * - ``ch32h417evt/ch32h417/v5f``
     - CH32H417EVT (V5F)
     -

Features
--------

The port includes drivers for:

* GPIO and pinctrl (AFIO)
* USART/UART, including the SDI console
* I2C, SPI, PWM
* ADC (CH32V00x, CH32V30x and CH32H417)
* DMA, watchdog, timer
* Ethernet (CH32V307)
* Clock control and reset
* Entropy

Getting started
---------------

1. Install the Zephyr SDK (0.16.9 or later) with the RISC-V toolchain.

2. Create a west workspace from this repository:

   .. code-block:: console

      west init -m https://github.com/qiyongshuang/ch32_Zephyr.git ch32-workspace
      cd ch32-workspace
      west update

3. Build and flash an application:

   .. code-block:: console

      west build -b ch32v307v_evt_r1 samples/hello_world
      west flash

   For the CH32H417EVT dual-core board:

   .. code-block:: console

      west build -b ch32h417evt/ch32h417/v5f samples/hello_world
      west build -b ch32h417evt/ch32h417/v3f samples/hello_world

4. List all supported boards:

   .. code-block:: console

      west boards

Repository layout
-----------------

.. code-block:: text

   boards/wch/                 board definitions
   soc/wch/                    SoC support
   drivers/                    CH32 peripheral drivers
   dts/riscv/wch/              devicetree
   zephyr/modules/hal_wch/     WCH HAL integration

Recent changes
--------------

* CH32H417 ADC driver and devicetree binding.
* CH32V307 ADC, I2C, SPI and PWM board support.
* CH32H417EVT V3F/V5F board targets.

Contributing
------------

See ``CONTRIBUTING.rst``. Bug reports and pull requests are welcome.

License
-------

This project is licensed under the Apache-2.0 license. See ``LICENSE`` and
``README.license`` for details. Imported components may carry other licenses.

Links
-----

* `Zephyr documentation <https://docs.zephyrproject.org/>`_
* `WCH <https://www.wch-ic.com/>`_
* `openwch/ch32_Zephyr <https://github.com/openwch/ch32_Zephyr>`_