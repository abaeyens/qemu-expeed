Building flash images
=====================

The emulator requires a flash image file (``FLASH``) to boot from.
Generally speaking, there are two ways to generate this image:

- unpack a Nikon firmware update and supplement it with synthetically-generated parts;
- dump a full image from a camera's ROM.

The second approach makes for higher emulator fidelity,
but it requires you to run :source:`programs/flash_dump` on a camera.
The two following sections detail these two flows.
Of course, you're also free to cook up your own image and see what that gives.
In any case, it is suggested you have read :doc:`flash_layout`,
so you're aware of how Nikon structures their flash.

.. important::

   The legality of copying the Nikon firmware may depend
   on what you use the resulting copy for as well as your local jurisdiction.
   In case of any doubt, consult a lawyer.


.. _approach-a:

Approach A: unpacked firmware update
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

1. To start, you'll need ``Z6_2_0170.bin``, Nikon's firmware update 1.70 for the Z 6II.
   Download it from the Nikon site
   and save it in the root of the ``qemu-expeed`` directory.

2. In order to be runnable, we must extract the two Expeed executables
   from the firmware update package.
   Run

   .. code-block:: sh

      ./scripts/unpack_fw_update.py Z6_2_0170.bin

3. Pack the main firmware together with a stand-in bootloader
   and synthetic parameter regions:

   .. code-block:: sh

      ./scripts/make_flash_image.py --image out/eg1850_mas_01700 -o flash.img \
          --synthetic-banks

4. See :doc:`run_emulator` for how to run the emulator with the created ``flash.img``.

Approach B: camera ROM dump
~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. important::

   The following workflow has been tested on a Nikon Z 6II on firmware 1.70.
   Trying it on another model or version probably crashes your camera.
   If you want to add support for other models, please get in touch.

.. caution::

   EXECUTING THE REMAINDER OF THIS GUIDE
   MAY IRREVERSIBLY DAMAGE YOUR CAMERA AND/OR MAY VOID ITS WARRANTY.
   **EXCLUSIVELY CONTINUE AT YOUR OWN RISK.**

1. Build :source:`programs/flash_dump/flash_dump.c`:

   .. code-block:: sh

      ./programs/flash_dump/build.sh

   This should create the executable ``out/flash_dump/flash_dump.bin``.

2. Insert an empty XQD or SD card in your camera.
   (CFexpress likely also works, but I haven't tested that yet.)

3. Turn on your camera and connect it to your computer over USB.

4. At this point, some existing software (for example, your file manager)
   is probably trying to connect to the camera.
   **You must stop that other software,
   as otherwise it will probably interfere with this guide.**

5. On your camera, press MENU and leave your camera in the menu screen.

6. Outside the container, execute the flash dump binary onto the camera:

   .. code-block:: sh

      ./scripts/usb/load_doom.py --load-sgi out/flash_dump/flash_dump.bin

7. Your camera's screen should now go black,
   and show a white progress bar that completes in about a dozen seconds.
   The progress bar becoming green marks that the dump is finished.

8. Turn off your camera and wait until the memory card light is off.

9. Retrieve the file ``FLASHMAS.BIN`` from the memory card.

10. You'll also need a slave Expeed image,
    we don't have a ROM dumper for that yet,
    so provide it by running steps 1 and 2 of :ref:`approach-a`.

11. See :doc:`run_emulator` for how to run the emulator with the created images.

.. note::

   In case, somehow, your camera does not function as before,
   or you encounter any other unexpected events while following this guide,
   `please report this immediately to Arne <mailto:qemu-expeed@arnebaeyens.com>`_.

In the above situation, the emulator will boot with the user settings
(exposure, button mapping etc.) as they were on the camera you dumped the ROM of.
For development, however, you'll usually want default user settings
supplemented with particular values (for example, ISO set to 400).
To create an image with particular settings:

1. Boot the emulator once to generate default user settings
   and save them (takes about one minute) as ``out/default_settings_store.bin``:

   .. code-block:: sh

      FLASH=FLASHMAS.BIN ./scripts/emu/default_settings.sh

   The default settings generation depends on some parameter values,
   and as a result ``default_settings_store.bin`` varies slightly between cameras.

2. Split the ROM dump in its three regions:

   .. code-block:: sh

      ./scripts/split_flash_dump.py FLASHMAS.BIN

3. Pack the bootloader, main firmware and the default settings created above
   together with a settings overlay into ``flash.img``:

   .. code-block:: sh

      ./scripts/make_flash_image.py -o flash.img \
          --bootloader bootloader.bin --image firmware.bin --params params.bin \
          --settings-dump out/default_settings_store.bin \
          --setting 0x0208=0xa8

   Settings are passed as ``key=value``,
   and this example ``0x0208=0xa8`` sets the photo mode ISO to 400.

For sure have a look at the docs of these three tools.
You find them in the scripts themselves, see :source:`scripts/`.
