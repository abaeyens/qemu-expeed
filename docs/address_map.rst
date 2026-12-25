Expeed 6 address map
====================

The physical address map of the Expeed 6 as seen by its Cortex-A7 cores.

Address block names follow their current best estimate.
A question mark ("?") denotes unsure guesses,
"unknown" marks blocks that the firmware accesses but we don't know their function,
and "unused" marks blocks that haven't yet been observed to be in use.
The emulated behavior differs in a few places, see `Emulator deviations`_.

Overview
--------

.. list-table::
   :header-rows: 1
   :widths: 20 15 65
   :class: right-col2

   * - start
     - size
     - contents
   * - :addr:`0x00000000`
     - 64 MiB
     - `NOR flash (alias)`_
   * - :addr:`0x04000000`
     - 4 MiB
     - `On-chip memory, system peripherals and GIC`_
   * - :addr:`0x04400000`
     - 188 MiB
     - unused
   * - :addr:`0x10000000`
     - 64 MiB
     - `NOR flash`_
   * - :addr:`0x14000000`
     - 192 MiB
     - unused
   * - :addr:`0x20000000`
     - 64 MiB
     - `Memory system, sensor, imaging and display`_
   * - :addr:`0x24000000`
     - 64 MiB
     - `Codecs and image engines`_
   * - :addr:`0x28000000`
     - 64 MiB
     - `Storage and USB`_
   * - :addr:`0x2c000000`
     - 64 MiB
     - `Low-speed peripherals`_
   * - :addr:`0x30000000`
     - 256 MiB
     - unused
   * - :addr:`0x40000000`
     - 3 GiB
     - DRAM and the DualEngine link window, see `Notes`_

NOR flash (alias)
-----------------

.. list-table::
   :header-rows: 1
   :widths: 20 15 65
   :class: right-col2

   * - base
     - size
     - block
   * - :addr:`0x00000000`
     - 64 MiB
     - NOR flash (alias)

On-chip memory, system peripherals and GIC
------------------------------------------

