Running the emulator
====================

Basic procedure
---------------

To launch the emulator, follow the following five steps:

1. Follow the instructions in :doc:`README.md <index>`
   to enter the Docker container, build the emulator
   and download the sample raw pictures.

2. Prepare the flash images, see :doc:`build_flash_images`.
   The emulator will treat these images like plain flash,
   and therefore these images must be bootable and complete
   (in particular, an extracted firmware update on its own does not suffice).

3. Launch the emulator:

   .. code-block:: sh

      FLASH=<flash image> ./scripts/emu/run_emulator.sh

   Set ``FLASH`` to the image the master Expeed should boot from.
   The slave Expeed is currently hardcoded to boot
   from the unpacked slave firmware named ``out/eg1850_sla_01700``,
   and ``run_emulator.sh`` takes care of prepending a stand-in bootloader.
   See :source:`scripts/emu/run_emulator.sh` for usage documentation.

4. A window opens; after about one minute it shows live view.
   **Wait about one minute more until the terminal prints in red
   the message "boot completed".**
   If the display remains black for more than five minutes,
   press :kbd:`Ctrl+C` to exit and go back to step 3 to retry.

5. The emulator is now ready for interaction.
   The keyboard acts as the camera's buttons.

   - Press :kbd:`F1` in the window to print the button and dial to keyboard key mapping.
     Some important ones:
     MENU: :kbd:`M`, shutter: :kbd:`Shift` and :kbd:`S`, i-menu: :kbd:`I`,
     multi selector: arrow keys.
   - The emulator runs slower than real time,
     and as a result actions that are instant on the real camera
     tend to take several seconds on the emulated one.

Booting a SAPP.BIN
------------------

Nikon Z cameras come with a bootloader ("DSC BootLoader")
that load and execute from the memory card the file ``SAPP*.BIN``
if one powers-on the camera while holding a particular button combination
(see :doc:`flash_layout`).

The emulator supports this,
one simply sets the enviroment variable ``SAPP`` to the desired file's path:

.. code-block:: sh

   SAPP=<SAPP.BIN> FLASH=<flash image> ./scripts/emu/run_emulator.sh [gtk|vnc=:N|none]

Under the hood, the emulator takes care of putting the file on an XQD card
and pulling up the relevant GPIO on the master Expeed.
Note that the bootloader logs extensively to the serial console,
which we capture with ``EXPEED_UART`` (by default, to the file ``console.txt``).
