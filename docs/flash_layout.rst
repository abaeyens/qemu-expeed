Flash layout and contents
=========================

The Z 6II with firmware version 1.70 was observed to have its master flash
structured in the following fashion.
Probably, all Nikon Expeed 6 cameras follow this structure.

The 64 MB flash contains the following three regions:

==============  =============  =======  ================
Region          start address  size     function / about
==============  =============  =======  ================
bootloader      0x0            128 KiB  load main firmware or execute from memory card
main firmware   0x00020000     41 MiB   all the camera functionality
parameters      0x02960000     23 MiB   various parameters and settings
==============  =============  =======  ================

The Expeed 6 maps this flash at both :addr:`0x0` and :addr:`0x10000000`
(see :doc:`address_map`).
The bootloader carries the mark "DSC BootLoader Ver 0.03"
and by default jumps to 0x10020000, i.e. into the main firmware.
However, if the Expeed's GPIO port 7 bit 9 is held high [#f1]_,
it looks whether the memory card
contains a file named ``SAPP*.BIN`` and if so loads it into RAM and executes it.
(This is simplified, in reality the bootloader's behavior is more complex.)

The main firmware is what Nikon distributes verbatim with their firmware update files.
It is self-complete and contains T-Kernel, drivers, libraries,
various Nikon code, as well as the firmware blobs
for the Expeed's two DSP cores, its ARM926 core and the external wifi module.

The parameters block contains 29 holders in 35 banks (23 single + 6 with A and B)
which hold various fixed settings, factory calibrations
and also store user settings
(such that settings like ISO and the button mapping persist between reboots).
User settings get default-constructed if not present or invalid,
however, some other contents strongly influence
whether the Nikon firmware boots and operates successfully.
For this reason, we have the tool :source:`scripts/synth_param_banks.py`
which creates a parameter image with just enough settings set
for the emulated firmware to boot into live view.
However, it's strongly recommended to instead use a dumped parameter region
from a real camera to avoid running into emulation fidelity issues.

.. note::

   All three regions contain works copyrighted by Nikon and/or their suppliers,
   so distributing copies of them may cause legal issues.
   In case of any doubt, consult a lawyer.

Concerning the slave Expeed flash (Z 6II and Z 7II),
their layout is probably identical except that their firmware region is far smaller
and that they lack the parameter region.

The qemu-expeed project comes with the following tools
to manipulate (partial) flash images (see their doc strings for how to use them):

- :source:`programs/flash_dump/`: dump a camera's 64 MB master flash as ``FLASHMAS.BIN``.
- :source:`scripts/split_flash_dump.py`: split a 64 MB image in the three regions mentioned above
- :source:`scripts/make_flash_image.py`: the reverse
- :source:`scripts/emu/default_settings.sh`: dumpes the firmware's default user settings

.. rubric:: Footnotes

.. [#f1] This is done by the MCU which checks a set of buttons at power-on.
         For the Z 6II the button combination is
         **AF-ON** + **movie-record** + (**Fn1** or **Fn2**).
