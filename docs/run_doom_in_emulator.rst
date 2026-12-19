DOOM in the emulator
====================

The following steps assume that you're **inside the container**
and have a runnable emulator (see :doc:`run_emulator`).

Steps:

1. The DOOM game consists of two parts: the game engine,
   already included in this repository as a submodule,
   and ``DOOM1.WAD``, which contains the story and art.
   `Download the shareware DOOM 1.9 WAD from here <https://doomwiki.org/wiki/DOOM1.WAD>`_
   and save it in the root of the ``qemu-expeed`` directory.

2. Cross-compile DOOM with

   .. code-block:: sh

      ./programs/doom/build.sh

   This builds ``out/doom_port/doom.bin``.

3. And finally launch the emulator with DOOM:

   .. code-block:: sh

      EXPEED_AUDIO_WAV=out/doom.wav ./scripts/emu/doom.sh

   This first boots the machine fully, then enters the camera's menu,
   and subsequently loads the DOOM executable into the emulator's RAM
   and starts it as its own T-Kernel task,
   which then loads ``DOOM1.WAD`` from the emulated XQD card.
   The virtual speaker output gets saved in ``out/doom.wav``.

To run DOOM on a real camera, please see :doc:`this guide <run_doom_on_camera>`.
