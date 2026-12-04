Contributing to CH32 Zephyr
===========================

Thanks for your interest in improving CH32 support in Zephyr.

Where to contribute
-------------------

This repository is the WCH CH32 downstream of Zephyr:

https://github.com/qiyongshuang/ch32_Zephyr

* CH32-specific changes (SoC, boards, drivers, devicetree, HAL integration)
  should be submitted here.
* Generic Zephyr fixes should go to the upstream project:

  https://github.com/zephyrproject-rtos/zephyr

Workflow
--------

1. Fork this repository.
2. Create a topic branch from ``main``.
3. Make your changes.
4. Build and test the affected boards.
5. Commit your changes with a ``Signed-off-by`` line.
6. Open a pull request against ``main``.

Commit messages
---------------

Use a subsystem prefix and a short summary, followed by an optional body and
the DCO sign-off:

.. code-block:: text

   drivers: adc: wch: add CH32H417 ADC driver

   Add a 12-bit ADC driver for the CH32H417 SoC.

   Signed-off-by: Your Name <you@example.com>

Every commit must contain a ``Signed-off-by`` line certifying the Developer
Certificate of Origin (DCO). Use ``git commit -s`` to add it automatically.

Coding style
------------

* Follow the Zephyr coding style.
* Run ``scripts/checkpatch.pl`` on your patches.
* Format C sources with ``clang-format`` using the repository ``.clang-format``.
* Every new file must start with an SPDX license identifier.
* Devicetree bindings must follow the Zephyr binding conventions.

Adding a board or driver
------------------------

* Boards go under ``boards/wch/<board>`` with a ``board.yml``, devicetree,
  defconfig and documentation.
* Drivers go under the matching ``drivers/<class>`` directory, with a Kconfig
  entry, a devicetree binding under ``dts/bindings/`` and an entry in
  ``MAINTAINERS.yml``.
* Update the board ``.yaml`` ``supported`` list when you add a peripheral.

Testing
-------

Build the boards affected by your change, for example:

.. code-block:: console

   west build -b ch32v307v_evt_r1 samples/hello_world
   west build -b ch32h417evt/ch32h417/v5f samples/hello_world

Run ``twister`` for the affected platforms:

.. code-block:: console

   ./scripts/twister -p ch32v307v_evt_r1

Reporting issues
----------------

Open a GitHub issue and include:

* the board target;
* the commit you tested (``git rev-parse HEAD``);
* the build command and the full build log;
* steps to reproduce the problem.

License
-------

By contributing, you agree that your contributions are licensed under the
Apache-2.0 license, unless a file explicitly states otherwise.