.. list-table::
   :header-rows: 1
   :widths: 20 15 65
   :class: right-col2

   * - base
     - size
     - block
   * - :addr:`0x04000000`
     - 32 KiB
     - boot ROM [#f1]_
   * - :addr:`0x04008000`
     - 4 KiB
     - on-chip SRAM
   * - :addr:`0x04009000`
     - 2332 KiB
     - unknown
   * - :addr:`0x04250000`
     -
     - IPCU 0 (IPCU_0..15)
   * - :addr:`0x04251000`
     -
     - XDMAC (FASP_XDMAC_0..3)
   * - :addr:`0x04264000`
     -
     - clock/PLL control
   * - :addr:`0x04266000`
     -
     - system counter
   * - :addr:`0x0426c000`
     -
     - watchdog (WATCH_DOG_TIMER)
   * - :addr:`0x0426f000`
     -
     - external-interrupt controller (EXT_INT_0..15)
   * - :addr:`0x04280000`
     -
     - system control / clock gates
   * - :addr:`0x04281000`
     -
     - clock and reset generator
   * - :addr:`0x04282000`
     -
     - GPIO
   * - :addr:`0x04287000`
     -
     - event FIFO (PMU)
   * - :addr:`0x04294000`
     - ≥ 16 KiB
     - core C memory ?
   * - :addr:`0x04300000`
     -
     - GIC (GIC-400, GICv2)

.. rubric:: Footnotes

.. [#f1] Boots from the other Expeed.
         Holds a 1 KiB program that runs with base :addr:`0x0`,
         sets up the DualEngine link,
         and then executes the code the other Expeed provides.
         Looks unused on the Z 6II.

NOR flash
---------

.. list-table::
   :header-rows: 1
   :widths: 20 15 65
   :class: right-col2

   * - base
     - size
     - block
   * - :addr:`0x10000000`
     - 64 MiB
     - NOR flash

Memory system, sensor, imaging and display
------------------------------------------

.. list-table::
   :header-rows: 1
   :widths: 20 15 65
   :class: right-col2

   * - base
     - size
     - block
   * - :addr:`0x20000000`
     - 64 KiB
     - unused
   * - :addr:`0x20010000`
     -
     - MXIC interconnect
   * - :addr:`0x20016000`
     - 4 KiB
     - DRAM address windows
   * - :addr:`0x20017000`
     - 36 KiB
     - unused
   * - :addr:`0x20020000`
     -
     - DDR controller + PHY, channel 0 (SDI_0)
   * - :addr:`0x20040000`
     -
     - DDR controller + PHY, channel 1 (SDI_1)
   * - :addr:`0x20060000`
     - 16 KiB
     - sensor interface SIF_0..2
   * - :addr:`0x20064000`
     - 16 KiB
     - sensor interface SIF_3..7
   * - :addr:`0x20068000`
     - 16 KiB
     - sensor :doc:`frontend` and pin-change groups (PPC_0..4)
   * - :addr:`0x2006c000`
     - 16 KiB
     - unused
   * - :addr:`0x20070000`
     -
     - IDMAC_0/1
   * - :addr:`0x20100000`
     -
     - IIP image processor
   * - :addr:`0x20130000`
     - 64 KiB
     - DualEngine link (LLI)
   * - :addr:`0x20140000`
     -
     - display engine (DSI, HIF, LCD, MIF)
   * - :addr:`0x20160000`
     -
     - HDMI
   * - :addr:`0x20180000`
     - 8 KiB
     - GEVG vector-graphics engine
   * - :addr:`0x20182000`
     - 120 KiB
     - unused
   * - :addr:`0x201a0000`
     -
     - MPO ?
   * - :addr:`0x20200000`
     - 6 x 4 KiB
     - ISP stage array (TM, MVD, DAFI, SFLT, RAW, RAWRS)
   * - :addr:`0x20206000`
     - 1512 KiB
     - unused
   * - :addr:`0x20380000`
     - 2 x 256 KiB
     - :doc:`mipu` (image develop), 2 channels (MIPU_0/1)
   * - :addr:`0x20400000`
     - 60 MiB
     - unused

Codecs and image engines
------------------------

.. list-table::
   :header-rows: 1
   :widths: 20 15 65
   :class: right-col2

   * - base
     - size
     - block
   * - :addr:`0x24000000`
     - 6 x 4 KiB
     - IIP LUT RAMs ?
   * - :addr:`0x24006000`
     - 40 KiB
     - unused
   * - :addr:`0x24010000`
     - 4 KiB
     - IIP histogram ?
   * - :addr:`0x24011000`
     - 60 KiB
     - unused
   * - :addr:`0x24020000`
     -
     - IPU image/DMA engine
   * - :addr:`0x24060000`
     -
     - IPCU 1: core B control (DSP_0..2)
   * - :addr:`0x24070000`
     -
     - H.264 encoder (H264)
   * - :addr:`0x24072000`
     -
     - JPEG codec (JPEG_CODEC)
   * - :addr:`0x24073000`
     -
     - JPEG encoder (JPEG_ENC)
   * - :addr:`0x24074000`
     - 2 KiB
     - MXIC configuration window
   * - :addr:`0x24074800`
     - 65070 KiB
     - unused

Storage and USB
---------------

.. list-table::
   :header-rows: 1
   :widths: 20 15 65
   :class: right-col2

   * - base
     - size
     - block
   * - :addr:`0x28000000`
     -
     - bus region enables
   * - :addr:`0x2a100000`
     -
     - SD_0 host
   * - :addr:`0x2a200000`
     -
     - SD_11 host
   * - :addr:`0x2a800000`
     -
     - PCIe outbound window
   * - :addr:`0x2a900000`
     -
     - PCIe root complex (PCIE_*)
   * - :addr:`0x2aa00000`
     -
     - USB
   * - :addr:`0x2b000000`
     -
     - card detect (CD)
   * - :addr:`0x2b100000`
     -
     - USB control
   * - :addr:`0x2b200000`
     -
     - PCIe glue

Low-speed peripherals
---------------------

.. list-table::
   :header-rows: 1
   :widths: 20 15 65
   :class: right-col2

   * - base
     - size
     - block
   * - :addr:`0x2c000000`
     - 64 KiB
     - unused
   * - :addr:`0x2c010000`
     - 8 KiB
     - TIMER_0..11
   * - :addr:`0x2c012000`
     -
     - ADC ?
   * - :addr:`0x2c015000`
     - 3 x 32 B
     - up/down counters (UPDN_COUNTER_0..2)
   * - :addr:`0x2c015060`
     - 12192 B
     - unused
   * - :addr:`0x2c018000`
     - 4 x 4 KiB
     - I2C_0..3
   * - :addr:`0x2c01c000`
     - 16 KiB
     - unused
   * - :addr:`0x2c020000`
     - 2 x 64 KiB
     - HDMAC, 2 units of 8 channels
   * - :addr:`0x2c040000`
     -
     - IPCU 2: core C control (TL4_0/1)
   * - :addr:`0x2c080000`
     - 2 x 256 B
     - audio interface (AUDIO_IF_0/1)
   * - :addr:`0x2c080200`
     - 65024 B
     - unused
   * - :addr:`0x2c090000`
     -
     - UART_0..2
   * - :addr:`0x2c0a0000`
     - 11 x 256 B
     - SIO_0..10
   * - :addr:`0x2c0a0b00`
     - 62720 B
     - unused
   * - :addr:`0x2c0b0000`
     -
     - LPSIO ?
   * - :addr:`0x2c1a0000`
     -
     - unknown
   * - :addr:`0x2c280000`
     -
     - unknown

Notes
-----

- The Expeed 6 provides a memory window decoder to flexibly map DRAM:

  - At power-on it answers at :addr:`0x40000000`-:addr:`0x7fffffff` and :addr:`0xa0000000`-:addr:`0xdfffffff`.
  - The main firmware maps it to one contiguous :addr:`0x80000000`-:addr:`0xffffffff`
    by writing two (size, base) pairs into the decoder at :addr:`0x20016000`.

- Other bus masters, such as the ARM926, the DSP cores and the IDMAC,
  may have differing address maps.

Emulator deviations
-------------------

Overall, the emulator implements exactly the above address map,
however it differs as follows:

- The boot ROM at :addr:`0x04000000` reads zeros and the first access logs an error.
- The core C memory at :addr:`0x04294000` is modeled as plain RAM,
  but camera observations show it behaves different from that.
- The camera uses part of the first MiB at :addr:`0x80000000`,
  which coincides with the start of DRAM,
  as line buffer between the MIPU and IIP,
  however the emulated MIPU doesn't write anything there.
- Unmodelled addresses in :addr:`0x04040000`-:addr:`0x05000000` and :addr:`0x20000000`-:addr:`0x2d000000`
  answer with the stall breaker
  (all-ones, then all-zeros, alternating every 64 reads without a write).
